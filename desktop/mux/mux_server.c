#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>
#include <errno.h>
#include <unistd.h>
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
int send_all(int fd, const void *buf, size_t len);
void forward_packet(int sender_sock, int fd_max, const int client_role[],
                    const PACKET *packet);

int main(int argc, char *argv[])
{
    int serv_sock, clnt_sock;
    int fd_max, fd_num, i;
    int option = 1;
    int client_role[FD_SETSIZE] = {0};
    int client_count = 0, receiver_count = 0;
    int sender_sock = -1, started = 0;
    unsigned char role;
    ssize_t str_len;
    size_t recv_len = 0;
    const size_t header_len = offsetof(PACKET, buf);
    const size_t send_len = header_len + BUF_SIZE;

    struct sockaddr_in serv_addr, clnt_addr;
    socklen_t clnt_addr_size;
    struct timeval timeout;
    fd_set reads, cpy_reads;
    PACKET recv_packet, end_packet;

    if (argc != 2)
    {
        printf("Usage : %s <port>\n", argv[0]);
        return 1;
    }

    memset(&serv_addr, 0, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    serv_addr.sin_port = htons(parse_port(argv[1]));

    serv_sock = socket(PF_INET, SOCK_STREAM, 0);
    if (serv_sock == -1 || serv_sock >= FD_SETSIZE)
        error_handling("socket() error");
    if (setsockopt(serv_sock, SOL_SOCKET, SO_REUSEADDR, &option, sizeof(option)) == -1)
        error_handling("setsockopt() error");
    if (bind(serv_sock, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) == -1)
        error_handling("bind() error");
    if (listen(serv_sock, 5) == -1)
        error_handling("listen() error");

    FD_ZERO(&reads);
    FD_SET(serv_sock, &reads);
    fd_max = serv_sock;

    memset(&recv_packet, 0, sizeof(PACKET));
    memset(&end_packet, 0, sizeof(PACKET));
    end_packet.cmd = TERMINATE;

    while (!started || client_count > 0)
    {
        cpy_reads = reads;
        if (!started && sender_sock != -1)
            FD_CLR(sender_sock, &cpy_reads);

        timeout.tv_sec = 3;
        timeout.tv_usec = 0;
        fd_num = select(fd_max + 1, &cpy_reads, NULL, NULL, &timeout);
        if (fd_num == -1)
        {
            if (errno == EINTR)
                continue;
            error_handling("select() error");
        }
        if (fd_num == 0)
            continue;

        for (i = 0; i <= fd_max; i++)
        {
            if (!FD_ISSET(i, &cpy_reads) || !FD_ISSET(i, &reads))
                continue;

            if (i == serv_sock)
            {
                clnt_addr_size = sizeof(clnt_addr);
                clnt_sock = accept(serv_sock, (struct sockaddr *)&clnt_addr,
                                   &clnt_addr_size);
                if (clnt_sock == -1)
                {
                    if (errno == EINTR || errno == ECONNABORTED)
                        continue;
                    error_handling("accept() error");
                }
                if (clnt_sock >= FD_SETSIZE || client_count == 3)
                {
                    close(clnt_sock);
                    continue;
                }

                FD_SET(clnt_sock, &reads);
                if (fd_max < clnt_sock)
                    fd_max = clnt_sock;
                client_count++;
                printf("connected client: %d (fd_max: %d)\n", clnt_sock, fd_max);
                fflush(stdout);
                continue;
            }

            if (client_role[i] == 0)
            {
                str_len = read(i, &role, sizeof(role));
                if (str_len < 0 && errno == EINTR)
                    continue;

                if (str_len == 1 && role == SENDER && sender_sock == -1)
                {
                    client_role[i] = SENDER;
                    sender_sock = i;
                }
                else if (str_len == 1 && role == RECEIVER && receiver_count < 2)
                {
                    client_role[i] = RECEIVER;
                    receiver_count++;
                }
                else
                {
                    if (str_len == 1)
                        fputs("Client role is invalid or already taken\n", stderr);
                    FD_CLR(i, &reads);
                    close(i);
                    client_count--;
                    printf("closed client: %d\n", i);
                    fflush(stdout);
                }

                if (sender_sock != -1 && receiver_count == 2)
                {
                    started = 1;
                    FD_CLR(serv_sock, &reads);
                    close(serv_sock);
                    serv_sock = -1;
                }
                continue;
            }

            if (client_role[i] == SENDER)
            {
                str_len = read(i, (char *)&recv_packet + recv_len, send_len - recv_len);
                if (str_len > 0)
                {
                    recv_len += (size_t)str_len;
                    if (recv_len == send_len)
                    {
                        if (recv_packet.cmd == MSG_SEND)
                            forward_packet(i, fd_max, client_role, &recv_packet);
                        else
                            fputs("Received a wrong message\n", stderr);
                        memset(&recv_packet, 0, sizeof(PACKET));
                        recv_len = 0;
                    }
                    continue;
                }

                if (str_len < 0 && errno == EINTR)
                    continue;
                if (str_len < 0)
                    fputs("read() error\n", stderr);

                if (str_len == 0 && recv_len > header_len && recv_packet.cmd == MSG_SEND)
                    forward_packet(i, fd_max, client_role, &recv_packet);
            }
            else
            {
                str_len = read(i, &role, sizeof(role));
                if (str_len > 0 || (str_len < 0 && errno == EINTR))
                    continue;
                receiver_count--;
            }

            FD_CLR(i, &reads);
            close(i);
            client_role[i] = 0;
            client_count--;

            if (i == sender_sock)
            {
                sender_sock = -1;
                printf("closed client: %d\n", i);
                fflush(stdout);

                for (int fd = 0; fd <= fd_max; fd++)
                {
                    if (client_role[fd] != RECEIVER)
                        continue;
                    if (send_all(fd, &end_packet, sizeof(PACKET)) == -1)
                    {
                        fputs("TERMINATE send() error\n", stderr);
                        continue;
                    }
                    printf("[Tx] TERMINATE to [%d]\n", fd);
                    fflush(stdout);
                }
            }
        }
    }

    puts("Server Close");
    return 0;
}

void forward_packet(int sender_sock, int fd_max, const int client_role[],
                    const PACKET *packet)
{
    int i;

    for (i = 0; i <= fd_max; i++)
    {
        if (client_role[i] != RECEIVER)
            continue;
        if (send_all(i, packet, sizeof(PACKET)) == -1)
        {
            fprintf(stderr, "send() error: client [%d]\n", i);
            continue;
        }

        printf("Forward  client [%d] ---> client [%d] (%zu Bytes)\n",
               sender_sock, i, sizeof(PACKET));
        fflush(stdout);
    }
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
