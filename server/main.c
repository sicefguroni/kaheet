
#include <errno.h>
#include <signal.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>

#include "net.h"

#define DEFAULT_PORT 5137
#define MAX_CLIENTS 20
#define CLIENT_BUFFER_SIZE 1024

#define SERVER_FULL_MESSAGE "ERR|SERVER_FULL|Server is full\n"

static volatile sig_atomic_t server_running = 1;

typedef struct {
    pthread_t thread;
    net_sock sock;
    bool in_use;
    bool finished;
} ClientSlot;

static ClientSlot clients[MAX_CLIENTS];
static pthread_mutex_t clients_lock = PTHREAD_MUTEX_INITIALIZER;

// Handle Ctrl+C without performing socket operations in the signal handler.
static void handle_signal(int signal_number) {
    (void)signal_number;
    server_running = 0;
}

// Parse the optional server port argument.
static bool parse_port(int argc, char **argv, uint16_t *port_out) {
    char *end = NULL;
    unsigned long value;

    if (argc == 1) {
        *port_out = DEFAULT_PORT;
        return true;
    }

    if (argc != 3 || strcmp(argv[1], "--port") != 0) {
        return false;
    }

    errno = 0;
    value = strtoul(argv[2], &end, 10);

    if (errno != 0 || end == argv[2] || *end != '\0') {
        return false;
    }

    if (value == 0 || value > UINT16_MAX) {
        return false;
    }

    *port_out = (uint16_t)value;
    return true;
}

// Handle one connected client.
static void *client_worker(void *argument) {
    ClientSlot *client = argument;
    net_sock sock = client->sock;
    char buffer[CLIENT_BUFFER_SIZE];

    // S1-01 keeps the connection alive.
    // S1-02 will add message framing and command dispatch.
    while (net_recv(sock, buffer, sizeof(buffer)) > 0) {
    }

    pthread_mutex_lock(&clients_lock);

    client->sock = NET_INVALID_SOCK;
    client->finished = true;

    pthread_mutex_unlock(&clients_lock);

    net_close(sock);

    return NULL;
}

// Find an available client slot and start its worker thread.
static bool start_client(net_sock sock) {
    int result;

    pthread_mutex_lock(&clients_lock);

    for (size_t i = 0; i < MAX_CLIENTS; i++) {
        ClientSlot *client = &clients[i];

        if (client->in_use) {
            continue;
        }

        client->sock = sock;
        client->in_use = true;
        client->finished = false;

        result = pthread_create(
            &client->thread,
            NULL,
            client_worker,
            client
        );

        if (result != 0) {
            client->sock = NET_INVALID_SOCK;
            client->in_use = false;

            pthread_mutex_unlock(&clients_lock);

            fprintf(stderr, "Failed to create client thread: %d\n", result);
            net_close(sock);

            return false;
        }

        pthread_mutex_unlock(&clients_lock);

        printf("Client connected (slot %zu)\n", i + 1);

        return true;
    }

    pthread_mutex_unlock(&clients_lock);

    net_send_all(
        sock,
        SERVER_FULL_MESSAGE,
        sizeof(SERVER_FULL_MESSAGE) - 1
    );

    net_close(sock);

    fprintf(stderr, "Connection rejected: server is full\n");

    return false;
}

// Join and release worker threads that have already finished.
static void reap_finished_clients(void) {
    for (size_t i = 0; i < MAX_CLIENTS; i++) {
        pthread_t thread;
        bool finished;

        pthread_mutex_lock(&clients_lock);

        finished = clients[i].in_use && clients[i].finished;
        thread = clients[i].thread;

        pthread_mutex_unlock(&clients_lock);

        if (!finished) {
            continue;
        }

        int result = pthread_join(thread, NULL);

        if (result != 0) {
            fprintf(stderr, "Failed to join client thread: %d\n", result);
            continue;
        }

        pthread_mutex_lock(&clients_lock);

        clients[i].sock = NET_INVALID_SOCK;
        clients[i].in_use = false;
        clients[i].finished = false;

        pthread_mutex_unlock(&clients_lock);

        printf("Client disconnected\n");
    }
}

