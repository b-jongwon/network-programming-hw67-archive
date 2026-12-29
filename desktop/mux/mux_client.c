#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>
#include <errno.h>
#include <unistd.h>
#include <fcntl.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/select.h>

#define BUF_SIZE 1024

#define SENDER 1
#define RECEIVER 2

#define MSG_SEND 1
#define TERMINATE 2

typedef struct
{
    int cmd;
    char buf[BUF_SIZE+1];
}PACKET;

void error_handling(char *message);
unsigned short parse_port(char *text);
unsigned char choose_role(void);
int send_all(int fd, const void *buf, size_t len);
ssize_t read_file(int fd, char *buf);

int main(int argc, char *argv[])
{
    int fd1, fd2 = -1;
    int watch_fd, fd_max, fd_num;
    int sent = 0, result = 0;
    unsigned char role;
    ssize_t str_len;
    size_t recv_len = 0;

    struct sockaddr_in serv_addr;
    struct timeval timeout;
    fd_set reads, cpy_reads;
    PACKET send_packet, recv_packet;

    if (argc != 3)
    {
        printf("Usage : %s <IP> <port>\n", argv[0]);
        return 1;
    }

    memset(&serv_addr, 0, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(parse_port(argv[2]));
    if (inet_pton(AF_INET, argv[1], &serv_addr.sin_addr) != 1)
        error_handling("Invalid IPv4 address");

    role = choose_role();
    fd1 = socket(PF_INET, SOCK_STREAM, 0);
    if (fd1 == -1)
        error_handling("socket() error");

    if (role == SENDER)
    {
        fd2 = open("rfc1180.txt", O_RDONLY);
        if (fd2 == -1)
        {
            close(fd1);
            error_handling("open() error: rfc1180.txt");
        }
    }

    watch_fd = (role == SENDER) ? fd2 : fd1;
    fd_max = watch_fd;
    if (watch_fd >= FD_SETSIZE ||
        connect(fd1, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) == -1 ||
        send_all(fd1, &role, sizeof(role)) == -1)
    {
        if (fd2 != -1)
            close(fd2);
        close(fd1);
        error_handling("Connection setup error");
    }

    printf("Connected...........\n\n");
    if (role == SENDER)
    {
        printf("File Sender Start!\n");
        printf("Socket fd: %d, File fd: %d max_fd: %d\n", fd1, fd2, fd_max);
    }
    else
    {
        printf("File Receiver Start!\n");
        printf("Socket fd: %d max_fd: %d\n", fd1, fd_max);
    }
    fflush(stdout);

    FD_ZERO(&reads);
    FD_SET(watch_fd, &reads);

    while (1)
    {
        cpy_reads = reads;
        timeout.tv_sec = 3;
        timeout.tv_usec = 0;
        fd_num = select(fd_max + 1, &cpy_reads, NULL, NULL, &timeout);
        if (fd_num == -1)
        {
            if (errno == EINTR)
                continue;
            fputs("select() error\n", stderr);
            result = 1;
            break;
        }
        if (fd_num == 0 || !FD_ISSET(watch_fd, &cpy_reads))
            continue;

        if (role == SENDER)
        {
            memset(&send_packet, 0, sizeof(PACKET));
            str_len = read_file(fd2, send_packet.buf);
            if (str_len < 0)
            {
                fputs("file read error\n", stderr);
                result = 1;
                break;
            }
            if (str_len == 0)
                break;

            send_packet.cmd = MSG_SEND;
            if (sent)
                sleep(1);

            if (send_all(fd1, &send_packet, offsetof(PACKET, buf) + str_len) == -1)
            {
                fputs("send() error\n", stderr);
                result = 1;
                break;
            }
            printf("[Tx] File read len: %zd\n", str_len);
            fflush(stdout);
            sent = 1;

            if (str_len < BUF_SIZE)
                break;
        }
        else
        {
            str_len = read(fd1, (char *)&recv_packet + recv_len,
                           sizeof(PACKET) - recv_len);
            if (str_len < 0 && errno == EINTR)
                continue;
            if (str_len <= 0)
            {
                fputs("Connection closed before TERMINATE\n", stderr);
                result = 1;
                break;
            }

            recv_len += (size_t)str_len;
            if (recv_len < sizeof(PACKET))
                continue;
            recv_len = 0;

            if (recv_packet.cmd == MSG_SEND)
            {
                char *msg = recv_packet.buf;
                msg[BUF_SIZE] = '\0';
                printf("%s", msg);
                fflush(stdout);
            }
            else if (recv_packet.cmd == TERMINATE)
            {
                puts("[Rx] TERMINATE");
                break;
            }
            else
            {
                fputs("Received a wrong message\n", stderr);
                result = 1;
                break;
            }
        }
    }

    FD_CLR(watch_fd, &reads);
    if (fd2 != -1)
    {
        close(fd2);
        if (result == 0)
            printf("File Close: %d\n", fd2);
    }
    close(fd1);
    if (result == 0)
    {
        printf("Socket close: %d\n", fd1);
        if (role == SENDER)
            puts("Exit Client");
    }
    return result;
}

unsigned char choose_role(void)
{
    char line[BUF_SIZE+1];

    printf("---------------------------------------\n");
    printf(" Choose function\n");
    printf(" 1. Sender,   2: Receiver\n");
    printf("---------------------------------------\n");
    printf(" => ");
    fflush(stdout);

    if (fgets(line, sizeof(line), stdin) != NULL)
    {
        line[strcspn(line, "\r\n")] = '\0';
        if (strcmp(line, "1") == 0)
            return SENDER;
        if (strcmp(line, "2") == 0)
            return RECEIVER;
    }

    error_handling("Choose 1 (Sender) or 2 (Receiver)");
    return 0;
}

ssize_t read_file(int fd, char *buf)
{
    size_t len = 0;
    ssize_t n;

    while (len < BUF_SIZE)
    {
        n = read(fd, buf + len, BUF_SIZE - len);
        if (n < 0 && errno == EINTR)
            continue;
        if (n < 0)
            return -1;
        if (n == 0)
            break;
        len += (size_t)n;
    }
    return (ssize_t)len;
}

int send_all(int fd, const void *buf, size_t len)
{
    const char *p = buf;
    ssize_t n;

    while (len > 0)
    {
        n = send(fd, p, len, MSG_NOSIGNAL);
        if (n < 0 && errno == EINTR)
            continue;
        if (n <= 0)
            return -1;
        p += n;
        len -= (size_t)n;
    }
    return 0;
}

unsigned short parse_port(char *text)
{
    char *end;
    long port;

    errno = 0;
    port = strtol(text, &end, 10);
    if (errno != 0 || *text == '\0' || *end != '\0' || port < 1 || port > 65535)
        error_handling("Invalid port (1-65535)");
    return (unsigned short)port;
}

void error_handling(char *message)
{
    fputs(message, stderr);
    fputc('\n', stderr);
    exit(1);
}
