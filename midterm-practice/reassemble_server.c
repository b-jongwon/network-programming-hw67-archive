/* Student ID: YOUR_ID   Name: YOUR_NAME */
#include "reassemble.h"
int main(int argc, char **argv)
{
    if (argc != 2) {
        fprintf(stderr, "Usage: %s port\n", argv[0]);
        return 1;
    }
    int fd = open_server(argv[1]);
    DATA file_data[MAX_LINE] = {0};
    int expected = 1, success = 0;
    REQ_PACKET req;
    while (recv_all(fd, &req, sizeof(req))) {
        if (req.cmd == FILE_SEND) {
            RES_PACKET res = {FILE_RES, req.seq, NOT_OK};
            printf("[Rx] cmd: %d, seq: %d", req.cmd, req.seq);
            if (expected <= MAX_LINE && req.seq == expected) {
                DATA *d = &file_data[req.seq - 1];
                d->seq = req.seq;
                memcpy(d->buf, req.buf, BUF_SIZE);
                d->buf[BUF_SIZE - 1] = '\0';
                ++expected;
                ++success;
                res.result = OK;
                printf(" --> Success Count: %d", success);
            }
            if (success == MAX_LINE) {
                puts(" --> Reassembled All Data");
                print_data(file_data);
                res.cmd = RX_DONE;
                res.result = OK;
                send_all(fd, &res, sizeof(res));
                puts("[Tx] RX_DONE");
                require_packet(fd, &req, sizeof(req));
                if (req.cmd != RX_DONE_ACK) {
                    fprintf(stderr, "Expected RX_DONE_ACK\n");
                    close(fd);
                    return 1;
                }
                puts("[Rx] RX_DONE_ACK");
                break;
            }
            printf(" --> [Tx] cmd: %d, seq: %d, result: %s\n",
                   res.cmd, res.seq, res.result ? "OK" : "NOT_OK");
            send_all(fd, &res, sizeof(res));
        } else {
            fprintf(stderr, "Unexpected cmd: %d\n", req.cmd);
            close(fd);
            return 1;
        }
    }
    close(fd);
    puts("Exit Server");
    return success == MAX_LINE ? 0 : 1;
}
