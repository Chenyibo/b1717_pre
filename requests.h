#pragma once

#include <stdint.h>
#include <sys/types.h>
#include <sys/socket.h>

typedef struct {
    int request_type;
    char *filename;
    int content_length;
    char buffer[4097];
    int size;
} Request;

void get(char *filename, int sockfd);
void put(char *filename, int sockfd, Request *r);
void write_response(int fd, int status, char *msg);
int store_request(int sockfd, Request *r);
int parse_request(Request *r, int sockfd);
