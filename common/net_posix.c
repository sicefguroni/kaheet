
#define _POSIX_C_SOURCE 200112L

#include "net.h"

#include <errno.h>
#include <netdb.h>
#include <netinet/in.h>
#include <signal.h>
#include <stdio.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
#include <poll.h>
#include <limits.h>

// convert the common socket handle to a POSIX descriptor
static int net_to_fd(net_sock sock) {
    return (int)sock;
}

// translate address-resolution errors into errno
// EAI_SYSTEM means the resolver has already set errno
static void net_set_gai_error(int result) {
    if (result == EAI_SYSTEM) {
        return;
    }

    if (result == EAI_AGAIN) {
        errno = EAGAIN;
    } else if (result == EAI_MEMORY) {
        errno = ENOMEM;
    } else if (result == EAI_FAMILY) {
        errno = EAFNOSUPPORT;
    } else {
        errno = EHOSTUNREACH;
    }
}

bool net_init(void) {
    return true;
}

bool net_cleanup(void) {
    return true;
}

// ignore SIGPIPE so disconnected peers do not terminate the application
bool net_ignore_sigpipe(void) {
    return signal(SIGPIPE, SIG_IGN) != SIG_ERR;
}

// create, configure, bind, and listen on a native socket
// return -1 on failure while preserving errno
static int net_create_listener(
    const struct addrinfo *address,
    int backlog
) {
    int candidate;
    int reuse = 1;
    int saved_errno;

    candidate = socket(
        address->ai_family,
        address->ai_socktype,
        address->ai_protocol
    );

    if (candidate < 0) {
        return -1;
    }

    if (setsockopt(
            candidate,
            SOL_SOCKET,
            SO_REUSEADDR,
            &reuse,
            sizeof(reuse)
        ) != 0) {
        goto fail;
    }

    if (bind(
            candidate,
            address->ai_addr,
            address->ai_addrlen
        ) != 0) {
        goto fail;
    }

    if (listen(candidate, backlog) != 0) {
        goto fail;
    }

    return candidate;

fail:
    saved_errno = errno;
    close(candidate);
    errno = saved_errno;

    return -1;
}

// create an IPv4 TCP listening socket
net_sock net_listen(uint16_t port, int backlog) {
    struct addrinfo hints = {0};
    struct addrinfo *addresses = NULL;
    struct addrinfo *current;
    char service[6];
    int listener = -1;
    int last_error = EADDRNOTAVAIL;
    int result;

    if (backlog <= 0) {
        backlog = SOMAXCONN;
    }

    snprintf(service, sizeof(service), "%u", (unsigned)port);

    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_protocol = IPPROTO_TCP;
    hints.ai_flags = AI_PASSIVE;

    result = getaddrinfo(NULL, service, &hints, &addresses);

    if (result != 0) {
        net_set_gai_error(result);
        return NET_INVALID_SOCK;
    }

    for (current = addresses;
         current != NULL;
         current = current->ai_next) {

        listener = net_create_listener(current, backlog);

        if (listener >= 0) {
            break;
        }

        last_error = errno;
    }

    freeaddrinfo(addresses);

    if (listener < 0) {
        errno = last_error;
        return NET_INVALID_SOCK;
    }

    return (net_sock)listener;
}

// accept an incoming TCP connection
net_sock net_accept(net_sock listener) {
    int client;

    if (listener == NET_INVALID_SOCK) {
        errno = EBADF;
        return NET_INVALID_SOCK;
    }

    do {
        client = accept(net_to_fd(listener), NULL, NULL);
    } while (client < 0 && errno == EINTR);

    if (client < 0) {
        return NET_INVALID_SOCK;
    }

    return (net_sock)client;
}

// Wait until a socket is readable or the timeout expires.
net_wait_result net_wait_readable(
    net_sock sock,
    uint32_t timeout_ms
) {
    struct pollfd descriptor;
    int result;

    if (sock == NET_INVALID_SOCK) {
        errno = EBADF;
        return NET_WAIT_ERROR;
    }

    descriptor.fd = net_to_fd(sock);
    descriptor.events = POLLIN;
    descriptor.revents = 0;

    result = poll(
        &descriptor,
        1,
        timeout_ms > (uint32_t)INT_MAX
            ? INT_MAX
            : (int)timeout_ms
    );

    if (result < 0) {
        return NET_WAIT_ERROR;
    }

    if (result == 0) {
        return NET_WAIT_TIMEOUT;
    }

    if (descriptor.revents & POLLNVAL) {
        errno = EBADF;
        return NET_WAIT_ERROR;
    }

    if (descriptor.revents & (POLLIN | POLLHUP | POLLERR)) {
        return NET_WAIT_READY;
    }

    return NET_WAIT_ERROR;
}