// Stop all active clients and join their worker threads.
static void stop_clients(void) {
    // Wake workers blocked in net_recv().
    for (size_t i = 0; i < MAX_CLIENTS; i++) {
        pthread_mutex_lock(&clients_lock);

        if (clients[i].in_use && !clients[i].finished) {
            net_shutdown(clients[i].sock);
        }

        pthread_mutex_unlock(&clients_lock);
    }

    // Join all remaining worker threads.
    for (size_t i = 0; i < MAX_CLIENTS; i++) {
        pthread_t thread;
        bool in_use;

        pthread_mutex_lock(&clients_lock);

        in_use = clients[i].in_use;
        thread = clients[i].thread;

        pthread_mutex_unlock(&clients_lock);

        if (!in_use) {
            continue;
        }

        int result = pthread_join(thread, NULL);

        if (result != 0) {
            fprintf(stderr, "Failed to join client thread: %d\n", result);
            continue;
        }

        pthread_mutex_lock(&clients_lock);

        clients[i].sock = NET_INVALID_SOCK;
        clients[i].in_use = false;
        clients[i].finished = false;

        pthread_mutex_unlock(&clients_lock);
    }
}

// Accept incoming connections until the server is stopped.
static void accept_clients(net_sock listener) {
    while (server_running) {
        net_wait_result wait_result;

        reap_finished_clients();

        wait_result = net_wait_readable(listener, 500);

        if (wait_result == NET_WAIT_TIMEOUT) {
            continue;
        }

        if (wait_result == NET_WAIT_ERROR) {
            if (!server_running) {
                break;
            }

            fprintf(stderr, "Failed while waiting for incoming connections\n");
            break;
        }

        net_sock client = net_accept(listener);

        if (client == NET_INVALID_SOCK) {
            if (!server_running) {
                break;
            }

            fprintf(stderr, "Failed to accept client: %d\n", net_last_error());
            continue;
        }

        start_client(client);

        reap_finished_clients();
    }
}

int main(int argc, char **argv) {
    setvbuf(stdout, NULL, _IONBF, 0);

    uint16_t port;
    net_sock listener;

#ifndef _WIN32
    struct sigaction signal_action = {0};
#endif

    if (!parse_port(argc, argv, &port)) {
        fprintf(stderr, "Usage: %s [--port PORT]\n", argv[0]);
        return EXIT_FAILURE;
    }

    if (!net_init()) {
        fprintf(stderr, "Failed to initialize networking\n");
        return EXIT_FAILURE;
    }

    if (!net_ignore_sigpipe()) {
        fprintf(stderr, "Failed to configure SIGPIPE handling\n");
        net_cleanup();
        return EXIT_FAILURE;
    }

#ifdef _WIN32
    if (signal(SIGINT, handle_signal) == SIG_ERR) {
        perror("signal");
        net_cleanup();
        return EXIT_FAILURE;
    }
#else
    signal_action.sa_handler = handle_signal;
    sigemptyset(&signal_action.sa_mask);

    if (sigaction(SIGINT, &signal_action, NULL) != 0) {
        perror("sigaction");
        net_cleanup();
        return EXIT_FAILURE;
    }
#endif

    listener = net_listen(port, MAX_CLIENTS);

    if (listener == NET_INVALID_SOCK) {
        fprintf(
            stderr,
            "Failed to listen on port %u: %d\n",
            (unsigned int)port,
            net_last_error()
        );

        net_cleanup();
        return EXIT_FAILURE;
    }

    printf("Kaheet server listening on port %u\n", (unsigned int)port);

    accept_clients(listener);

    printf("Shutting down server...\n");

    net_close(listener);
    stop_clients();

    pthread_mutex_destroy(&clients_lock);
    net_cleanup();

    printf("Server stopped\n");

    return EXIT_SUCCESS;
}
