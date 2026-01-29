#include <fcntl.h>
#include <regex.h>
#include <stdbool.h>
#include <errno.h>
#include <assert.h>
#include <unistd.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <sys/stat.h>

#include "requests.h"
#include "asgn2_helper_funcs.h"

void write_response(int fd, int status, char *msg) {
    char *response;
    char *ok = "HTTP/1.1 200 OK\r\n";
    char *created = "HTTP/1.1 201 Created\r\nContent-Length: 8\r\n\r\nCreated\n";
    char *notfound = "HTTP/1.1 404 Not Found\r\nContent-Length: 10\r\n\r\nNot Found\n";
    char *forbidden = "HTTP/1.1 403 Forbidden\r\nContent-Length: 10\r\n\r\nForbidden\n";
    char *internal_server_error
        = "HTTP/1.1 500 Internal Server Error\r\nContent-Length: 22\r\n\r\nInternal Server Error\n";
    char *badrequest = "HTTP/1.1 400 Bad Request\r\nContent-Length: 12\r\n\r\nBad Request\n";
    char *notimplemented
        = "HTTP/1.1 501 Not Implemented\r\nContent-Length: 16\r\n\r\nNot Implemented\n";
    char *versionnotsupported
        = "HTTP/1.1 505 Version Not Supported\r\nContent-Length: 22\r\n\r\nVersion Not Supported\n";
    switch (status) {
    case 200: response = ok; break;
    case 201: response = created; break;
    case 404: response = notfound; break;
    case 403: response = forbidden; break;
    case 500: response = internal_server_error; break;
    case 400: response = badrequest; break;
    case 501: response = notimplemented; break;
    case 505: response = versionnotsupported; break;
    default: response = internal_server_error; break;
    }
    write_all(fd, response, strlen(response));
    if (msg != NULL) {
        write_all(fd, msg, strlen(msg));
    }
}

void get(char *filename, int sockfd) {
    struct stat sb;

    if (stat(filename, &sb) == -1) {
        switch (errno) {
        case ENOENT: write_response(sockfd, 404, NULL); break;
        case EACCES: write_response(sockfd, 403, NULL); break;
        default: write_response(sockfd, 500, NULL); break;
        }
        return;
    }

    if (S_ISDIR(sb.st_mode)) {
        write_response(sockfd, 403, NULL);
        return;
    }

    int fd = open(filename, O_RDONLY);
    if (fd < 0) {
        if (errno == EACCES) {
            write_response(sockfd, 403, NULL);
        } else {
            fprintf(stderr, "Error opening file: %s\n", strerror(errno));
        }
        return;
    }

    fprintf(stderr, "fd: %d filename: %s", fd, filename);
    int file_size = sb.st_size;
    lseek(fd, 0, SEEK_SET);

    char *content_length;
    content_length = malloc(1000);
    sprintf(content_length, "Content-Length: %d\r\n\r\n", file_size);

    write_response(sockfd, 200, NULL);
    write_all(sockfd, content_length, strlen(content_length));

    pass_bytes(fd, sockfd, file_size);

    close(fd);
    free(content_length);
    return;
}

void put(char *filename, int sockfd, Request *request) {
    int code201 = 0;
    int fd = open(filename, O_WRONLY | O_TRUNC, 0644);
    if (fd < 0) {
        switch (errno) {
        case EACCES:
            write_response(sockfd, 403, NULL);
            close(fd);
            return;
        case ENOENT:
            fd = open(filename, O_WRONLY | O_CREAT, 0644);
            if (fd < 0) {
                write_response(sockfd, 500, NULL);
                close(fd);
                return;
            }
            code201 = 1;
            break;
        default:
            write_response(sockfd, 500, NULL);
            close(fd);
            return;
        }
    }
    // flush the buffer
    if (request->size > 0) {
        if (request->size == (int) strlen(request->buffer)) {
            write_all(fd, request->buffer, request->size);
        }
    }
    if (pass_bytes(sockfd, fd, request->content_length) == -1) {
        write_response(sockfd, 500, NULL);
        close(fd);
        return;
    }
    close(fd);
    write_response(sockfd, code201 ? 201 : 200, NULL);
    return;
}
