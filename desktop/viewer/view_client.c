#include <arpa/inet.h>
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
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
    int sock = -1, port, result = EXIT_FAILURE;
    size_t rx_count = 0, rx_bytes = 0, len;
    struct sockaddr_in addr;
    PACKET pkt;
    char filename[BUF_SIZE + 2];

    if (argc != 3 || (port = parse_port(argv[2])) < 0) {
        fprintf(stderr, "Usage: %s <server IPv4> <port:1-65535>\n", argv[0]);
        return EXIT_FAILURE;
    }
    signal(SIGPIPE, SIG_IGN);
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons((unsigned short)port);
    if (inet_pton(AF_INET, argv[1], &addr.sin_addr) != 1) {
        fprintf(stderr, "Invalid server IPv4 address.\n"); return EXIT_FAILURE;
    }
    printf("Input file name: ");
    fflush(stdout);
    if (fgets(filename, sizeof(filename), stdin) == NULL) {
        fprintf(stderr, "No file name supplied.\n"); return EXIT_FAILURE;
    }
    filename[strcspn(filename, "\r\n")] = '\0';
    len = strlen(filename);
    if (len == 0 || len > BUF_SIZE) {
        fprintf(stderr, "File name must be 1-100 bytes.\n"); return EXIT_FAILURE;
    }
    sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) { perror("socket"); goto cleanup; }
    if (connect(sock, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("connect"); goto cleanup;
    }
    memset(&pkt, 0, sizeof(pkt));
    pkt.cmd = FILE_REQ;
    pkt.buf_len = (int)len;
    memcpy(pkt.buf, filename, len);
    if (send_packet(sock, &pkt) < 0) { perror("send"); goto cleanup; }
    printf("[Tx] cmd: %d, file name: %s\n", pkt.cmd, filename);
    for (;;) {
        if (recv_packet(sock, &pkt) < 0) {
            fprintf(stderr, "Connection closed or invalid/incomplete packet.\n");
            goto cleanup;
        }
        if (pkt.cmd == FILE_RES || pkt.cmd == FILE_END) {
            if (pkt.cmd == FILE_RES && pkt.buf_len == 0) {
                fprintf(stderr, "Empty FILE_RES.\n"); goto cleanup;
            }
            /* fwrite prints exactly buf_len bytes, including the last block. */
            if (fwrite(pkt.buf, 1, (size_t)pkt.buf_len, stdout) != (size_t)pkt.buf_len ||
                fflush(stdout) == EOF) {
                perror("stdout"); goto cleanup;
            }
            ++rx_count;
            rx_bytes += (size_t)pkt.buf_len;
            if (pkt.cmd == FILE_END) {
                printf("\n---------------------------\n[Rx] cmd: %d, FILE_END\n", pkt.cmd);
                memset(&pkt, 0, sizeof(pkt));
                pkt.cmd = FILE_END_ACK;
                if (send_packet(sock, &pkt) < 0) { perror("send"); goto cleanup; }
                printf("[Tx] cmd: %d, FILE_END_ACK\n", pkt.cmd);
                result = EXIT_SUCCESS;
                break;
            }
        } else if (pkt.cmd == FILE_NOT_FOUND) {
            printf("[Rx] cmd: %d, %s: File Not Found\n", pkt.cmd, filename);
            result = EXIT_SUCCESS;
            break;
        } else {
            fprintf(stderr, "Unexpected cmd: %d\n", pkt.cmd);
            goto cleanup;
        }
    }
cleanup:
    if (sock >= 0) close(sock);
    printf("------------------------------------\nTotal Rx count: %zu, bytes: %zu\nTCP Client Socket Close!\n------------------------------------\n",
           rx_count, rx_bytes);
    return result;
}
