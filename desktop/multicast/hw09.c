#define _DEFAULT_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <time.h>
#include <unistd.h>
#include <signal.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <sys/wait.h>

#define BUF_SIZE 1024
#define MESSAGE_LIMIT 100
#define INPUT_SIZE (MESSAGE_LIMIT * 4 + 2)
#define TTL 64

struct ip_mreq join_adr;

volatile sig_atomic_t terminate_requested = 0;
volatile sig_atomic_t child_ready = 0;
volatile sig_atomic_t child_exited = 0;
volatile sig_atomic_t close_notice = 0;

void error_handling(const char *message);
void signal_handler(int sig);
unsigned short parse_port(const char *text);
int read_message(char *message, size_t size);
int receiver(const struct sockaddr_in *mul_adr, pid_t parent_pid);
int sender(const struct sockaddr_in *mul_adr, const char *name, pid_t child_pid);

int main(int argc, char *argv[])
{
    pid_t pid;
    struct sockaddr_in mul_adr;
    struct sigaction act;

    if (argc != 4)
    {
        printf("Usage: ./hw07 <GroupIP> <PORT> <Name>\n");
        return 1;
    }

    memset(&mul_adr, 0, sizeof(mul_adr));
    mul_adr.sin_family = AF_INET;
    mul_adr.sin_port = htons(parse_port(argv[2]));
    if (inet_pton(AF_INET, argv[1], &mul_adr.sin_addr) != 1 ||
        !IN_MULTICAST(ntohl(mul_adr.sin_addr.s_addr)))
        error_handling("Invalid multicast IPv4 address");

    if (argv[3][0] == '\0' ||
        strlen(argv[3]) > BUF_SIZE - (INPUT_SIZE - 2) - 14 ||
        strpbrk(argv[3], "\r\n") != NULL)
        error_handling("Invalid or too long name");

    if (setvbuf(stdin, NULL, _IONBF, 0) != 0)
        error_handling("stdin buffering error");

    memset(&act, 0, sizeof(act));
    act.sa_handler = signal_handler;
    sigemptyset(&act.sa_mask);
    act.sa_flags = 0;
    if (sigaction(SIGTERM, &act, NULL) == -1 ||
        sigaction(SIGUSR1, &act, NULL) == -1 ||
        sigaction(SIGUSR2, &act, NULL) == -1 ||
        sigaction(SIGCHLD, &act, NULL) == -1)
        error_handling("sigaction() error");

    pid = fork();
    if (pid == -1)
        error_handling("fork() error");
    if (pid == 0)
        return receiver(&mul_adr, getppid());

    return sender(&mul_adr, argv[3], pid);
}

void signal_handler(int sig)
{
    if (sig == SIGTERM)
        terminate_requested = 1;
    else if (sig == SIGUSR2)
        child_ready = 1;
    else if (sig == SIGUSR1)
        close_notice = 1;
    else if (sig == SIGCHLD)
        child_exited = 1;
}

int receiver(const struct sockaddr_in *mul_adr, pid_t parent_pid)
{
    int recv_sock, option = 1, result = 0;
    int ready_count;
    ssize_t str_len;
    char buf[BUF_SIZE];
    struct sockaddr_in adr;
    struct timeval timeout;
    fd_set reads;

    recv_sock = socket(PF_INET, SOCK_DGRAM, 0);
    if (recv_sock == -1 || recv_sock >= FD_SETSIZE)
        error_handling("receiver socket() error");
    if (setsockopt(recv_sock, SOL_SOCKET, SO_REUSEADDR,
                   &option, sizeof(option)) == -1)
        error_handling("SO_REUSEADDR error");

    memset(&adr, 0, sizeof(adr));
    adr.sin_family = AF_INET;
    adr.sin_addr = mul_adr->sin_addr;
    adr.sin_port = mul_adr->sin_port;
    if (bind(recv_sock, (struct sockaddr *)&adr, sizeof(adr)) == -1)
        error_handling("bind() error");

    memset(&join_adr, 0, sizeof(join_adr));
    join_adr.imr_multiaddr = mul_adr->sin_addr;
    join_adr.imr_interface.s_addr = htonl(INADDR_ANY);
    if (setsockopt(recv_sock, IPPROTO_IP, IP_ADD_MEMBERSHIP,
                   &join_adr, sizeof(join_adr)) == -1)
        error_handling("IP_ADD_MEMBERSHIP error");

    if (kill(parent_pid, SIGUSR2) == -1)
        error_handling("receiver ready signal error");

    while (!terminate_requested)
    {
        FD_ZERO(&reads);
        FD_SET(recv_sock, &reads);
        timeout.tv_sec = 1;
        timeout.tv_usec = 0;
        ready_count = select(recv_sock + 1, &reads, NULL, NULL, &timeout);
        if (ready_count == -1)
        {
            if (errno == EINTR)
                continue;
            perror("select() error");
            result = 1;
            break;
        }
        if (terminate_requested)
            break;
        if (ready_count == 0)
            continue;

        str_len = recvfrom(recv_sock, buf, sizeof(buf) - 1, 0, NULL, NULL);
        if (str_len == -1)
        {
            if (errno == EINTR)
                continue;
            perror("recvfrom() error");
            result = 1;
            break;
        }
        if (terminate_requested)
            break;
        buf[str_len] = '\0';
        fputs(buf, stdout);
        fflush(stdout);
    }

    if (terminate_requested)
    {
        puts("SIGTERM: Multicast Receiver terminate!");
        fflush(stdout);
    }

    if (kill(parent_pid, SIGUSR1) == -1)
        result = 1;
    else
    {
        while (!close_notice && getppid() == parent_pid)
            sleep(1);
    }

    if (setsockopt(recv_sock, IPPROTO_IP, IP_DROP_MEMBERSHIP,
                   &join_adr, sizeof(join_adr)) == -1)
    {
        perror("IP_DROP_MEMBERSHIP error");
        result = 1;
    }
    else
        puts("Multicast drop membership and Exit");

    close(recv_sock);
    puts("[Child] recv_sock closed");
    fflush(stdout);
    return result;
}

