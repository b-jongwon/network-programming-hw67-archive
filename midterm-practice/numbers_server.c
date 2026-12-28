/* Student ID: YOUR_ID   Name: YOUR_NAME */
#include "numbers.h"
int main(int argc, char **argv)
{
    if (argc != 2) {
        fprintf(stderr, "Usage: %s port\n", argv[0]);
        return 1;
    }
    int original[BOARD_SIZE][BOARD_SIZE];
    int matched[BOARD_SIZE][BOARD_SIZE] = {0};
    srand((unsigned int)time(NULL));
    for (int i = 0; i < BOARD_SIZE; ++i)
        for (int j = 0; j < BOARD_SIZE; ++j)
            original[i][j] = rand() % 25 + 1;
    puts("Initial Board");
    show_board(original);
    int fd = open_server(argv[1]), count = 0;
    REQ_PACKET req;
    while (recv_all(fd, &req, sizeof(req))) {
        if (req.cmd != GAME_REQ || req.num < 1 || req.num > 25) {
            fprintf(stderr, "Invalid request\n");
            close(fd);
            return 1;
        }
        for (int i = 0; i < BOARD_SIZE; ++i)
            for (int j = 0; j < BOARD_SIZE; ++j)
                if (!matched[i][j] && original[i][j] == req.num) {
                    matched[i][j] = req.num;
                    ++count;
                }
        printf("[Rx] cmd: %d, num: %d, count: %d\n",
               req.cmd, req.num, count);
        puts("Unmatched Board        Matched Board");
        for (int i = 0; i < BOARD_SIZE; ++i) {
            for (int j = 0; j < BOARD_SIZE; ++j) {
                if (matched[i][j]) printf("  .");
                else printf("%3d", original[i][j]);
            }
            printf("        ");
            for (int j = 0; j < BOARD_SIZE; ++j) {
                if (matched[i][j]) printf("%3d", matched[i][j]);
                else printf("  .");
            }
            putchar('\n');
        }
        RES_PACKET res = {0};
        res.cmd = GAME_RES;
        res.num = req.num;
        res.count = count;
        memcpy(res.game_board, matched, sizeof(matched));
        sleep(1);
        send_all(fd, &res, sizeof(res));
        printf("[Tx] GAME_RES num: %d, count: %d\n", req.num, count);
        if (count == BOARD_SIZE * BOARD_SIZE) {
            res.cmd = GAME_END;
            send_all(fd, &res, sizeof(res));
            puts("[Tx] GAME_END");
            require_packet(fd, &req, sizeof(req));
            if (req.cmd != GAME_END_ACK) {
                fprintf(stderr, "Expected GAME_END_ACK\n");
                close(fd);
                return 1;
            }
            puts("[Rx] GAME_END_ACK");
            break;
        }
    }
    close(fd);
    puts("Exit Server Program");
    return count == 25 ? 0 : 1;
}
