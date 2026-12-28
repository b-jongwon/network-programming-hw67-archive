/* Student ID: YOUR_ID   Name: YOUR_NAME */
#include "ping.h"
int main(int argc, char **argv)
{
    if (argc != 2) {
        fprintf(stderr, "Usage: %s port\n", argv[0]);
        return 1;
    }
    int fd = open_server(argv[1]);
    REQ_PACKET req;
    while (recv_all(fd, &req, sizeof(req))) {
        if (req.cmd == FIN_REQ) {
            puts("[Rx] FIN_REQ");
            break;
        } else if (req.cmd == PING_REQ) {
            if (req.count < 1 || req.count > 10) {
                fprintf(stderr, "Invalid count\n");
                close(fd);
                return 1;
            }
            printf("[Rx] PING_REQ (count %d)\n", req.count);
            for (int i = 1; i <= req.count; ++i) {
                sleep(1);
                time_t now = time(NULL);
                struct tm *tm_now = localtime(&now);
                if (!tm_now) die("localtime");
                char stamp[16];
                if (!strftime(stamp, sizeof(stamp), "%H:%M:%S", tm_now))
                    die("strftime");
                RES_PACKET res = {0};
                res.cmd = PING_RES;
                snprintf(res.msg, sizeof(res.msg),
                         "Ping(%s) count: %d", stamp, i);
                send_all(fd, &res, sizeof(res));
                printf("[Tx] PING_RES %s\n", res.msg);
            }
            RES_PACKET end = {0};
            end.cmd = PING_END;
            send_all(fd, &end, sizeof(end));
            puts("[Tx] PING_END");
        } else {
            fprintf(stderr, "Unexpected cmd: %d\n", req.cmd);
            close(fd);
            return 1;
        }
    }
    close(fd);
    puts("Exit Server");
    return 0;
}
