/* Student ID: YOUR_ID   Name: YOUR_NAME */
#include "letters.h"
int main(int argc, char **argv)
{
    if (argc != 3) {
        fprintf(stderr, "Usage: %s IPv4 port\n", argv[0]);
        return 1;
    }
    srand((unsigned int)time(NULL));
    int fd = open_client(argv[1], argv[2]);
    for (;;) {
        REQ_PACKET req = {0};
        req.cmd = GAME_REQ;
        req.ch = (char)('A' + rand() % 26);
        send_all(fd, &req, sizeof(req));
        printf("[Tx] GAME_REQ ch: %c\n", req.ch);
        RES_PACKET res;
        require_packet(fd, &res, sizeof(res));
        if (res.cmd == GAME_RES) {
            printf("[Rx] GAME_RES result: %d\n", res.result);
            show_letters(res.board);
        } else if (res.cmd == GAME_END) {
            puts("[Rx] GAME_END");
            puts("No empty space. Exit this program");
            break;
        } else {
            fprintf(stderr, "Unexpected cmd: %d\n", res.cmd);
            close(fd);
            return 1;
        }
    }
    close(fd);
    return 0;
}
