/**
 * @file asgn2_helper_funcs.c
 *
 * Implementation of helper functions for Assignment 2.
 */

#include "asgn2_helper_funcs.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <fcntl.h>

#define BACKLOG 128

int listener_init(Listener_Socket *sock, int port) {
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) {
        return -1;
    }

    int opt = 1;
    if (setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        close(fd);
        return -1;
    }

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(port);

    if (bind(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        close(fd);
        return -1;
    }

    if (listen(fd, BACKLOG) < 0) {
        close(fd);
        return -1;
    }

    sock->fd = fd;
    return 0;
}

int listener_accept(Listener_Socket *sock) {
    struct sockaddr_in client_addr;
    socklen_t client_len = sizeof(client_addr);

    int client_fd = accept(sock->fd, (struct sockaddr *)&client_addr, &client_len);
    if (client_fd < 0) {
        return -1;
    }

    struct timeval timeout;
    timeout.tv_sec = 5;
    timeout.tv_usec = 0;

    if (setsockopt(client_fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) < 0) {
        close(client_fd);
        return -1;
    }

    if (setsockopt(client_fd, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout)) < 0) {
        close(client_fd);
        return -1;
    }

    return client_fd;
}

ssize_t read_until(int in, char buf[], size_t nbytes, char *string) {
    size_t total_read = 0;

    while (total_read < nbytes) {
        ssize_t bytes_read = read(in, buf + total_read, nbytes - total_read);

        if (bytes_read < 0) {
            if (errno == EINTR) {
                continue;
            }
            return -1;
        }

        if (bytes_read == 0) {
            break;
        }

        total_read += bytes_read;

        if (string != NULL) {
            buf[total_read] = '\0';
            if (strstr(buf, string) != NULL) {
                break;
            }
        }
    }

    return (ssize_t)total_read;
}

ssize_t write_all(int in, char buf[], size_t nbytes) {
    size_t total_written = 0;

    while (total_written < nbytes) {
        ssize_t bytes_written = write(in, buf + total_written, nbytes - total_written);

        if (bytes_written < 0) {
            if (errno == EINTR) {
                continue;
            }
            return -1;
        }

        total_written += bytes_written;
    }

    return (ssize_t)total_written;
}

ssize_t pass_bytes(int src, int dst, size_t nbytes) {
    char buffer[4096];
    size_t total_passed = 0;

    while (total_passed < nbytes) {
        size_t to_read = nbytes - total_passed;
        if (to_read > sizeof(buffer)) {
            to_read = sizeof(buffer);
        }

        ssize_t bytes_read = read(src, buffer, to_read);

        if (bytes_read < 0) {
            if (errno == EINTR) {
                continue;
            }
            return -1;
        }

        if (bytes_read == 0) {
            break;
        }

        ssize_t bytes_written = write_all(dst, buffer, bytes_read);
        if (bytes_written < 0) {
            return -1;
        }

        total_passed += bytes_written;
    }

    return (ssize_t)total_passed;
}
