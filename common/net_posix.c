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

// The public API uses uintptr_t to avoid
// exposing POSIX descriptors through the common header
static int net_to_fd(net_sock sock){
  return (int)sock;
}

bool net_init(void){
  return true; 
}

bool net_cleanup(void){
  return true;
}

bool net_ignore_sigpipe(void){
  return signal(SIGPIPE, SIG_IGN) != SIG_ERR;
}

net_sock net_listen(uint16_t port, int backlog){
  struct addrinfo hints = {0};
  struct addrinfo *addresses = NULL;
  struct addrinfo *current;
  char service[6];
  int listener = -1;

  if(backlog <= 0){
    backlog = SOMAXCONN;
  }

  snprintf(service, sizeof(service), "%u", (unsigned)port);

  hints.ai_family = AF_UNSPEC;
  hints.ai_socktype = SOCK_STREAM;
  hints.ai_flags = AI_PASSIVE; 

  if(getaddrinfo(NULL, service, &hints, &addresses) != 0){
    return NET_INVALID_SOCK;
  }

  for(current = addresses; current != NULL; current = current->ai_next){
    int candidate;
    int reuse = 1;

    candidate = socket(
      current->ai_family,
      current->ai_socktype,
      current->ai_protocol 
    );

    if(candidate < 0){
      continue;
    }

    if(setsockopt(
            candidate,
            SOL_SOCKET,
            SO_REUSEADDR,
            &reuse,
            sizeof(reuse)
    ) != 0){
      close(candidate);
      continue; 
    }

    if(bind(candidate, current->ai_addr, current->ai_addrlen) != 0){
      close(candidate);
      continue; 
    }
    
    if(listen(candidate, backlog) != 0){
      close(candidate);
      continue;
    }

    listener = candidate;
    break;
  }

  freeaddrinfo(addresses);

  if(listener < 0){
    return NET_INVALID_SOCK;
  }

  return (net_sock)listener;
}

net_sock net_accept(net_sock listener){
  int client;
  
  if(listener == NET_INVALID_SOCK){
    errno = EBADF;
    return NET_INVALID_SOCK;
  }

  do {
    client = accept(net_to_fd(listener), NULL, NULL);
  } while(client < 0 && errno == EINTR);

  if(client < 0){
    return NET_INVALID_SOCK;
  }

  return (net_sock)client;
}

net_sock net_connect(const char *host, uint16_t port){
  struct addrinfo hints = {0};
  struct addrinfo *addresses = NULL;
  struct addrinfo *current;
  char service[6];
  int connected = -1;

  if(host == NULL || host[0] == '\0'){
    errno = EINVAL;
    return NET_INVALID_SOCK;
  }

  snprintf(service, sizeof(service), "%u", (unsigned)port);

  hints.ai_family = AF_UNSPEC;
  hints.ai_socktype = SOCK_STREAM;

  if(getaddrinfo(host, service, &hints, &addresses) != 0){
    return NET_INVALID_SOCK;
  }

  for (current = addresses; current != NULL; current = current->ai_next){
    int candidate = socket(
      current->ai_family,
      current->ai_socktype,
      current->ai_protocol 
    );

    if(candidate < 0){
      continue;
    }

    if(connect(candidate, current->ai_addr, current->ai_addrlen) == 0){
      connected = candidate; 
      break;
    }
    close(candidate);
  }

  freeaddrinfo(addresses);

  if(connected < 0){
    return NET_INVALID_SOCK;
  }

  return (net_sock)connected; 
}

ptrdiff_t net_send(
  net_sock sock,
  const void *data,
  size_t length 
){
  ssize_t sent;

  if(sock == NET_INVALID_SOCK || (data == NULL && length > 0)){
    errno = EINVAL;
    return -1;
  }

  if(length == 0){
    return 0;
  }

  do{
    sent = send(net_to_fd(sock), data, length, 0);
  }while(sent < 0 && errno == EINTR);

  return (ptrdiff_t)sent;
}

bool net_send_all(
  net_sock sock,
  const void *data,
  size_t length 
){
  const unsigned char *bytes = data;
  size_t offset = 0;

  if(length > 0 && data == NULL){
    errno = EINVAL;
    return false;
  }

  while(offset < length) {
    ptrdiff_t sent = net_send(
      sock,
      bytes + offset,
      length - offset 
    );

    if(sent <= 0){
      return false;
    }

    offset += (size_t)sent;
  }

  return true;
}

ptrdiff_t net_recv(
  net_sock sock,
  void *buffer,
  size_t capacity 
){
  ssize_t received;

  if(sock == NET_INVALID_SOCK || (buffer == NULL && capacity > 0)){
    errno = EINVAL;
    return -1;
  }

  if(capacity == 0){
    return 0;
  }

  do{
    received = recv(net_to_fd(sock), buffer, capacity, 0);
  }while(received < 0 && errno == EINTR);

  return (ptrdiff_t)received;
}

bool net_shutdown(net_sock sock){
  if(sock == NET_INVALID_SOCK){
    errno = EBADF;
    return false;
  }

  return shutdown(net_to_fd(sock), SHUT_RDWR) == 0;
}

bool net_close(net_sock sock){
  if(sock == NET_INVALID_SOCK){
    errno = EBADF;
    return false; 
  }

  return close(net_to_fd(sock)) == 0;
}

bool net_get_local_port(
  net_sock sock,
  uint16_t *port_out
){
  struct sockaddr_storage address;
  socklen_t address_length = sizeof(address);

  if(sock == NET_INVALID_SOCK || port_out == NULL){
    errno = EINVAL;
    return false;
  }

  if(getsockname(
    net_to_fd(sock),
    (struct sockaddr *)&address,
    &address_length 
  ) != 0){
    return false;
  }

  if(address.ss_family == AF_INET){
    const struct sockaddr_in *ipv4 = 
          (const struct sockaddr_in *)&address;

    *port_out = ntohs(ipv4->sin_port);
    return true; 
  }

  if(address.ss_family == AF_INET6){
    const struct sockaddr_in6 *ipv6 = 
          (const struct sockaddr_in6 *)&address;

    *port_out = ntohs(ipv6->sin6_port);
    return true; 
  }

  errno = EAFNOSUPPORT;
  return false;
}

int net_last_error(void){
  return errno;
}
