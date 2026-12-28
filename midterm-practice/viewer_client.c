/* Student ID: YOUR_ID   Name: YOUR_NAME */
#include "viewer.h"
int main(int argc, char **argv)
{
    if (argc != 3) {
        fprintf(stderr, "Usage: %s IPv4 port\n", argv[0]);
        return 1;
    }
    PACKET req = {0};
    printf("File name: ");
    fflush(stdout);
    char name[BUF_SIZE + 2];
    if (!fgets(name, sizeof(name), stdin)) return 1;
    size_t len = strcspn(name, "\r\n");
    if (!len || len >= BUF_SIZE) {
        fprintf(stderr, "File name needs 1-99 bytes\n");
        return 1;
    }
    memcpy(req.buf, name, len);
    req.cmd = FILE_REQ;
    req.buf_len = (int)len;
    int fd = open_client(argv[1], argv[2]);
    send_all(fd, &req, sizeof(req));
    puts("[Tx] FILE_REQ");
    int calls = 0;
    size_t total = 0;
    for (;;) {
        PACKET res;
        require_packet(fd, &res, sizeof(res));
        if (res.cmd == FILE_NOT_FOUND) {
            puts("[Rx] FILE_NOT_FOUND");
            close(fd);
            return 0;
        } else if (res.cmd == FILE_RES || res.cmd == FILE_END) {
            if (res.buf_len < 0 || res.buf_len > BUF_SIZE) {
                fprintf(stderr, "Invalid buf_len\n");
                close(fd);
                return 1;
            }
            ++calls;
            total += (size_t)res.buf_len;
            printf("[Rx] %s bytes: %d, calls: %d, total: %zu\n",
                   res.cmd == FILE_RES ? "FILE_RES" : "FILE_END",
                   res.buf_len, calls, total);
            if (fwrite(res.buf, 1, (size_t)res.buf_len, stdout) !=
                (size_t)res.buf_len) die("stdout");
            putchar('\n');
            if (res.cmd == FILE_END) {
                PACKET ack = {0};
                ack.cmd = FILE_END_ACK;
                send_all(fd, &ack, sizeof(ack));
                puts("[Tx] FILE_END_ACK");
                break;
            }
        } else {
            fprintf(stderr, "Unexpected cmd: %d\n", res.cmd);
            close(fd);
            return 1;
        }
    }
    close(fd);
    puts("Exit Client");
    return 0;
}
