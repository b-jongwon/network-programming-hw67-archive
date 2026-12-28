#ifndef REASSEMBLE_H
#define REASSEMBLE_H
#include "net.h"
#define BUF_SIZE 100
#define MAX_LINE 10
#define FILE_SEND 1
#define FILE_RES 2
#define RX_DONE 3
#define RX_DONE_ACK 4
#define NOT_OK 0
#define OK 1
typedef struct { int seq; char buf[BUF_SIZE]; } DATA;
typedef struct { int cmd; int seq; char buf[BUF_SIZE]; } REQ_PACKET;
typedef struct { int cmd; int seq; int result; } RES_PACKET;

static void print_data(const DATA data[MAX_LINE])
{
    puts("--------------------------------------------------");
    for (int i = 0; i < MAX_LINE; ++i)
        printf("seq [%2d] %s\n", data[i].seq, data[i].buf);
    puts("--------------------------------------------------");
}
#endif
