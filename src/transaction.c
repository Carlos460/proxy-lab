
#include "transaction.h"

Transaction create_transaction(int fd) {
    Transaction t;
    t.client_fd = fd;
    t.req_bufsize = MAXLINE;
    t.res_bufsize = MAXLINE;
    t.res_rio.rio_fd = -1;
    t.res_buf_body = NULL;

    memset(t.req_buf, 0, sizeof(t.req_buf));
    memset(t.res_buf, 0, sizeof(t.res_buf));

    struct sockaddr_storage addr;
    socklen_t len = sizeof(addr);
    if (getpeername(fd, (SA *)&addr, &len) < 0 ||
        getnameinfo((SA *)&addr, len, t.hostname, MAXLINE, t.port, MAXLINE,
                    0) != 0) {
        strcpy(t.hostname, "unknown");
        strcpy(t.port, "unknown");
    }
    return t;
}
