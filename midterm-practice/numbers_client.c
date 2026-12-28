/* Student ID: YOUR_ID   Name: YOUR_NAME */
#include "numbers.h"
int main(int argc, char **argv)
{
    if (argc != 3) {
        fprintf(stderr, "Usage: %s IPv4 port\n", argv[0]);
        return 1;
    }
    srand((unsigned int)time(NULL));
    int fd = open_client(argv[1], argv[2]);
    for (;;) {
        REQ_PACKET req = {GAME_REQ, rand() % 25 + 1};
        send_all(fd, &req, sizeof(req));
        printf("[Tx] GAME_REQ num: %d\n", req.num);
        RES_PACKET res;
        require_packet(fd, &res, sizeof(res));
        if (res.cmd != GAME_RES) {
            fprintf(stderr, "Expected GAME_RES\n");
            close(fd);
            return 1;
        }
        printf("[Rx] cmd: %d, num: %d, count: %d\n",
               res.cmd, res.num, res.count);
        show_board(res.game_board);
        if (res.count == BOARD_SIZE * BOARD_SIZE) {
            require_packet(fd, &res, sizeof(res));
            if (res.cmd != GAME_END) {
                fprintf(stderr, "Expected GAME_END\n");
                close(fd);
                return 1;
            }
            puts("[Rx] GAME_END");
            REQ_PACKET ack = {GAME_END_ACK, 0};
            send_all(fd, &ack, sizeof(ack));
            puts("[Tx] GAME_END_ACK");
            break;
        }
    }
    close(fd);
    puts("Exit Client Program");
    return 0;
}