int sender(const struct sockaddr_in *mul_adr, const char *name, pid_t child_pid)
{
    int send_sock, time_live = TTL, result = 0;
    int input_result, message_len, status;
    pid_t waited_pid;
    ssize_t str_len;
    time_t t;
    struct tm *p;
    struct timeval timeout;
    fd_set reads;
    int ready_count;
    char message[INPUT_SIZE];
    char buf[BUF_SIZE];

    send_sock = socket(PF_INET, SOCK_DGRAM, 0);
    if (send_sock == -1)
    {
        perror("sender socket() error");
        result = 1;
        goto cleanup;
    }
    if (setsockopt(send_sock, IPPROTO_IP, IP_MULTICAST_TTL,
                   &time_live, sizeof(time_live)) == -1)
    {
        perror("IP_MULTICAST_TTL error");
        result = 1;
        goto cleanup;
    }

    while (!child_ready && !child_exited && !terminate_requested)
        sleep(1);

    while (!terminate_requested && !close_notice && !child_exited)
    {
        FD_ZERO(&reads);
        FD_SET(STDIN_FILENO, &reads);
        timeout.tv_sec = 1;
        timeout.tv_usec = 0;
        ready_count = select(STDIN_FILENO + 1, &reads, NULL, NULL, &timeout);
        if (ready_count == -1)
        {
            if (errno == EINTR)
                continue;
            perror("stdin select() error");
            result = 1;
            break;
        }
        if (ready_count == 0 || terminate_requested || close_notice || child_exited)
            continue;

        input_result = read_message(message, sizeof(message));
        if (input_result == 0)
            break;
        if (input_result == -1)
        {
            result = 1;
            break;
        }
        if (input_result == 2)
            continue;
        if (terminate_requested || close_notice || child_exited)
            break;
        if (strcmp(message, "q") == 0 || strcmp(message, "Q") == 0)
            break;

        t = time(NULL);
        p = localtime(&t);
        if (t == (time_t)-1 || p == NULL)
        {
            fputs("localtime() error\n", stderr);
            result = 1;
            break;
        }
        message_len = snprintf(buf, sizeof(buf),
                               "%02d:%02d:%02d [%s] %s\n",
                               p->tm_hour, p->tm_min, p->tm_sec, name, message);
        if (message_len < 0 || (size_t)message_len >= sizeof(buf))
        {
            fputs("Message is too long\n", stderr);
            result = 1;
            break;
        }
        do
        {
            str_len = sendto(send_sock, buf, (size_t)message_len, 0,
                             (const struct sockaddr *)mul_adr, sizeof(*mul_adr));
        } while (str_len == -1 && errno == EINTR && !terminate_requested);
        if (str_len != message_len)
        {
            perror("sendto() error");
            result = 1;
            break;
        }
    }

cleanup:
    if (!child_exited)
    {
        if (kill(child_pid, SIGTERM) == -1 && errno != ESRCH)
        {
            perror("kill(SIGTERM) error");
            result = 1;
        }
        while (!close_notice && !child_exited)
            sleep(1);
    }

    if (send_sock != -1)
    {
        close(send_sock);
        puts("[Parent] send_sock closed");
        fflush(stdout);
    }
    if (!child_exited && kill(child_pid, SIGUSR1) == -1 && errno != ESRCH)
    {
        perror("parent close signal error");
        result = 1;
    }

    do
    {
        waited_pid = waitpid(child_pid, &status, 0);
    } while (waited_pid == -1 && errno == EINTR);
    if (waited_pid == -1 || !WIFEXITED(status) || WEXITSTATUS(status) != 0)
        result = 1;
    return result;
}

int read_message(char *message, size_t size)
{
    size_t i;
    int ch, characters = 0;

    errno = 0;
    if (fgets(message, (int)size, stdin) == NULL)
    {
        if (ferror(stdin) && errno == EINTR)
        {
            clearerr(stdin);
            return 2;
        }
        if (ferror(stdin))
        {
            perror("stdin read error");
            return -1;
        }
        return 0;
    }

    if (strchr(message, '\n') == NULL && strlen(message) == size - 1)
    {
        while ((ch = getchar()) != '\n' && ch != EOF)
        {
        }
        fputs("Message must be at most 100 characters\n", stderr);
        return 2;
    }
    message[strcspn(message, "\r\n")] = '\0';

    for (i = 0; message[i] != '\0'; i++)
    {
        if (((unsigned char)message[i] & 0xc0) != 0x80)
            characters++;
    }
    if (characters > MESSAGE_LIMIT)
    {
        fputs("Message must be at most 100 characters\n", stderr);
        return 2;
    }
    return 1;
}

unsigned short parse_port(const char *text)
{
    char *end;
    long port;

    errno = 0;
    port = strtol(text, &end, 10);
    if (errno != 0 || *text == '\0' || *end != '\0' || port < 1 || port > 65535)
        error_handling("Invalid port (1-65535)");
    return (unsigned short)port;
}

void error_handling(const char *message)
{
    fputs(message, stderr);
    fputc('\n', stderr);
    exit(1);
}
