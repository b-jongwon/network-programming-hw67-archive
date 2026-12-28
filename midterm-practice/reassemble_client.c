/* Student ID: YOUR_ID   Name: YOUR_NAME */
#include "reassemble.h"
int main(int argc, char **argv)
{
    if (argc != 3) {
        fprintf(stderr, "Usage: %s IPv4 port\n", argv[0]);
        return 1;
    }
    DATA file_data[MAX_LINE] = {0};
    FILE *fp = fopen("message.txt", "r");
    if (!fp) die("message.txt");
    for (int i = 0; i < MAX_LINE; ++i) {
        if (!fgets(file_data[i].buf, BUF_SIZE, fp)) {
            fprintf(stderr, "message.txt needs exactly 10 lines\n");
            fclose(fp);
            return 1;
        }
        size_t len = strlen(file_data[i].buf);
        if (len && file_data[i].buf[len - 1] == '\n') {
            file_data[i].buf[--len] = '\0';
            if (len && file_data[i].buf[len - 1] == '\r')
                file_data[i].buf[--len] = '\0';
        } else {
            int c = fgetc(fp);
            if (c != '\n' && c != EOF) {
                fprintf(stderr, "Line exceeds 99 bytes\n");
                fclose(fp);
                return 1;
            }
        }
        file_data[i].seq = i + 1;
    }
    if (fgetc(fp) != EOF) {
        fprintf(stderr, "More than 10 lines\n");
        fclose(fp);
        return 1;
    }
    if (ferror(fp)) die("read file");
    fclose(fp);
    puts("Read File Data");
    print_data(file_data);
    srand((unsigned int)time(NULL));
    int fd = open_client(argv[1], argv[2]);
    for (;;) {
        int index = rand() % MAX_LINE;
        REQ_PACKET req = {0};
        req.cmd = FILE_SEND;
        req.seq = file_data[index].seq;
        memcpy(req.buf, file_data[index].buf, BUF_SIZE);
        sleep(1);
        send_all(fd, &req, sizeof(req));
        printf("[Tx] cmd: %d, SEQ: %d", req.cmd, req.seq);
        RES_PACKET res;
        require_packet(fd, &res, sizeof(res));
        if (res.cmd == FILE_RES) {
            printf(" --> [Rx] cmd: %d, SEQ: %d, result: %s\n",
                   res.cmd, res.seq, res.result ? "OK" : "NOT_OK");
        } else if (res.cmd == RX_DONE) {
            puts(" --> [Rx] RX_DONE");
            REQ_PACKET ack = {0};
            ack.cmd = RX_DONE_ACK;
            ack.seq = res.seq;
            send_all(fd, &ack, sizeof(ack));
            puts("[Tx] RX_DONE_ACK");
            break;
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
