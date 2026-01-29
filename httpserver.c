#include <stdio.h>
#include <fcntl.h>
#include <regex.h>
#include <stdbool.h>
#include <errno.h>
#include <unistd.h>
#include <signal.h>
#include <string.h>
#include <stdlib.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include "asgn2_helper_funcs.h"
#include "requests.h"

#define GET         0
#define PUT         1
#define REQUEST_REG "([[:alpha:]]{1,8}) /([[:alnum:].]{2,64}) (HTTP/[0-9].[0-9])\r\n"
#define HEADER_REG  "(([a-zA-Z0-9.-]+): ([ -~]+))?\r\n"

#define SUCCESS     "HTTP/1.1 200 OK\r\nContent-Length: 3\r\n\r\nOK\n"
#define PUT_NEW     "HTTP/1.1 201 Created\r\nContent-Length: 8\r\n\r\nCreated\n"
#define NOT_FOUND   "HTTP/1.1 404 Not Found\r\nContent-Length: 10\r\n\r\nNot Found\n"
#define BAD_REQUEST "HTTP/1.1 400 Bad Request\r\nContent-Length: 12\r\n\r\nBad Request\n"
#define ERROR500                                                                                   \
    "HTTP/1.1 500 Internal Server Error\r\nContent-Length: 22\r\n\r\nInternal Server Error\n"
#define NOT_IMPLEMENTED                                                                            \
    "HTTP/1.1 501 Not Implemented\r\nContent-Length: 16\r\n\r\nNot Implemented\n"
#define VERSION_NOT_SUPPORTED                                                                      \
    "HTTP/1.1 505 Version Not Supported\r\nContent-Length: 22\r\n\r\nVersion Not Supported\n"

int parse_request(Request *r, int output) {
    
    // Initialize content_length to 0
    r->content_length = 0;
    
    // Read the entire HTTP request headers (until \r\n\r\n)
    r->size = read_until(output, r->buffer, 4096, "\r\n\r\n");
    
    if (r->size == 0) {
        return -1;
    } else if (r->size < 0) {
        return -1;
    }

    r->buffer[r->size] = 0;
    
    // Parse the request line
    regex_t reg;
    regmatch_t m[5];
    int regex = regcomp(&reg, REQUEST_REG, REG_EXTENDED);
    regex = regexec(&reg, (char *) r->buffer, 4, m, 0);
    
    if (regex != 0) { // no matches
        write_response(output, 400, NULL);
        regfree(&reg);
        return -1;
    }

    // Extract method, filename, and version
    char *http_method = r->buffer;
    char *file = r->buffer + m[2].rm_so;
    char *version_number = r->buffer + m[3].rm_so;
    
    // Null terminate the strings
    http_method[m[1].rm_eo] = '\0';
    file[m[2].rm_eo - m[2].rm_so] = '\0';
    version_number[m[3].rm_eo - m[3].rm_so] = '\0';
    
    
    if (strcmp(version_number, "HTTP/1.1") != 0) {
        write_response(output, 505, NULL);
        regfree(&reg);
        return -1;
    }
    
    if (strcmp(http_method, "GET") == 0) {
        r->request_type = GET;
    } else if (strcmp(http_method, "PUT") == 0) {
        r->request_type = PUT;
    } else {
        write_response(output, 501, NULL);
        regfree(&reg);
        return -1;
    }
    
    r->filename = malloc(strlen(file) + 1);
    strcpy(r->filename, file);
    
    regfree(&reg);
    
    // Parse headers
    char *header_start = r->buffer + m[0].rm_eo;
    
    regex = regcomp(&reg, HEADER_REG, REG_EXTENDED);
    
    while ((regex = regexec(&reg, header_start, 4, m, 0)) == 0) {
        // error:format specifies type 'int' but the argument has type 'regoff_t' (aka 'long long')
        
        if (m[0].rm_eo == 2) { // Empty line (just \r\n)
            break;
        }
        
        if (m[2].rm_so != -1 && m[3].rm_so != -1) {
            // Extract header name and value
            char *header_name = header_start + m[2].rm_so;
            char *header_value = header_start + m[3].rm_so;
            
            // Temporarily null-terminate for comparison
            char saved_char = header_name[m[2].rm_eo - m[2].rm_so];
            header_name[m[2].rm_eo - m[2].rm_so] = '\0';
            
            if (strcasecmp(header_name, "Content-Length") == 0) {
                r->content_length = atoi(header_value);
            }
            
            // Restore the character
            header_name[m[2].rm_eo - m[2].rm_so] = saved_char;
        }
        
        header_start += m[0].rm_eo;
    }
    
    regfree(&reg);
    
    
    // For PUT requests, we need to handle any body data that might already be in the buffer
    if (r->request_type == PUT) {
        // Find where the headers end and body begins
        char *body_start = strstr(r->buffer, "\r\n\r\n");
        if (body_start) {
            body_start += 4; // Skip past \r\n\r\n
            size_t body_bytes_in_buffer = r->size - (body_start - r->buffer);
            
            if (body_bytes_in_buffer > 0) {
                // Move body data to beginning of buffer
                memmove(r->buffer, body_start, body_bytes_in_buffer);
                r->size = body_bytes_in_buffer;
            } else {
                r->size = 0;
            }
        } else {
            r->size = 0;
        }
    } else {
        r->size = 0;
    }
    
    return 0;
}

int main(int argc, char **argv) {
    int port, res, socket;
    Listener_Socket sock;

    if (argc != 2) {
        printf("Usage: %s <port>\n", argv[0]);
        return 1;
    }
    port = atoi(argv[1]);
    if (listener_init(&sock, port) == -1) {
        return 1;
    }
    Request *req = malloc(sizeof(Request));
    printf("Port %d active\n", port);
    while ((socket = listener_accept(&sock)) != -1) {
        
        res = parse_request(req, socket);
        
        if (res == 0) {
            if (req->request_type == GET) {
                get(req->filename, socket);
            } else {
                put(req->filename, socket, req);
            }
        } else {
        }
        
        if (req->filename) {
            free(req->filename);
            req->filename = NULL;
        }
        close(socket);
    }
    close(sock.fd);
    free(req);
    return 0;
}