// connect to a TCP server
net_sock net_connect(const char *host, uint16_t port) {
    struct addrinfo hints = {0};
    struct addrinfo *addresses = NULL;
    struct addrinfo *current;
    char service[6];
    int connected = -1;
    int last_error = ECONNREFUSED;
    int result;

    if (host == NULL || host[0] == '\0') {
        errno = EINVAL;
        return NET_INVALID_SOCK;
    }

    snprintf(service, sizeof(service), "%u", (unsigned)port);

    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_protocol = IPPROTO_TCP;

    result = getaddrinfo(host, service, &hints, &addresses);

    if (result != 0) {
        net_set_gai_error(result);
        return NET_INVALID_SOCK;
    }

    for (current = addresses;
         current != NULL;
         current = current->ai_next) {

        int candidate = socket(
            current->ai_family,
            current->ai_socktype,
            current->ai_protocol
        );

        if (candidate < 0) {
            last_error = errno;
            continue;
        }

        if (connect(
                candidate,
                current->ai_addr,
                current->ai_addrlen
            ) == 0) {
            connected = candidate;
            break;
        }

        last_error = errno;
        close(candidate);
    }

    freeaddrinfo(addresses);

    if (connected < 0) {
        errno = last_error;
        return NET_INVALID_SOCK;
    }

    return (net_sock)connected;
}

// send bytes through a connected socket
ptrdiff_t net_send(
    net_sock sock,
    const void *data,
    size_t length
) {
    ssize_t sent;

    if (sock == NET_INVALID_SOCK) {
        errno = EBADF;
        return -1;
    }

    if (data == NULL && length > 0) {
        errno = EINVAL;
        return -1;
    }

    if (length == 0) {
        return 0;
    }

    do {
        sent = send(net_to_fd(sock), data, length, 0);
    } while (sent < 0 && errno == EINTR);

    return (ptrdiff_t)sent;
}

// send all requested bytes, handling partial sends
bool net_send_all(
    net_sock sock,
    const void *data,
    size_t length
) {
    const unsigned char *bytes = data;
    size_t offset = 0;

    if (sock == NET_INVALID_SOCK) {
        errno = EBADF;
        return false;
    }

    if (length > 0 && data == NULL) {
        errno = EINVAL;
        return false;
    }

    while (offset < length) {
        ptrdiff_t sent = net_send(
            sock,
            bytes + offset,
            length - offset
        );

        if (sent <= 0) {
            return false;
        }

        offset += (size_t)sent;
    }

    return true;
}

// receive bytes from a connected socket
ptrdiff_t net_recv(
    net_sock sock,
    void *buffer,
    size_t capacity
) {
    ssize_t received;

    if (sock == NET_INVALID_SOCK) {
        errno = EBADF;
        return -1;
    }

    if (buffer == NULL || capacity == 0) {
        errno = EINVAL;
        return -1;
    }

    do {
        received = recv(net_to_fd(sock), buffer, capacity, 0);
    } while (received < 0 && errno == EINTR);

    return (ptrdiff_t)received;
}

// shut down both directions of a connection
bool net_shutdown(net_sock sock) {
    if (sock == NET_INVALID_SOCK) {
        errno = EBADF;
        return false;
    }

    return shutdown(net_to_fd(sock), SHUT_RDWR) == 0;
}

// close a socket and release its resources
bool net_close(net_sock sock) {
    if (sock == NET_INVALID_SOCK) {
        errno = EBADF;
        return false;
    }

    return close(net_to_fd(sock)) == 0;
}

// retrieve the local port assigned to a socket
bool net_get_local_port(
    net_sock sock,
    uint16_t *port_out
) {
    struct sockaddr_storage address;
    socklen_t address_length = sizeof(address);

    if (sock == NET_INVALID_SOCK || port_out == NULL) {
        errno = EINVAL;
        return false;
    }

    if (getsockname(
            net_to_fd(sock),
            (struct sockaddr *)&address,
            &address_length
        ) != 0) {
        return false;
    }

    if (address.ss_family == AF_INET) {
        const struct sockaddr_in *ipv4 =
            (const struct sockaddr_in *)&address;

        *port_out = ntohs(ipv4->sin_port);
        return true;
    }

    if (address.ss_family == AF_INET6) {
        const struct sockaddr_in6 *ipv6 =
            (const struct sockaddr_in6 *)&address;

        *port_out = ntohs(ipv6->sin6_port);
        return true;
    }

    errno = EAFNOSUPPORT;
    return false;
}

// get the most recent POSIX socket error
int net_last_error(void) {
    return errno;
}
