#ifndef STUDY_LETTERS_H
#define STUDY_LETTERS_H
#include "net.h"
#define BOARD_SIZE 5
#define GAME_REQ 0
#define GAME_RES 1
#define GAME_END 2
typedef struct { int cmd; char ch; } REQ_PACKET;
typedef struct {
    int cmd;
    char board[BOARD_SIZE][BOARD_SIZE];
    int result;
} RES_PACKET;
static void show_letters(const char b[BOARD_SIZE][BOARD_SIZE])
{
    for (int i = 0; i < BOARD_SIZE; ++i) {
        for (int j = 0; j < BOARD_SIZE; ++j)
            printf("%c ", b[i][j] ? b[i][j] : '.');
        putchar('\n');
    }
}
#endif
