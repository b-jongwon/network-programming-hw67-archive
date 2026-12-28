#ifndef STUDY_NUMBERS_H
#define STUDY_NUMBERS_H
#include "net.h"
#define BOARD_SIZE 5
#define GAME_REQ 1
#define GAME_RES 2
#define GAME_END 3
#define GAME_END_ACK 4
typedef struct { int cmd; int num; } REQ_PACKET;
typedef struct {
    int cmd;
    int num;
    int game_board[BOARD_SIZE][BOARD_SIZE];
    int count;
} RES_PACKET;

static void show_board(const int board[BOARD_SIZE][BOARD_SIZE])
{
    for (int i = 0; i < BOARD_SIZE; ++i) {
        for (int j = 0; j < BOARD_SIZE; ++j) {
            if (board[i][j]) printf("%3d", board[i][j]);
            else printf("  .");
        }
        putchar('\n');
    }
}
#endif
