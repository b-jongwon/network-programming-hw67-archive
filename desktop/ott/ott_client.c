#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <time.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <pthread.h>

#define FILE_REQ 0
#define FILE_SENDING 1
#define FILE_END 2
#define FILE_END_ACK 3

#define BASIC_BUF 10
#define STANDARD_BUF 100
#define PREMIUM_BUF 1000

typedef struct
{
    int command;
    int type;
    union
    {
        char basic_buf[BASIC_BUF];
        char standard_buf[STANDARD_BUF];
        char premium_buf[PREMIUM_BUF];
    } buf;
    int len;
} PACKET;

int type;
int recv_result = 1;
struct timespec start;

void *recv_msg(void *arg);
int read_choice(const char *prompt, int max);
int send_all(int sock, const void *buf, size_t len);
int recv_all(int sock, void *buf, size_t len);
unsigned short parse_port(const char *text);
void error_handling(const char *message);

int main(int argc, char *argv[])
{
    int sock, choice, thread_error;
    struct sockaddr_in serv_addr;
    pthread_t rcv_thread;
    PACKET send_packet;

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

    while (1)
    {
        printf("-----------------------------------------------\n");
        printf("                K-OTT Service\n");
        printf("-----------------------------------------------\n");
        printf(" Choose a subscribe type\n");
        printf("-----------------------------------------------\n");
        type = read_choice("1: Basic, 2: Standard, 3: Premium, 4: quit: ", 4);
        if (type == 0 || type == 4)
        {
            printf("Exit program\n");
            return 0;
        }

        printf("-----------------------------------------------\n");
        choice = read_choice("1. Download, 2: Back to Main menu:  ", 2);
        if (choice == 0)
        {
            printf("Exit program\n");
            return 0;
        }
        if (choice == 1)
            break;
    }

    sock = socket(PF_INET, SOCK_STREAM, 0);
    if (sock == -1)
        error_handling("socket() error");
    if (connect(sock, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) == -1)
    {
        close(sock);
        error_handling("connect() error");
    }

    memset(&send_packet, 0, sizeof(PACKET));
    send_packet.command = FILE_REQ;
    send_packet.type = type;
    if (clock_gettime(CLOCK_MONOTONIC, &start) == -1)
    {
        close(sock);
        error_handling("clock_gettime() error");
    }
    if (send_all(sock, &send_packet, sizeof(PACKET)) == -1)
    {
        close(sock);
        error_handling("FILE_REQ send() error");
    }

    printf("\n");
    fflush(stdout);
    thread_error = pthread_create(&rcv_thread, NULL, recv_msg, &sock);
    if (thread_error != 0)
    {
        close(sock);
        fprintf(stderr, "pthread_create() error: %s\n", strerror(thread_error));
        return 1;
    }
    thread_error = pthread_join(rcv_thread, NULL);
    if (thread_error != 0)
    {
        fprintf(stderr, "pthread_join() error: %s\n", strerror(thread_error));
        return 1;
    }

    close(sock);
    if (recv_result == 0)
        printf("Client closed\n");
    return recv_result;
}

void *recv_msg(void *arg)
{
    int sock = *((int *)arg);
    int buf_size;
    unsigned long long total_rx = 0;
    long long elapsed_ns, elapsed_ms;
    struct timespec end;
    PACKET recv_packet, send_packet;

    if (type == 1)
        buf_size = BASIC_BUF;
    else if (type == 2)
        buf_size = STANDARD_BUF;
    else
        buf_size = PREMIUM_BUF;

    while (1)
    {
        if (recv_all(sock, &recv_packet, sizeof(PACKET)) != 1)
        {
            fputs("Connection closed before FILE_END\n", stderr);
            return NULL;
        }
        if (recv_packet.type != type || recv_packet.len < 0 || recv_packet.len > buf_size ||
            (recv_packet.command != FILE_SENDING && recv_packet.command != FILE_END) ||
            (recv_packet.command == FILE_SENDING && recv_packet.len == 0))
        {
            fputs("Received a wrong message\n", stderr);
            return NULL;
        }

        total_rx += (unsigned int)recv_packet.len;
        if (recv_packet.command == FILE_SENDING)
        {
            printf(".");
            fflush(stdout);
            continue;
        }

        if (clock_gettime(CLOCK_MONOTONIC, &end) == -1)
        {
            fputs("clock_gettime() error\n", stderr);
            return NULL;
        }
        memset(&send_packet, 0, sizeof(PACKET));
        send_packet.command = FILE_END_ACK;
        send_packet.type = type;
        if (send_all(sock, &send_packet, sizeof(PACKET)) == -1)
        {
            fputs("FILE_END_ACK send() error\n", stderr);
            return NULL;
        }

        elapsed_ns = (long long)(end.tv_sec - start.tv_sec) * 1000000000LL +
                     end.tv_nsec - start.tv_nsec;
        elapsed_ms = elapsed_ns / 1000000LL;
        printf("\nFile Transmission Finished\n");
        printf("Total received bytes: %llu\n", total_rx);
        printf("Downloading time: %lld msec\n", elapsed_ms);
        fflush(stdout);
        recv_result = 0;
        return NULL;
    }
}

int read_choice(const char *prompt, int max)
{
    char line[128], *end;
    long choice;
    int ch;

    while (1)
    {
        printf("%s", prompt);
        fflush(stdout);
        if (fgets(line, sizeof(line), stdin) == NULL)
        {
            if (ferror(stdin) && errno == EINTR)
            {
                clearerr(stdin);
                continue;
            }
            if (ferror(stdin))
                error_handling("stdin read error");
            return 0;
        }
        if (strchr(line, '\n') == NULL && strlen(line) == sizeof(line) - 1)
        {
            while ((ch = getchar()) != '\n' && ch != EOF)
            {
            }
            fputs("Invalid choice\n", stderr);
            continue;
        }
        line[strcspn(line, "\r\n")] = '\0';
        errno = 0;
        choice = strtol(line, &end, 10);
        if (errno == 0 && *line != '\0' && *end == '\0' && choice >= 1 && choice <= max)
            return (int)choice;
        fputs("Invalid choice\n", stderr);
    }
}

int send_all(int sock, const void *buf, size_t len)
{
    const char *p = buf;
    ssize_t str_len;

    while (len > 0)
    {
        str_len = send(sock, p, len, MSG_NOSIGNAL);
        if (str_len == -1 && errno == EINTR)
            continue;
        if (str_len <= 0)
            return -1;
        p += str_len;
        len -= (size_t)str_len;
    }
    return 0;
}

int recv_all(int sock, void *buf, size_t len)
{
    char *p = buf;
    size_t received = 0;
    ssize_t str_len;

    while (received < len)
    {
        str_len = recv(sock, p + received, len - received, 0);
        if (str_len == -1 && errno == EINTR)
            continue;
        if (str_len == -1)
            return -1;
        if (str_len == 0)
        {
            if (received == 0)
                return 0;
            errno = ECONNRESET;
            return -1;
        }
        received += (size_t)str_len;
    }
    return 1;
}

unsigned short parse_port(const char *text)
{
    char *end;
    long port;

    errno = 0;
    port = strtol(text, &end, 10);
    if (errno != 0 || *text == '\0' || *end != '\0' || port < 1 || port > 65535)
        error_handling("Invalid port (1-65535)");
    return (unsigned short)port;
}

void error_handling(const char *message)
{
    fputs(message, stderr);
    fputc('\n', stderr);
    exit(1);
}
