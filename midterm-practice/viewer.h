#ifndef STUDY_VIEWER_H
#define STUDY_VIEWER_H
#include "net.h"
/* Not specified in the photo: values chosen for this example. */
#define BUF_SIZE 100
#define FILE_REQ 1
#define FILE_RES 2
#define FILE_END 3
#define FILE_END_ACK 4
#define FILE_NOT_FOUND 5
typedef struct {
    int cmd;
    int buf_len;
    char buf[BUF_SIZE];
} PACKET;
#endif
