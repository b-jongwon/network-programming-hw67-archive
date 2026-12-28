/* Student ID: YOUR_ID   Name: YOUR_NAME */
#include "viewer.h"
int main(int argc, char **argv)
{
    if (argc != 2) {
        fprintf(stderr, "Usage: %s port\n", argv[0]);
        return 1;
    }
    int fd = open_server(argv[1]);
    PACKET req;
    require_packet(fd, &req, sizeof(req));
    if (req.cmd != FILE_REQ || req.buf_len < 1 ||
        req.buf_len >= BUF_SIZE) {
        fprintf(stderr, "Invalid file request\n");
        close(fd);
        return 1;
    }
    req.buf[req.buf_len] = '\0';
    printf("[Rx] FILE_REQ %s\n", req.buf);
    FILE *fp = fopen(req.buf, "rb");
    if (!fp) {
        PACKET missing = {0};
        missing.cmd = FILE_NOT_FOUND;
        send_all(fd, &missing, sizeof(missing));
        puts("[Tx] FILE_NOT_FOUND");
        close(fd);
        return 0;
    }
    /* One-block lookahead identifies the final chunk exactly. */
    char current[BUF_SIZE], next[BUF_SIZE];
    size_t n = fread(current, 1, BUF_SIZE, fp);
    if (ferror(fp)) die("fread");
    int calls = 0;
    size_t total = 0;
    for (;;) {
        size_t m = fread(next, 1, BUF_SIZE, fp);
        if (ferror(fp)) die("fread");
        PACKET res = {0};
        res.cmd = m ? FILE_RES : FILE_END;
        res.buf_len = (int)n;
        memcpy(res.buf, current, n);
        sleep(1);
        send_all(fd, &res, sizeof(res));
        ++calls;
        total += n;
        printf("[Tx] %s bytes: %zu, calls: %d, total: %zu\n",
               m ? "FILE_RES" : "FILE_END", n, calls, total);
        if (!m) break;
        memcpy(current, next, m);
        n = m;
    }
    fclose(fp);
    require_packet(fd, &req, sizeof(req));
    if (req.cmd != FILE_END_ACK) {
        fprintf(stderr, "Expected FILE_END_ACK\n");
        close(fd);
        return 1;
    }
    puts("[Rx] FILE_END_ACK");
    close(fd);
    puts("Exit Server");
    return 0;
}
