#include "csapp.h"
#include "globals.h"
#include "transaction.h"
#include "util.h"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

int verify_requesthdrs(rio_t *rp, char *buf, size_t maxlen, Transaction *t);

/* handle_request: handles incoming request
 * */
int handle_request(Transaction *t) {
    char buf[MAXLINE], method[MAXLINE / 3 - 1], uri[MAXLINE / 3 - 1],
        version[MAXLINE / 3 - 1];
    rio_t rio;

    if (g_is_verbose) {
        printf("handling request...\n");
        printf("request buffer:\n%s\n\n", buf);
    }

    /* Read request line and headers */
    Rio_readinitb(&rio, t->client_fd);

    if (rio_readlineb(&rio, buf, MAXLINE) <= 0)
        return -1;

    sscanf(buf, "%s %s %s", method, uri, version);

    snprintf(buf, sizeof(buf), "%s %s HTTP/1.0\r\n", method, uri);
    buf_append(t->req_buf, t->req_bufsize, buf);

    return verify_requesthdrs(&rio, buf, MAXLINE, t);
}

/* helper functions */
int verify_requesthdrs(rio_t *rp, char *buf, size_t maxlen, Transaction *t) {
    char *header_name[] = {"Connection", "Proxy-Connection"};
    char *header_value[] = {"close", "close"};

    int header_count = sizeof(header_name) / sizeof(header_name[0]);

    while (true) {
        if (rio_readlineb(rp, buf, maxlen) <= 0)
            return -1;

        if (strcmp(buf, "\r\n") == 0)
            break;

        if (g_is_verbose)
            printf("%s", buf);

        bool is_overridden = false;
        for (int i = 0; i < header_count; i++) {
            int len = strlen(header_name[i]);
            if (strncasecmp(buf, header_name[i], len) == 0 && buf[len] == ':')
                is_overridden = true;
        }

        if (!is_overridden)
            buf_append(t->req_buf, t->req_bufsize, buf);
    }

    for (int i = 0; i < header_count; i++) {
        snprintf(buf, maxlen, "%s: %s\r\n", header_name[i], header_value[i]);
        buf_append(t->req_buf, t->req_bufsize, buf);
    }
    buf_append(t->req_buf, t->req_bufsize, "\r\n");

    return 0;
}

/* forward_request: forwards client request to target host
 */
int forward_request(Transaction *t) {
    char *host = "localhost";
    char *port = "4500";
    int fd = open_clientfd(host, port);
    char buf[MAXLINE];

    if (fd < 0)
        return -1;

    rio_t *rio = &(t->res_rio);
    rio->rio_fd = fd;

    Rio_readinitb(rio, fd);

    if (g_is_verbose)
        printf("forwarding request...\nbuffer:%s\n", buf);

    // forwarding request
    if (rio_writen(fd, t->req_buf, strlen(t->req_buf)) < 0)
        return -1;

    return 0;
}
