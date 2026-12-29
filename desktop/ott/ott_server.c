#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <fcntl.h>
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
#define MAX_CLNT 256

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

int clnt_cnt = 0;
int clnt_socks[MAX_CLNT];
pthread_mutex_t mutx;

void *handle_clnt(void *arg);
void remove_clnt(int clnt_sock, int ack_received);
int send_all(int sock, const void *buf, size_t len);
int recv_all(int sock, void *buf, size_t len);
ssize_t read_file(int fd, char *buf, size_t size);
unsigned short parse_port(const char *text);
void error_handling(const char *message);

int main(int argc, char *argv[])
{
    int serv_sock, clnt_sock;
    int option = 1, thread_error;
    int *sock_arg;
    struct sockaddr_in serv_adr, clnt_adr;
    socklen_t clnt_adr_sz;
    pthread_t t_id;

    if (argc != 2)
    {
        printf("Usage : %s <port>\n", argv[0]);
        return 1;
    }

    memset(&serv_adr, 0, sizeof(serv_adr));
    serv_adr.sin_family = AF_INET;
    serv_adr.sin_addr.s_addr = htonl(INADDR_ANY);
    serv_adr.sin_port = htons(parse_port(argv[1]));

    if (pthread_mutex_init(&mutx, NULL) != 0)
        error_handling("pthread_mutex_init() error");
    serv_sock = socket(PF_INET, SOCK_STREAM, 0);
    if (serv_sock == -1)
        error_handling("socket() error");
    if (setsockopt(serv_sock, SOL_SOCKET, SO_REUSEADDR,
                   &option, sizeof(option)) == -1)
        error_handling("setsockopt() error");
    if (bind(serv_sock, (struct sockaddr *)&serv_adr, sizeof(serv_adr)) == -1)
        error_handling("bind() error");
    if (listen(serv_sock, 5) == -1)
        error_handling("listen() error");

    printf("-----------------------\n");
    printf(" K-OTT Service Server\n");
    printf("-----------------------\n");
    fflush(stdout);

    while (1)
    {
        clnt_adr_sz = sizeof(clnt_adr);
        clnt_sock = accept(serv_sock, (struct sockaddr *)&clnt_adr, &clnt_adr_sz);
        if (clnt_sock == -1)
        {
            if (errno == EINTR || errno == ECONNABORTED)
                continue;
            error_handling("accept() error");
        }

        sock_arg = malloc(sizeof(*sock_arg));
        if (sock_arg == NULL)
        {
            close(clnt_sock);
            fputs("malloc() error\n", stderr);
            continue;
        }
        *sock_arg = clnt_sock;

        pthread_mutex_lock(&mutx);
        if (clnt_cnt == MAX_CLNT)
        {
            pthread_mutex_unlock(&mutx);
            free(sock_arg);
            close(clnt_sock);
            fputs("Too many clients\n", stderr);
            continue;
        }
        clnt_socks[clnt_cnt++] = clnt_sock;
        printf("Connected client IP: %s , clnt_sock=%d\n",
               inet_ntoa(clnt_adr.sin_addr), clnt_sock);
        fflush(stdout);
        pthread_mutex_unlock(&mutx);

        thread_error = pthread_create(&t_id, NULL, handle_clnt, sock_arg);
        if (thread_error != 0)
        {
            fprintf(stderr, "pthread_create() error: %s\n", strerror(thread_error));
            free(sock_arg);
            remove_clnt(clnt_sock, 0);
            continue;
        }
        thread_error = pthread_detach(t_id);
        if (thread_error != 0)
        {
            fprintf(stderr, "pthread_detach() error: %s\n", strerror(thread_error));
            pthread_join(t_id, NULL);
        }
    }
}

void *handle_clnt(void *arg)
{
    int clnt_sock = *((int *)arg);
    int fd = -1, type, buf_size;
    int ack_received = 0;
    char *buf;
    const char *type_name;
    ssize_t str_len;
    unsigned long long total_tx = 0;
    PACKET recv_packet, send_packet;

    free(arg);
    if (recv_all(clnt_sock, &recv_packet, sizeof(PACKET)) != 1)
        goto cleanup;
    if (recv_packet.command != FILE_REQ ||
        recv_packet.type < 1 || recv_packet.type > 3)
    {
        fputs("Invalid FILE_REQ\n", stderr);
        goto cleanup;
    }

    type = recv_packet.type;
    if (type == 1)
    {
        buf = send_packet.buf.basic_buf;
        buf_size = BASIC_BUF;
        type_name = "Basic";
    }
    else if (type == 2)
    {
        buf = send_packet.buf.standard_buf;
        buf_size = STANDARD_BUF;
        type_name = "Standard";
    }
    else
    {
        buf = send_packet.buf.premium_buf;
        buf_size = PREMIUM_BUF;
        type_name = "Premium";
    }

    fd = open("hw09.mp4", O_RDONLY);
    if (fd == -1)
    {
        perror("open() error: hw09.mp4");
        goto cleanup;
    }

    while (1)
    {
        memset(&send_packet, 0, sizeof(PACKET));
        str_len = read_file(fd, buf, (size_t)buf_size);
        if (str_len == -1)
        {
            perror("file read() error");
            goto cleanup;
        }

        send_packet.command = (str_len < buf_size) ? FILE_END : FILE_SENDING;
        send_packet.type = type;
        send_packet.len = (int)str_len;
        if (send_all(clnt_sock, &send_packet, sizeof(PACKET)) == -1)
            goto cleanup;
        total_tx += (unsigned long long)str_len;
        if (send_packet.command == FILE_END)
            break;
    }

    close(fd);
    fd = -1;
    pthread_mutex_lock(&mutx);
    printf("\nTotal Tx Bytes: %llu to Client %d (%s)\n", total_tx, clnt_sock, type_name);
    fflush(stdout);
    pthread_mutex_unlock(&mutx);

    if (recv_all(clnt_sock, &recv_packet, sizeof(PACKET)) == 1)
    {
        if (recv_packet.command == FILE_END_ACK && recv_packet.type == type)
            ack_received = 1;
        else
            fputs("Invalid FILE_END_ACK\n", stderr);
    }

cleanup:
    if (fd != -1)
        close(fd);
    remove_clnt(clnt_sock, ack_received);
    return NULL;
}

void remove_clnt(int clnt_sock, int ack_received)
{
    int i, j;

    pthread_mutex_lock(&mutx);
    for (i = 0; i < clnt_cnt; i++)
    {
        if (clnt_socks[i] == clnt_sock)
        {
            for (j = i; j < clnt_cnt - 1; j++)
                clnt_socks[j] = clnt_socks[j + 1];
            clnt_cnt--;
            break;
        }
    }
    close(clnt_sock);
    if (ack_received)
    {
        printf(" [Rx] FILE_END_ACK from Client %d => clnt_sock: %d closed.\n",
               clnt_sock, clnt_sock);
        fflush(stdout);
    }
    pthread_mutex_unlock(&mutx);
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

ssize_t read_file(int fd, char *buf, size_t size)
{
    size_t len = 0;
    ssize_t str_len;

    while (len < size)
    {
        str_len = read(fd, buf + len, size - len);
        if (str_len == -1 && errno == EINTR)
            continue;
        if (str_len == -1)
            return -1;
        if (str_len == 0)
            break;
        len += (size_t)str_len;
    }
    return (ssize_t)len;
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
