/* Student ID: YOUR_ID   Name: YOUR_NAME */
#include "ping.h"
int main(int argc, char **argv)
{
    if (argc != 3) {
        fprintf(stderr, "Usage: %s IPv4 port\n", argv[0]);
        return 1;
    }
    int fd = open_client(argv[1], argv[2]);
    char line[128];
    for (;;) {
        printf("count (1-10, 0=quit): ");
        fflush(stdout);
        if (!fgets(line, sizeof(line), stdin)) {
            REQ_PACKET fin = {FIN_REQ, 0};
            send_all(fd, &fin, sizeof(fin));
            puts("[Tx] FIN_REQ");
            break;
        }
        char *end;
        errno = 0;
        long count = strtol(line, &end, 10);
        int has_number = end != line;
        while (*end == ' ' || *end == '\t') ++end;
        if (errno || !has_number || (*end && *end != '\n') ||
            count < 0 || count > 10) {
            puts("Enter an integer from 0 to 10.");
            continue;
        }
        REQ_PACKET req = {count ? PING_REQ : FIN_REQ, (int)count};
        send_all(fd, &req, sizeof(req));
        if (!count) {
            puts("[Tx] FIN_REQ");
            break;
        }
        printf("[Tx] PING_REQ (count %ld)\n", count);
        int received = 0;
        for (;;) {
            RES_PACKET res;
            require_packet(fd, &res, sizeof(res));
            if (res.cmd == PING_RES) {
                res.msg[MSG_SIZE - 1] = '\0';
                printf("[Rx] PING_RES %s\n", res.msg);
                ++received;
            } else if (res.cmd == PING_END) {
                puts("[Rx] PING_END");
                if (received != count) {
                    fprintf(stderr, "Response count mismatch\n");
                    close(fd);
                    return 1;
                }
                break;
            } else {
                fprintf(stderr, "Unexpected cmd: %d\n", res.cmd);
                close(fd);
                return 1;
            }
        }
    }
    close(fd);
    puts("Exit Client");
    return 0;
}
