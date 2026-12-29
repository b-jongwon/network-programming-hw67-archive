#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <unistd.h>

#define BUF_SIZE 100
#define FILE_REQ 1
#define FILE_RES 2
#define FILE_END 3
#define FILE_END_ACK 4
#define FILE_NOT_FOUND 5

typedef struct {
    int cmd;
    int buf_len;
    char buf[BUF_SIZE + 1];
} PACKET;

/* TCP is a byte stream: one send/recv may handle only part of a packet. */
static int send_packet(int sock, const PACKET *pkt)
{
    size_t done = 0;
    while (done < sizeof(*pkt)) {
        ssize_t n = send(sock, (const char *)pkt + done,
                         sizeof(*pkt) - done, 0);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) return -1;
        done += (size_t)n;
    }
    return 0;
}

static int recv_packet(int sock, PACKET *pkt)
{
    size_t done = 0;
    while (done < sizeof(*pkt)) {
        ssize_t n = recv(sock, (char *)pkt + done,
                         sizeof(*pkt) - done, 0);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) return -1;
        done += (size_t)n;
    }
    if (pkt->buf_len < 0 || pkt->buf_len > BUF_SIZE) return -1;
    pkt->buf[pkt->buf_len] = '\0';
    return 0;
}

/* Fill a block even if read() returns fewer bytes than requested. */
static int read_block(int fd, char *buf)
{
    int done = 0;
    while (done < BUF_SIZE) {
        ssize_t n = read(fd, buf + done, (size_t)(BUF_SIZE - done));
        if (n < 0 && errno == EINTR) continue;
        if (n < 0) return -1;
        if (n == 0) break;
        done += (int)n;
    }
    return done;
}

static int parse_port(const char *text)
{
    char *end;
    long port = strtol(text, &end, 10);
    if (*text == '\0' || *end != '\0' || port < 1 || port > 65535)
        return -1;
    return (int)port;
}

int main(int argc, char **argv)
{
    int listener = -1, client = -1, file = -1, result = EXIT_FAILURE;
    int port, opt = 1;
    size_t tx_count = 0, tx_bytes = 0;
    struct sockaddr_in addr;
    struct stat st;
    PACKET pkt;
    char filename[BUF_SIZE + 1];

    if (argc != 2 || (port = parse_port(argv[1])) < 0) {
        fprintf(stderr, "Usage: %s <port:1-65535>\n", argv[0]);
        return EXIT_FAILURE;
    }
    signal(SIGPIPE, SIG_IGN);
    setvbuf(stdout, NULL, _IOLBF, 0);
    listener = socket(AF_INET, SOCK_STREAM, 0);
    if (listener < 0) { perror("socket"); goto cleanup; }
    if (setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        perror("setsockopt"); goto cleanup;
    }
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons((unsigned short)port);
    if (bind(listener, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("bind"); goto cleanup;
    }
    if (listen(listener, 1) < 0) { perror("listen"); goto cleanup; }
    printf("------------------------------\nTCP Remote File View Server\n------------------------------\n");
    do { client = accept(listener, NULL, NULL); }
    while (client < 0 && errno == EINTR);
    if (client < 0) { perror("accept"); goto cleanup; }
    if (recv_packet(client, &pkt) < 0) {
        fprintf(stderr, "Failed to receive FILE_REQ.\n"); goto cleanup;
    }
    if (pkt.cmd != FILE_REQ || pkt.buf_len == 0 ||
        memchr(pkt.buf, '\0', (size_t)pkt.buf_len) != NULL) {
        fprintf(stderr, "Invalid FILE_REQ.\n"); goto cleanup;
    }
    memcpy(filename, pkt.buf, (size_t)pkt.buf_len + 1);
    printf("[Rx] cmd: %d, file_name: %s\n", pkt.cmd, filename);

    /* Only a file in the server's current working directory is requested. */
    if (strchr(filename, '/') == NULL && strcmp(filename, ".") != 0 &&
        strcmp(filename, "..") != 0) file = open(filename, O_RDONLY);
    if (file < 0 || fstat(file, &st) < 0 || !S_ISREG(st.st_mode)) {
        memset(&pkt, 0, sizeof(pkt));
        pkt.cmd = FILE_NOT_FOUND;
        pkt.buf_len = (int)strlen(filename);
        memcpy(pkt.buf, filename, (size_t)pkt.buf_len);
        if (send_packet(client, &pkt) < 0) { perror("send"); goto cleanup; }
        printf("[Tx] cmd: %d, %s: File Not Found\n", pkt.cmd, filename);
        result = EXIT_SUCCESS;
        goto cleanup;
    }

    /* Keep one byte of lookahead so a 100-byte final block uses FILE_END. */
    for (;;) {
        int len, last;
        char next;
        ssize_t n;
        memset(&pkt, 0, sizeof(pkt));
        len = read_block(file, pkt.buf);
        if (len < 0) { perror("read"); goto cleanup; }
        last = len < BUF_SIZE;
        if (!last) {
            do { n = read(file, &next, 1); } while (n < 0 && errno == EINTR);
            if (n < 0) { perror("read"); goto cleanup; }
            last = n == 0;
            if (!last && lseek(file, -1, SEEK_CUR) < 0) {
                perror("lseek"); goto cleanup;
            }
        }
        pkt.cmd = last ? FILE_END : FILE_RES;
        pkt.buf_len = len;
        pkt.buf[len] = '\0';
        if (tx_count > 0) sleep(1);
        if (send_packet(client, &pkt) < 0) { perror("send"); goto cleanup; }
        ++tx_count;
        tx_bytes += (size_t)len;
        printf("[Tx] cmd: %d, len: %3d, total_tx_cnt: %3zu, total_tx_bytes: %zu\n",
               pkt.cmd, len, tx_count, tx_bytes);
        if (pkt.cmd == FILE_END) break;
    }
    close(file);
    file = -1;
    if (recv_packet(client, &pkt) < 0) {
        fprintf(stderr, "Failed to receive FILE_END_ACK.\n"); goto cleanup;
    }
    if (pkt.cmd != FILE_END_ACK || pkt.buf_len != 0) {
        fprintf(stderr, "Expected FILE_END_ACK.\n"); goto cleanup;
    }
    printf("[Rx] cmd: %d, FILE_END_ACK\n", pkt.cmd);
    result = EXIT_SUCCESS;

cleanup:
    if (file >= 0) close(file);
    if (client >= 0) close(client);
    if (listener >= 0) close(listener);
    printf("----------------------------------------\nTotal Tx count: %zu, bytes: %zu\nTCP Server Socket Close!\n----------------------------------------\n",
           tx_count, tx_bytes);
    return result;
}
