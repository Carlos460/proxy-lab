#include "csapp.h"
#include "globals.h"
#include "request.h"
#include "response.h"
#include "transaction.h"
#include <pthread.h>
#include <stdbool.h>
#include <stdio.h>
#include <sys/socket.h>
#include <unistd.h>

void service_client(int fd);
void verify_arguments(int argc, char **argv);
void spawn_worker(int fd);
void *worker(void *arg);

int main(int argc, char **argv) {
    /* verify program usage */
    verify_arguments(argc, argv);

    char *PORT = argc == 2 ? argv[1] : argv[2];
    Signal(SIGPIPE, SIG_IGN);
    g_listenfd = Open_listenfd(PORT);

    while (true) {
        int fd = accept(g_listenfd, NULL, NULL);
        if (fd >= 0)
            spawn_worker(fd);
    }

    Close(g_listenfd);
    return 0;
}

void spawn_worker(int fd) {
  pthread_t tid;
  int *fdp = Malloc(sizeof(int));
  *fdp = fd;

  Pthread_create(&tid, NULL, worker, fdp);
}

void *worker(void *arg) {
  int fd = *(int *)arg;
  Free(arg);
  Pthread_detach(pthread_self());
  service_client(fd);
  return NULL;
}

void service_client(int fd) {
    Transaction t = create_transaction(fd);
    printf("Accepted connection from (%s, %s)\n", t.hostname, t.port);

    if (handle_request(&t) == 0 && forward_request(&t) == 0 &&
        handle_response(&t) == 0)
        forward_response(&t);

    free(t.res_buf_body);
    if (t.res_rio.rio_fd >= 0)
        close(t.res_rio.rio_fd);
    close(t.client_fd);
}

void verify_arguments(int argc, char **argv) {
    char *program_name = argv[0];

    if (!(argc == 2 || argc == 3)) {
        fprintf(stderr, "Usage: %s [-v verbose] <port>\n", program_name);
        exit(1);
    }

    if (argc == 3 && strcmp(argv[1], "-v") == 0) {
        g_is_verbose = true;
    }
}
