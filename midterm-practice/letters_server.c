/* Student ID: YOUR_ID   Name: YOUR_NAME */
#include "letters.h"
int main(int argc, char **argv)
{
    if (argc != 2) {
        fprintf(stderr, "Usage: %s port\n", argv[0]);
        return 1;
    }
    char original[BOARD_SIZE][BOARD_SIZE];
    char matched[BOARD_SIZE][BOARD_SIZE] = {{0}};
    srand((unsigned int)time(NULL));
    for (int i = 0; i < BOARD_SIZE; ++i)
        for (int j = 0; j < BOARD_SIZE; ++j)
            original[i][j] = (char)('A' + rand() % 26);
    show_letters(original);
    int fd = open_server(argv[1]), count = 0;
    REQ_PACKET req;
    while (recv_all(fd, &req, sizeof(req))) {
        if (req.cmd != GAME_REQ || req.ch < 'A' || req.ch > 'Z') {
            fprintf(stderr, "Invalid request\n");
            close(fd);
            return 1;
        }
        for (int i = 0; i < BOARD_SIZE; ++i)
            for (int j = 0; j < BOARD_SIZE; ++j)
                if (!matched[i][j] && original[i][j] == req.ch) {
                    matched[i][j] = req.ch;
                    ++count;
                }
        printf("[Rx] GAME_REQ ch: %c, count: %d\n", req.ch, count);
        puts("Original Board     Matched Board");
        for (int i = 0; i < BOARD_SIZE; ++i) {
            for (int j = 0; j < BOARD_SIZE; ++j)
                printf("%c ", original[i][j]);
            printf("       ");
            for (int j = 0; j < BOARD_SIZE; ++j)
                printf("%c ", matched[i][j] ? matched[i][j] : '.');
            putchar('\n');
        }
        RES_PACKET res = {0};
        res.cmd = count == 25 ? GAME_END : GAME_RES;
        res.result = count == 25 ? 0 : count;
        memcpy(res.board, matched, sizeof(matched));
        send_all(fd, &res, sizeof(res));
        printf("[Tx] cmd: %d, result: %d\n", res.cmd, res.result);
        if (res.cmd == GAME_END) break;
    }
    close(fd);
    puts("Exit Server Program");
    return count == 25 ? 0 : 1;
}
