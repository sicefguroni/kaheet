#ifndef KAHEET_NET_H
#define KAHEET_NET_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// platform-independent socket handle
//
// POSIX: wraps an integer file descriptor
// Windows: wraps a Winsock SOCKET
//
// No operating-system networking headers should belong here

typedef uintptr_t net_sock;

typedef enum {
    NET_WAIT_ERROR = -1,
    NET_WAIT_TIMEOUT = 0,
    NET_WAIT_READY = 1
} net_wait_result;

#define NET_INVALID_SOCK ((net_sock)UINTPTR_MAX)

// Initialize and clean up the networking subsystem
//
// Call net_init() before using sockets and net_cleanup() after all
// sockets have been closed

bool net_init(void);
bool net_cleanup(void);

// Ignore SIGPIPE on Linux/MacOS
// This prevents a send to a disconnected peer
// from terminating the application

bool net_ignore_sigpipe(void);

// Create an IPv4 TCP listening socket on all local interfaces
//
// Returns NET_INVALID_SOCK on failure
net_sock net_listen(uint16_t port, int backlog);

// Accept an incoming TCP connection
//
// This operation blocks until a connection arrives or an error occurs.
//
// Returns NET_INVALID_SOCK on failure
net_sock net_accept(net_sock listener);

// Wait until a socket is readable or the timeout expires
//
// Returns:
//    NET_WAIT_READY: socket is ready for reading
//    NET_WAIT_TIMEOUT: no activity before timeout
//    NET_WAIT_ERROR: an error occurred
net_wait_result net_wait_readable(
    net_sock sock,
    uint32_t timeout_ms
);

// Connect to a TCP server
//
// host: hostname or IP address
// port: destination port
//
// This operation blocks during address resolution
// and connection establishment. Do not call it from the
// raylib render loop
//
// Returns NET_INVALID_SOCK on failure
net_sock net_connect(const char *host, uint16_t port);

// Perform one send operation
//
// Returns:
//    > 0: number of bytes sent
//      0: no bytes sent
//     -1: error
ptrdiff_t net_send(
    net_sock sock,
    const void *data,
    size_t length
);

// Send all requested bytes
//
// Handle partial sends internally
//
// Returns true when every byte has been sent
bool net_send_all(
    net_sock sock,
    const void *data,
    size_t length
);

// Receive bytes from a connected socket
//
// capacity must be greater than zero
//
// Returns:
//    > 0: number of bytes received
//      0: peer disconnected gracefully
//     -1: error
ptrdiff_t net_recv(
    net_sock sock,
    void *buffer,
    size_t capacity
);

// Shut down both directions of a connection
//
// Does not close the socket handle
//
// A thread blocked in net_recv() on this socket is woken. Its call
// returns 0 or -1 depending on the platform, so treat both as
// "connection ended"
bool net_shutdown(net_sock sock);

// Close a socket and release its resources
bool net_close(net_sock sock);

// Retrieve the local port assigned to a socket
//
// Useful for testing with port 0 (an ephemeral port)
bool net_get_local_port(
    net_sock sock,
    uint16_t *port_out
);

// Get the most recent platform-specific socket error
//
// POSIX: errno
// Windows: WSAGetLastError()
int net_last_error(void);

#endif
