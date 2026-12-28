#ifndef STUDY_PING_H
#define STUDY_PING_H
#include "net.h"
#define PING_REQ 1
#define PING_RES 2
#define PING_END 3
#define FIN_REQ 4
#define MSG_SIZE 100
typedef struct { int cmd; int count; } REQ_PACKET;
typedef struct { int cmd; char msg[MSG_SIZE]; } RES_PACKET;
#endif
