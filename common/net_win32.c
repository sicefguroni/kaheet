
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0600
#endif

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#ifndef NOMINMAX
#define NOMINMAX
#endif

// Winsock must be included before windows.h.
// Keep all Windows-specific headers in this file.
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>

#include "net.h"
#include "plat.h"

#include <limits.h>
#include <stdio.h>

// Winsock lifecycle state.
//
// Call net_init() before using networking functions.
// Call net_cleanup() after closing all sockets.
static bool net_initialized = false;

// Convert between the platform-independent socket
// handle and the native Windows SOCKET type.
static SOCKET net_to_socket(net_sock sock) {
    return (SOCKET)sock;
}

static net_sock net_from_socket(SOCKET sock) {
    return (net_sock)sock;
}

// Create, configure, bind, and listen on a native socket.
//
// Use SO_EXCLUSIVEADDRUSE to prevent another application
// from binding to the same listening address and port.
static SOCKET net_create_listener(
    const struct addrinfo *address,
    int backlog
) {
    SOCKET candidate;
    BOOL exclusive = TRUE;
    int saved_error;

    candidate = socket(
        address->ai_family,
        address->ai_socktype,
        address->ai_protocol
    );

    if (candidate == INVALID_SOCKET) {
        return INVALID_SOCKET;
    }

    if (setsockopt(
            candidate,
            SOL_SOCKET,
            SO_EXCLUSIVEADDRUSE,
            (const char *)&exclusive,
            sizeof(exclusive)
        ) == SOCKET_ERROR) {
        goto fail;
    }

    // Allow IPv4 clients to connect through an IPv6 socket.
    if (address->ai_family == AF_INET6) {
        DWORD off = 0;

        if (setsockopt(
                candidate,
                IPPROTO_IPV6,
                IPV6_V6ONLY,
                (const char *)&off,
                sizeof(off)
            ) == SOCKET_ERROR) {
            goto fail;
        }
    }

    if (bind(
            candidate,
            address->ai_addr,
            (int)address->ai_addrlen
        ) == SOCKET_ERROR) {
        goto fail;
    }

    if (listen(candidate, backlog) == SOCKET_ERROR) {
        goto fail;
    }

    return candidate;

fail:
    saved_error = WSAGetLastError();
    closesocket(candidate);
    WSASetLastError(saved_error);

    return INVALID_SOCKET;
}

// Initialize Winsock 2.2.
bool net_init(void) {
    WSADATA data;
    int result;

    if (net_initialized) {
        return true;
    }

    result = WSAStartup(MAKEWORD(2, 2), &data);

    if (result != 0) {
        WSASetLastError(result);
        return false;
    }

    if (LOBYTE(data.wVersion) != 2 ||
        HIBYTE(data.wVersion) != 2) {
        WSACleanup();
        WSASetLastError(WSAVERNOTSUPPORTED);
        return false;
    }

    net_initialized = true;

    return true;
}

// Release the Winsock subsystem.
bool net_cleanup(void) {
    if (!net_initialized) {
        return true;
    }

    if (WSACleanup() == SOCKET_ERROR) {
        return false;
    }

    net_initialized = false;

    return true;
}

// Windows does not use SIGPIPE.
bool net_ignore_sigpipe(void) {
    return true;
}

// Create an IPv4 TCP listening socket on all local interfaces.
net_sock net_listen(uint16_t port, int backlog) {
    struct addrinfo hints = {0};
    struct addrinfo *addresses = NULL;
    struct addrinfo *current;
    char service[6];
    SOCKET listener = INVALID_SOCKET;
    int last_error = WSAEADDRNOTAVAIL;
    int result;

    if (!net_initialized) {
        WSASetLastError(WSANOTINITIALISED);
        return NET_INVALID_SOCK;
    }

    if (backlog <= 0) {
        backlog = SOMAXCONN;
    }

    snprintf(service, sizeof(service), "%u", (unsigned)port);

    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_protocol = IPPROTO_TCP;
    hints.ai_flags = AI_PASSIVE;

    result = getaddrinfo(NULL, service, &hints, &addresses);

    if (result != 0) {
        WSASetLastError(result);
        return NET_INVALID_SOCK;
    }

    for (current = addresses;
         current != NULL;
         current = current->ai_next) {

        listener = net_create_listener(current, backlog);

        if (listener != INVALID_SOCKET) {
            break;
        }

        last_error = WSAGetLastError();
    }

    freeaddrinfo(addresses);

    if (listener == INVALID_SOCKET) {
        WSASetLastError(last_error);
        return NET_INVALID_SOCK;
    }

    return net_from_socket(listener);
}

