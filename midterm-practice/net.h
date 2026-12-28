#ifndef STUDY_NET_H
#define STUDY_NET_H
#include <arpa/inet.h>
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>

static void die(const char *what)
{
    perror(what);
    exit(EXIT_FAILURE);
}

static int number(const char *s, int low, int high)
{
    char *end;
    errno = 0;
    long n = strtol(s, &end, 10);
    if (errno || end == s || *end || n < low || n > high) {
        fprintf(stderr, "Invalid number: %s\n", s);
        exit(EXIT_FAILURE);
    }
    return (int)n;
}

/* TCP is a byte stream: one send is not one recv. */
static void send_all(int fd, const void *data, size_t size)
{
    const char *p = data;
    while (size) {
        ssize_t n = send(fd, p, size, 0);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) die("send");
        p += n;
        size -= (size_t)n;
    }
}

/* 0: clean EOF before a packet; truncated packets are errors. */
static int recv_all(int fd, void *data, size_t size)
{
    char *p = data;
    size_t got = 0;
    while (got < size) {
        ssize_t n = recv(fd, p + got, size - got, 0);
        if (n < 0 && errno == EINTR) continue;
        if (n < 0) die("recv");
        if (n == 0) {
            if (!got) return 0;
            fprintf(stderr, "Truncated packet\n");
            exit(EXIT_FAILURE);
        }
        got += (size_t)n;
    }
    return 1;
}

static void require_packet(int fd, void *p, size_t n)
{
    if (!recv_all(fd, p, n)) {
        fprintf(stderr, "Unexpected EOF\n");
        exit(EXIT_FAILURE);
    }
}

static int open_server(const char *port)
{
    signal(SIGPIPE, SIG_IGN);
    int listener = socket(AF_INET, SOCK_STREAM, 0);
    if (listener < 0) die("socket");
    int reuse = 1;
    if (setsockopt(listener, SOL_SOCKET, SO_REUSEADDR,
                   &reuse, sizeof(reuse)) < 0) die("setsockopt");
    struct sockaddr_in addr = {0};
    addr.sin_family = AF_INET;
    addr.sin_port = htons((unsigned short)number(port, 1, 65535));
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    if (bind(listener, (struct sockaddr *)&addr, sizeof(addr)) < 0)
        die("bind");
    if (listen(listener, 1) < 0) die("listen");
    int fd;
    do { fd = accept(listener, NULL, NULL); }
    while (fd < 0 && errno == EINTR);
    if (fd < 0) die("accept");
    close(listener);
    return fd;
}

static int open_client(const char *ip, const char *port)
{
    signal(SIGPIPE, SIG_IGN);
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) die("socket");
    struct sockaddr_in addr = {0};
    addr.sin_family = AF_INET;
    addr.sin_port = htons((unsigned short)number(port, 1, 65535));
    if (inet_pton(AF_INET, ip, &addr.sin_addr) != 1) {
        fprintf(stderr, "Invalid IPv4 address\n");
        exit(EXIT_FAILURE);
    }
    if (connect(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0)
        die("connect");
    return fd;
}
#endif
