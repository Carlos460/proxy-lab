#include "csapp.h"
#include "globals.h"
#include "transaction.h"
#include "util.h"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

void get_header(char *buf, char *name, char *value);
int read_body(Transaction *t, int content_length);

int handle_response(Transaction *t) {
    char buf[MAXLINE];
    rio_t *rio = &(t->res_rio);
    int content_length = -1;

    // store response
    if (rio_readlineb(rio, buf, MAXLINE) <= 0)
        return -1;

    if (g_is_verbose)
        printf("t->res_buf: %s \n", t->res_buf);
    buf_append(t->res_buf, t->res_bufsize, buf);
    if (g_is_verbose)
        printf("t->res_buf: %s \n", t->res_buf);

    // handle headers
    while (true) {
        if (rio_readlineb(rio, buf, MAXLINE) <= 0)
            return -1;
        buf_append(t->res_buf, t->res_bufsize, buf);

        if (strcmp(buf, "\r\n") == 0)
            break;

        // get header name
        if (g_is_verbose)
            printf("%s", buf);

        char header_name[strlen(buf)];
        char header_value[strlen(buf)];
        memset(header_name, 0, strlen(buf));
        memset(header_value, 0, strlen(buf));

        get_header(buf, header_name, header_value);

        if (strcasecmp(header_name, "Content-length") == 0) {
            if (g_is_verbose)
                printf("name: %s\nvalue: %s\n", header_name, header_value);
            content_length = atoi(header_value);
        }
    }

    // handle body
    if (g_is_verbose)
        printf("\nprinting...content-length: %d\n", content_length);
    return read_body(t, content_length);
}

int read_body(Transaction *t, int content_length) {
    bool has_length = content_length >= 0;
    int capacity = has_length ? content_length : MAXLINE;
    int size = 0;
    ssize_t n;

    t->res_buf_body = malloc(capacity);
    if (t->res_buf_body == NULL)
        return -1;

    while ((n = rio_readnb(&(t->res_rio), t->res_buf_body + size,
                           capacity - size)) > 0) {
        size += n;
        if (!has_length && size == capacity) {
            capacity *= 2;
            t->res_buf_body = Realloc(t->res_buf_body, capacity);
        }
    }

    t->res_buf_body_size = size;
    return n < 0 ? -1 : 0;
}

void get_header(char *buf, char *name, char *value) {
    bool is_header_name_read = false;

    int offset = 0;
    // header name stops at the first ":"
    for (int i = 0; i < strlen(buf); i++) {
        if (buf[i] == '\r') {
            value[i - offset - 1] = '\0';
            return;
        }

        if (buf[i] == ':') {
            is_header_name_read = true;
            i++; // accounts for the space padding after the ":"
            offset = i;
            continue;
        }

        if (!is_header_name_read) {
            name[i] = buf[i];
        } else {
            value[i - offset - 1] = buf[i];
        }
    }
}

void forward_response(Transaction *t) {
    char *buf = t->res_buf;

    if (rio_writen(t->client_fd, t->res_buf, strlen(t->res_buf)) < 0 ||
        rio_writen(t->client_fd, t->res_buf_body, t->res_buf_body_size) < 0)
        return;

    if (g_is_verbose) {
        printf("Response headers:\n");
        printf("%s", buf);
    }
}