// Accept an incoming TCP connection.
net_sock net_accept(net_sock listener) {
    SOCKET client;

    if (!net_initialized || listener == NET_INVALID_SOCK) {
        WSASetLastError(
            net_initialized ? WSAENOTSOCK : WSANOTINITIALISED
        );
        return NET_INVALID_SOCK;
    }

    do {
        client = accept(net_to_socket(listener), NULL, NULL);
    } while (
        client == INVALID_SOCKET &&
        WSAGetLastError() == WSAEINTR
    );

    if (client == INVALID_SOCKET) {
        return NET_INVALID_SOCK;
    }

    return net_from_socket(client);
}

// Connect to a TCP server.
//
// Address resolution and connection are blocking operations.
net_sock net_connect(const char *host, uint16_t port) {
    struct addrinfo hints = {0};
    struct addrinfo *addresses = NULL;
    struct addrinfo *current;
    char service[6];
    SOCKET connected = INVALID_SOCKET;
    int last_error = WSAHOST_NOT_FOUND;
    int result;

    if (!net_initialized) {
        WSASetLastError(WSANOTINITIALISED);
        return NET_INVALID_SOCK;
    }

    if (host == NULL || host[0] == '\0') {
        WSASetLastError(WSAEINVAL);
        return NET_INVALID_SOCK;
    }

    snprintf(service, sizeof(service), "%u", (unsigned)port);

    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_protocol = IPPROTO_TCP;

    result = getaddrinfo(host, service, &hints, &addresses);

    if (result != 0) {
        WSASetLastError(result);
        return NET_INVALID_SOCK;
    }

    for (current = addresses;
         current != NULL;
         current = current->ai_next) {

        SOCKET candidate = socket(
            current->ai_family,
            current->ai_socktype,
            current->ai_protocol
        );

        if (candidate == INVALID_SOCKET) {
            last_error = WSAGetLastError();
            continue;
        }

        if (connect(
                candidate,
                current->ai_addr,
                (int)current->ai_addrlen
            ) == 0) {
            connected = candidate;
            break;
        }

        last_error = WSAGetLastError();
        closesocket(candidate);
    }

    freeaddrinfo(addresses);

    if (connected == INVALID_SOCKET) {
        WSASetLastError(last_error);
        return NET_INVALID_SOCK;
    }

    return net_from_socket(connected);
}

// Send bytes through a connected socket.
//
// Winsock accepts an int length, so large requests
// are limited to INT_MAX per send operation.
ptrdiff_t net_send(
    net_sock sock,
    const void *data,
    size_t length
) {
    int sent;
    int amount;

    if (!net_initialized || sock == NET_INVALID_SOCK) {
        WSASetLastError(
            net_initialized ? WSAENOTSOCK : WSANOTINITIALISED
        );
        return -1;
    }

    if (data == NULL && length > 0) {
        WSASetLastError(WSAEINVAL);
        return -1;
    }

    if (length == 0) {
        return 0;
    }

    amount = length > (size_t)INT_MAX
        ? INT_MAX
        : (int)length;

    do {
        sent = send(
            net_to_socket(sock),
            (const char *)data,
            amount,
            0
        );
    } while (
        sent == SOCKET_ERROR &&
        WSAGetLastError() == WSAEINTR
    );

    return sent == SOCKET_ERROR ? -1 : (ptrdiff_t)sent;
}

