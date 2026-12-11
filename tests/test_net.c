
#include "net.h"

#include <pthread.h>
#include "plat.h"

#include <pthread.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#define TEST_PAYLOAD_SIZE (60u * 1024u)
#define WAKE_SETTLE_MS 200u
#define WAKE_TIMEOUT_MS 2000u

typedef struct {
    net_sock listener;
    bool success;
} echo_server_args;

static void *echo_server(void *arg)
{
    echo_server_args *args = arg;
    net_sock client = net_accept(args->listener);

    if (client == NET_INVALID_SOCK) {
        fprintf(stderr, "echo server: net_accept failed\n");
        return NULL;
    }

    unsigned char buffer[4096];
    size_t total_received = 0;

    while (total_received < TEST_PAYLOAD_SIZE) {
        size_t remaining = TEST_PAYLOAD_SIZE - total_received;
        size_t capacity = sizeof(buffer);

        if (remaining < capacity) {
            capacity = remaining;
        }

        ptrdiff_t received = net_recv(client, buffer, capacity);

        if (received <= 0) {
            fprintf(stderr, "echo server: unexpected disconnect\n");
            net_close(client);
            return NULL;
        }

        if (!net_send_all(client, buffer, (size_t)received)) {
            fprintf(stderr, "echo server: net_send_all failed\n");
            net_close(client);
            return NULL;
        }

        total_received += (size_t)received;
    }

    args->success = true;
    net_close(client);

    return NULL;
}

static bool test_tcp_echo(void)
{
    net_sock listener = NET_INVALID_SOCK;
    net_sock client = NET_INVALID_SOCK;
    pthread_t server_thread;
    bool thread_started = false;
    bool success = false;

    unsigned char sent[TEST_PAYLOAD_SIZE];
    unsigned char received[TEST_PAYLOAD_SIZE];

    echo_server_args server_args = {
        .listener = NET_INVALID_SOCK,
        .success = false
    };

    if (!net_init()) {
        fprintf(stderr, "net_init failed\n");
        return false;
    }

    if (!net_ignore_sigpipe()) {
        fprintf(stderr, "net_ignore_sigpipe failed\n");
        goto cleanup;
    }

    listener = net_listen(0, 5);

    if (listener == NET_INVALID_SOCK) {
        fprintf(stderr, "net_listen failed\n");
        goto cleanup;
    }

    uint16_t port = 0;

    if (!net_get_local_port(listener, &port)) {
        fprintf(stderr, "net_get_local_port failed\n");
        goto cleanup;
    }

    client = net_connect("127.0.0.1", port);

    if (client == NET_INVALID_SOCK) {
        fprintf(stderr, "net_connect failed\n");
        goto cleanup;
    }

    server_args.listener = listener;

    int thread_result = pthread_create(
        &server_thread,
        NULL,
        echo_server,
        &server_args
    );

    if (thread_result != 0) {
        fprintf(stderr, "pthread_create failed: %d\n", thread_result);
        goto cleanup;
    }

    thread_started = true;

    for (size_t i = 0; i < TEST_PAYLOAD_SIZE; i++) {
        sent[i] = (unsigned char)((i * 31u + 7u) % 256u);
    }

    if (!net_send_all(client, sent, sizeof(sent))) {
        fprintf(stderr, "client: net_send_all failed\n");
        goto cleanup;
    }

    size_t total_received = 0;

    while (total_received < sizeof(received)) {
        size_t remaining = sizeof(received) - total_received;

        ptrdiff_t count = net_recv(
            client,
            received + total_received,
            remaining
        );

        if (count <= 0) {
            fprintf(stderr, "client: unexpected disconnect during echo\n");
            goto cleanup;
        }

        total_received += (size_t)count;
    }

    for (size_t i = 0; i < TEST_PAYLOAD_SIZE; i++) {
        if (sent[i] != received[i]) {
            fprintf(stderr, "payload mismatch at byte %zu\n", i);
            goto cleanup;
        }
    }

    // The server closes its connection after echoing the full payload.
    // The next receive should therefore report peer EOF.
    unsigned char extra_byte;
    ptrdiff_t eof_result = net_recv(client, &extra_byte, 1);

    if (eof_result != 0) {
        fprintf(stderr, "expected peer EOF, got %td\n", eof_result);
        goto cleanup;
    }

    success = true;

cleanup:
    // Unblock the server if the client exits before sending the full payload.
    if (client != NET_INVALID_SOCK) {
        net_shutdown(client);
    }

    if (thread_started) {
        pthread_join(server_thread, NULL);

        if (!server_args.success) {
            success = false;
        }
    }

    if (client != NET_INVALID_SOCK) {
        net_close(client);
    }

    if (listener != NET_INVALID_SOCK) {
        net_close(listener);
    }

    net_cleanup();

    return success;
}

