#ifndef TEST_POSIX_H
#define TEST_POSIX_H
#include <winsock2.h>
#include <ws2tcpip.h>
#include <errno.h>
#include <fcntl.h>
#include <io.h>
#include <stdint.h>

typedef intptr_t ssize_t;
typedef int socklen_t;
#define MSG_NOSIGNAL 0

static SOCKET handles[FD_SETSIZE];
static int types[FD_SETSIZE];
static int initialized;

static int test_register(int kind, SOCKET handle)
{
    for (int i = 3; i < FD_SETSIZE; i++)
    {
        if (!types[i])
        {
            types[i] = kind;
            handles[i] = handle;
            return i;
        }
    }
    return -1;
}

static inline int test_socket(int family, int type, int protocol)
{
    if (!initialized)
    {
        WSADATA data;
        if (WSAStartup(MAKEWORD(2, 2), &data))
            return -1;
        if (_setmode(1, _O_BINARY) == -1)
            return -1;
        initialized = 1;
    }
    SOCKET s = socket(family, type, protocol);
    return (s == INVALID_SOCKET) ? -1 : test_register(1, s);
}

static inline int test_accept(int fd, struct sockaddr *addr, socklen_t *len)
{
    SOCKET s = accept(handles[fd], addr, len);
    return (s == INVALID_SOCKET) ? -1 : test_register(1, s);
}

static inline int test_connect(int fd, const struct sockaddr *a, socklen_t len)
{
    return connect(handles[fd], a, len);
}

static inline int test_bind(int fd, const struct sockaddr *a, socklen_t len)
{
    return bind(handles[fd], a, len);
}

static inline int test_listen(int fd, int backlog)
{
    return listen(handles[fd], backlog);
}

static inline int test_setsockopt(int fd, int level, int opt, const void *val, socklen_t len)
{
    return setsockopt(handles[fd], level, opt, val, len);
}

static inline int test_open(const char *name, int flags)
{
    int fd = _open(name, flags | _O_BINARY);
    return (fd == -1) ? -1 : test_register(2, (SOCKET)fd);
}

static inline int test_close(int fd)
{
    int kind = types[fd];
    types[fd] = 0;
    if (kind == 1)
        return closesocket(handles[fd]);
    return _close((int)handles[fd]);
}

static inline ssize_t test_read(int fd, void *buf, size_t len)
{
    if (types[fd] == 1)
        return recv(handles[fd], buf, (int)(len > 137 ? 137 : len), 0);
    return _read((int)handles[fd], buf, (unsigned int)len);
}

static inline ssize_t test_send(int fd, const void *buf, size_t len, int flags)
{
    return send(handles[fd], buf, (int)(len > 173 ? 173 : len), flags);
}

static inline int test_select(int max_fd, fd_set *reads, fd_set *writes,
                              fd_set *excepts, const struct timeval *timeout)
{
    fd_set input = *reads, translated;
    FD_ZERO(reads);
    FD_ZERO(&translated);
    for (int i = 0; i < max_fd; i++)
    {
        if (!FD_ISSET(i, &input))
            continue;
        if (types[i] == 2)
        {
            FD_SET(i, reads);
            return 1;
        }
        FD_SET(handles[i], &translated);
    }
    int n = select(0, &translated, writes, excepts, timeout);
    if (n > 0)
    {
        for (int i = 0; i < max_fd; i++)
        {
            if (FD_ISSET(i, &input) && FD_ISSET(handles[i], &translated))
                FD_SET(i, reads);
        }
    }
    return n;
}

static inline unsigned int test_sleep(unsigned int seconds)
{
    Sleep(seconds * 1000);
    return 0;
}

#define socket test_socket
#define accept test_accept
#define connect test_connect
#define bind test_bind
#define listen test_listen
#define setsockopt test_setsockopt
#define open test_open
#define close test_close
#define read test_read
#define send test_send
#define select test_select
#define sleep test_sleep
#endif