// Send all requested bytes.
//
// Handles partial sends by advancing the buffer
// until every byte has been transmitted.
bool net_send_all(
    net_sock sock,
    const void *data,
    size_t length
) {
    const unsigned char *bytes = data;
    size_t offset = 0;

    if (!net_initialized || sock == NET_INVALID_SOCK) {
        WSASetLastError(
            net_initialized ? WSAENOTSOCK : WSANOTINITIALISED
        );
        return false;
    }

    if (length > 0 && data == NULL) {
        WSASetLastError(WSAEINVAL);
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

// Receive bytes from a connected socket.
//
// Returns zero when the peer disconnects gracefully.
ptrdiff_t net_recv(
    net_sock sock,
    void *buffer,
    size_t capacity
) {
    int received;
    int amount;

    if (!net_initialized || sock == NET_INVALID_SOCK) {
        WSASetLastError(
            net_initialized ? WSAENOTSOCK : WSANOTINITIALISED
        );
        return -1;
    }

    if (buffer == NULL || capacity == 0) {
        WSASetLastError(WSAEINVAL);
        return -1;
    }

    amount = capacity > (size_t)INT_MAX
        ? INT_MAX
        : (int)capacity;

    do {
        received = recv(
            net_to_socket(sock),
            (char *)buffer,
            amount,
            0
        );
    } while (
        received == SOCKET_ERROR &&
        WSAGetLastError() == WSAEINTR
    );

    return received == SOCKET_ERROR
        ? -1
        : (ptrdiff_t)received;
}

// Shut down both directions of a connection.
bool net_shutdown(net_sock sock) {
    SOCKET native;
    bool shut_down;
    int saved_error;

    if (!net_initialized || sock == NET_INVALID_SOCK) {
        WSASetLastError(
            net_initialized ? WSAENOTSOCK : WSANOTINITIALISED
        );
        return false;
    }

    native = net_to_socket(sock);
    shut_down = shutdown(native, SD_BOTH) != SOCKET_ERROR;
    saved_error = WSAGetLastError();

    // On Windows, shutdown() alone leaves a recv() on another thread waiting.
    CancelIoEx((HANDLE)native, NULL);
    WSASetLastError(saved_error);

    return shut_down;
}

// Close a socket and release its resources.
bool net_close(net_sock sock) {
    if (!net_initialized || sock == NET_INVALID_SOCK) {
        WSASetLastError(
            net_initialized ? WSAENOTSOCK : WSANOTINITIALISED
        );
        return false;
    }

    return closesocket(net_to_socket(sock)) != SOCKET_ERROR;
}

// Retrieve the local port assigned to a socket.
bool net_get_local_port(
    net_sock sock,
    uint16_t *port_out
) {
    struct sockaddr_storage address;
    int address_length = (int)sizeof(address);

    if (!net_initialized) {
        WSASetLastError(WSANOTINITIALISED);
        return false;
    }

    if (sock == NET_INVALID_SOCK || port_out == NULL) {
        WSASetLastError(WSAEINVAL);
        return false;
    }

    if (getsockname(
            net_to_socket(sock),
            (struct sockaddr *)&address,
            &address_length
        ) == SOCKET_ERROR) {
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

    WSASetLastError(WSAEAFNOSUPPORT);
    return false;
}

// Return the most recent Winsock error code.
int net_last_error(void) {
    return WSAGetLastError();
}

// Windows monotonic clock.
//
// GetTickCount64 returns milliseconds since system startup.
uint64_t plat_now_ms(void) {
    return (uint64_t)GetTickCount64();
}

// Pause the current thread for the requested duration.
void plat_sleep_ms(uint32_t duration_ms) {
    Sleep((DWORD)duration_ms);
}

net_wait_result net_wait_readable(
    net_sock sock,
    uint32_t timeout_ms
){
    fd_set read_set;
    struct timeval timeout;
    int result;

  if(!net_initialized || sock == NET_INVALID_SOCK){
    WSASetLastError(
    net_initialized ? WSAENOTSOCK : WSANOTINITIALISED
   );
    return NET_WAIT_ERROR;
   }

    FD_ZERO(&read_set);
    FD_SET(net_to_socket(sock), &read_set);

    timeout.tv_sec = (long)(timeout_ms / 1000);
    timeout.tv_usec = (long)((timeout_ms % 1000) * 1000);

    result = select(
      0,
      &read_set,
      NULL,
      NULL,
      &timeout
  );

  if(result == SOCKET_ERROR){
     return NET_WAIT_ERROR;
  }

  return result > 0 ? NET_WAIT_READY : NET_WAIT_TIMEOUT;
}

