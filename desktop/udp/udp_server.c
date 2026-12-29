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
void print_boards(char board[BOARD_SIZE][BOARD_SIZE],
                  char found[BOARD_SIZE][BOARD_SIZE]);

int main(int argc, char *argv[])
{
    int serv_sock;
    int i, j;
    unsigned short port;
    ssize_t str_len;
    struct sockaddr_in serv_addr, clnt_addr;
    socklen_t clnt_addr_size;
    char board[BOARD_SIZE][BOARD_SIZE];
    unsigned char recv_buf[sizeof(REQ_PACKET) + 1];
    REQ_PACKET recv_packet;
    RES_PACKET send_packet;

    if (argc != 2)
    {
        printf("Usage : %s <port>\n", argv[0]);
        return 1;
    }
    port = parse_port(argv[1]);

    serv_sock = socket(PF_INET, SOCK_DGRAM, 0);
    if (serv_sock == -1)
        error_handling("socket() error");

    memset(&serv_addr, 0, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    serv_addr.sin_port = htons(port);
    if (bind(serv_sock, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) == -1)
        error_handling("bind() error");

    srand(time(NULL));
    for (i = 0; i < BOARD_SIZE; i++)
    {
        for (j = 0; j < BOARD_SIZE; j++)
            board[i][j] = 'A' + (rand() % 26);
    }

    memset(&send_packet, 0, sizeof(send_packet));
    memset(send_packet.board, ' ', sizeof(send_packet.board));

    printf("---------------------------------\n");
    printf("   Finding Alphabet Game Server\n");
    printf("---------------------------------\n");
    print_boards(board, send_packet.board);

    while (1)
    {
        clnt_addr_size = sizeof(clnt_addr);
        str_len = recvfrom(serv_sock, recv_buf, sizeof(recv_buf), 0,
                           (struct sockaddr *)&clnt_addr, &clnt_addr_size);
        if (str_len == -1)
        {
            if (errno == EINTR)
                continue;
            error_handling("recvfrom() error");
        }
        // 잘못된 크기나 명령은 보드 상태를 변경하지 않고 무시한다.
        if (str_len != (ssize_t)sizeof(REQ_PACKET))
            continue;
        memcpy(&recv_packet, recv_buf, sizeof(recv_packet));
        if (recv_packet.cmd != GAME_REQ ||
            recv_packet.ch < 'A' || recv_packet.ch > 'Z')
            continue;

        printf("[Server] Rx cmd=%d, ch=%c\n", recv_packet.cmd, recv_packet.ch);

        // PDF 실행 예시: 이번 문자를 비교하기 전에 빈칸을 확인한다.
        // 마지막 칸을 맞춘 요청에는 GAME_RES, 다음 요청에는 GAME_END.
        int has_empty = 0;
        for (i = 0; i < BOARD_SIZE; i++)
        {
            for (j = 0; j < BOARD_SIZE; j++)
            {
                if (send_packet.board[i][j] == ' ')
                    has_empty = 1;
            }
        }

        send_packet.result = 0;
        if (!has_empty)
        {
            send_packet.cmd = GAME_END;
        }
        else
        {
            send_packet.cmd = GAME_RES;
            for (i = 0; i < BOARD_SIZE; i++)
            {
                for (j = 0; j < BOARD_SIZE; j++)
                {
                    // 원본과 비교하므로 이미 맞춘 문자도 총개수를 반환한다.
                    if (board[i][j] == recv_packet.ch)
                    {
                        send_packet.board[i][j] = recv_packet.ch;
                        send_packet.result++;
                    }
                }
            }
        }

        sleep(1);
        str_len = sendto(serv_sock, &send_packet, sizeof(send_packet), 0,
                         (struct sockaddr *)&clnt_addr, clnt_addr_size);
        if (str_len != (ssize_t)sizeof(send_packet))
            error_handling("sendto() error");
        printf("[Server] Tx cmd=%d, result=%d\n",
               send_packet.cmd, send_packet.result);

        if (send_packet.cmd == GAME_END)
        {
            printf("No empty space. Exit this program.\n");
            break;
        }
        print_boards(board, send_packet.board);
    }

    close(serv_sock);
    printf("Exit Server Program\n");
    return 0;
}

void print_boards(char board[BOARD_SIZE][BOARD_SIZE],
                  char found[BOARD_SIZE][BOARD_SIZE])
{
    int i, j;
    printf("+-------------------+ +-------------------+\n");
    for (i = 0; i < BOARD_SIZE; i++)
    {
        printf("|");
        for (j = 0; j < BOARD_SIZE; j++)
            printf(" %c |", board[i][j]);
        printf(" |");
        for (j = 0; j < BOARD_SIZE; j++)
            printf(" %c |", found[i][j]);
        printf("\n+-------------------+ +-------------------+\n");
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
