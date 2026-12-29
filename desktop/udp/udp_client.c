#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <errno.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define BOARD_SIZE 5
// cmd type
#define GAME_REQ 1
#define GAME_RES 2
#define GAME_END 3

// Request Packet: Client -> Server
typedef struct
{
    int cmd; // GAME_REQ
    char ch; // 알파벳 대문자 하나 전송
} REQ_PACKET;

// Response Packet: Server -> Client
typedef struct
{
    int cmd; // GAME_RES, GAME_END
    char board[BOARD_SIZE][BOARD_SIZE]; // 맞춘 알파벳만 저장
    int result; // 요청한 알파벳의 개수
} RES_PACKET;

void error_handling(char *message);
unsigned short parse_port(char *text);
void print_board(char board[BOARD_SIZE][BOARD_SIZE]);

int main(int argc, char *argv[])
{
    int sock;
    unsigned short port;
    ssize_t str_len;
    struct sockaddr_in serv_addr, from_addr;
    socklen_t from_addr_size;
    unsigned char recv_buf[sizeof(RES_PACKET) + 1];
    REQ_PACKET send_packet;
    RES_PACKET recv_packet;

    if (argc != 3)
    {
        printf("Usage : %s <IP> <port>\n", argv[0]);
        return 1;
    }
    port = parse_port(argv[2]);

    memset(&serv_addr, 0, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(port);
    if (inet_pton(AF_INET, argv[1], &serv_addr.sin_addr) != 1)
        error_handling("Invalid IPv4 address");

    sock = socket(PF_INET, SOCK_DGRAM, 0);
    if (sock == -1)
        error_handling("socket() error");

    srand(time(NULL));
    printf("---------------------------------\n");
    printf("   Finding Alphabet Game Client\n");
    printf("---------------------------------\n");

    while (1)
    {
        memset(&send_packet, 0, sizeof(send_packet));
        send_packet.cmd = GAME_REQ;
        send_packet.ch = 'A' + (rand() % 26);
        str_len = sendto(sock, &send_packet, sizeof(send_packet), 0,
                         (struct sockaddr *)&serv_addr, sizeof(serv_addr));
        if (str_len != (ssize_t)sizeof(send_packet))
            error_handling("sendto() error");
        printf("[Client] Tx cmd=%d, ch=%c\n", send_packet.cmd, send_packet.ch);
        fflush(stdout);

        // 유효한 서버 응답을 받은 뒤에만 다음 랜덤 문자를 전송한다.
        while (1)
        {
            from_addr_size = sizeof(from_addr);
            str_len = recvfrom(sock, recv_buf, sizeof(recv_buf), 0,
                               (struct sockaddr *)&from_addr, &from_addr_size);
            if (str_len == -1)
            {
                if (errno == EINTR)
                    continue;
                error_handling("recvfrom() error");
            }
            if (str_len != (ssize_t)sizeof(RES_PACKET))
                continue;
            if (from_addr.sin_addr.s_addr != serv_addr.sin_addr.s_addr ||
                from_addr.sin_port != serv_addr.sin_port)
                continue;

            memcpy(&recv_packet, recv_buf, sizeof(recv_packet));
            if (recv_packet.cmd == GAME_RES || recv_packet.cmd == GAME_END)
                break;
        }

        printf("[Client] Rx cmd=%d, result=%d\n",
               recv_packet.cmd, recv_packet.result);
        if (recv_packet.cmd == GAME_END)
        {
            printf("No empty space. Exit this program.\n");
            break;
        }
        print_board(recv_packet.board);
    }

    close(sock);
    printf("Exit Client Program\n");
    return 0;
}

void print_board(char board[BOARD_SIZE][BOARD_SIZE])
{
    int i, j;
    printf("+-------------------+\n");
    for (i = 0; i < BOARD_SIZE; i++)
    {
        printf("|");
        for (j = 0; j < BOARD_SIZE; j++)
            printf(" %c |", board[i][j]);
        printf("\n+-------------------+\n");
    }
    printf("\n");
    fflush(stdout);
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