typedef struct {
    net_sock sock;
    ptrdiff_t result;
    atomic_bool done;
} wake_args;

static void *recv_until_woken(void *arg) {
    wake_args *args = arg;
    unsigned char byte;

    args->result = net_recv(args->sock, &byte, 1);
    atomic_store(&args->done, true);

    return NULL;
}

// The client's net thread sits in net_recv(); closing the window must wake
// it with net_shutdown() so the main thread can join it.
static bool test_shutdown_wakes_recv(void) {
    net_sock listener = NET_INVALID_SOCK;
    net_sock client = NET_INVALID_SOCK;
    net_sock accepted = NET_INVALID_SOCK;
    pthread_t thread;
    bool thread_started = false;
    bool woke = false;
    uint16_t port = 0;
    wake_args args = { .sock = NET_INVALID_SOCK, .result = 1 };

    atomic_init(&args.done, false);

    if (!net_init()) {
        fprintf(stderr, "net_init failed\n");
        return false;
    }

    listener = net_listen(0, 5);

    if (listener == NET_INVALID_SOCK || !net_get_local_port(listener, &port)) {
        fprintf(stderr, "listener setup failed\n");
        goto cleanup;
    }

    client = net_connect("127.0.0.1", port);

    if (client == NET_INVALID_SOCK) {
        fprintf(stderr, "net_connect failed\n");
        goto cleanup;
    }

    accepted = net_accept(listener);

    if (accepted == NET_INVALID_SOCK) {
        fprintf(stderr, "net_accept failed\n");
        goto cleanup;
    }

    args.sock = client;

    if (pthread_create(&thread, NULL, recv_until_woken, &args) != 0) {
        fprintf(stderr, "pthread_create failed\n");
        goto cleanup;
    }

    thread_started = true;

    plat_sleep_ms(WAKE_SETTLE_MS);
    net_shutdown(client);

    for (uint32_t waited = 0;
         waited < WAKE_TIMEOUT_MS && !atomic_load(&args.done);
         waited += 10) {
        plat_sleep_ms(10);
    }

    woke = atomic_load(&args.done);

    if (!woke) {
        fprintf(stderr, "net_shutdown did not wake net_recv within %u ms\n",
                WAKE_TIMEOUT_MS);
    }

cleanup:
    // Closing the peer ends a recv that was not woken, so the join cannot hang.
    if (accepted != NET_INVALID_SOCK) {
        net_close(accepted);
    }

    if (thread_started) {
        pthread_join(thread, NULL);
    }

    if (woke && args.result > 0) {
        fprintf(stderr, "net_recv returned %td, expected 0 or -1\n", args.result);
        woke = false;
    }

    if (client != NET_INVALID_SOCK) {
        net_close(client);
    }

    if (listener != NET_INVALID_SOCK) {
        net_close(listener);
    }

    net_cleanup();

    return woke;
}

int main(void)
{
    printf("Running TCP echo test...\n");

    if (!test_tcp_echo()) {
        fprintf(stderr, "TCP echo test FAILED\n");
        return 1;
    }

    printf("TCP echo test PASSED\n");
    printf("Verified 60 KB roundtrip and peer EOF.\n");

    printf("Running shutdown wake-up test...\n");

    if (!test_shutdown_wakes_recv()) {
        fprintf(stderr, "Shutdown wake-up test FAILED\n");
        return 1;
    }

    printf("Shutdown wake-up test PASSED\n");

    return 0;
}

