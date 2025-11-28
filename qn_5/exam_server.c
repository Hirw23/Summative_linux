// exam_server.c
// Compile: gcc -pthread -o exam_server exam_server.c
// Run: ./exam_server 5555
//
// Behaviour:
// - Listens on provided port
// - Accepts up to 4 concurrent authenticated students
// - For each authenticated student: sends QUESTION, receives ANSWER,
//   sends FEEDBACK and broadcasts active student list when it changes.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <pthread.h>
#include <stdint.h>
#include <signal.h>

#define MAX_CLIENTS 4
#define MAX_NAME_LEN 64
#define BACKLOG 8
#define BUF_MAX 4096

// If set to 1, messages are XOR-obfuscated with a fixed key.
// NOTE: This is NOT cryptographically secure. For true security, use TLS/OpenSSL.
#define USE_XOR_OBFUSCATION 0
const char *XOR_KEY = "myexamkey";

typedef struct {
    int sock;
    char username[MAX_NAME_LEN];
    int authenticated;
} client_t;

client_t *clients[MAX_CLIENTS];
int client_count = 0;

pthread_mutex_t clients_lock = PTHREAD_MUTEX_INITIALIZER;

// The exam question and correct answer
const char *QUESTION = "What is 2 + 2?\nA) 3\nB) 4\nC) 5\nChoose A/B/C:";
const char *CORRECT_ANSWER = "B";

// Utility: XOR obfuscation (optional)
void obfuscate(char *buf, size_t len) {
#if USE_XOR_OBFUSCATION
    size_t keylen = strlen(XOR_KEY);
    for (size_t i = 0; i < len; ++i) buf[i] ^= XOR_KEY[i % keylen];
#endif
}

// Send framed message: 4-byte length (network order) + payload
int send_msg(int sock, const char *msg) {
    uint32_t len = (uint32_t) strlen(msg);
    uint32_t len_net = htonl(len);
    // copy because we might obfuscate
    char *payload = malloc(len + 1);
    if (!payload) return -1;
    memcpy(payload, msg, len+1);
    obfuscate(payload, len);

    ssize_t w = write(sock, &len_net, sizeof(len_net));
    if (w != sizeof(len_net)) { free(payload); return -1; }
    ssize_t total = 0;
    while (total < (ssize_t)len) {
        ssize_t n = write(sock, payload + total, len - total);
        if (n <= 0) { free(payload); return -1; }
        total += n;
    }
    free(payload);
    return 0;
}

// Receive framed message (allocates buffer; caller must free)
char *recv_msg(int sock) {
    uint32_t len_net;
    ssize_t r = read(sock, &len_net, sizeof(len_net));
    if (r == 0) return NULL; // closed
    if (r < 0) return NULL;
    if (r != sizeof(len_net)) {
        // read remaining if partial (simple loop)
        ssize_t need = sizeof(len_net) - r;
        char *p = (char*)&len_net + r;
        while (need > 0) {
            ssize_t rr = read(sock, p, need);
            if (rr <= 0) return NULL;
            need -= rr; p += rr;
        }
    }
    uint32_t len = ntohl(len_net);
    if (len == 0) { // empty payload
        char *empty = malloc(1);
        empty[0] = '\0';
        return empty;
    }
    if (len > BUF_MAX) return NULL; // too big
    char *buf = malloc(len + 1);
    if (!buf) return NULL;
    size_t rec = 0;
    while (rec < len) {
        ssize_t n = read(sock, buf + rec, len - rec);
        if (n <= 0) { free(buf); return NULL; }
        rec += n;
    }
    buf[len] = '\0';
    obfuscate(buf, len);
    return buf;
}

// Broadcast current active user list to all authenticated clients
void broadcast_active_list() {
    pthread_mutex_lock(&clients_lock);
    // build comma-separated list
    char list[1024] = {0};
    int first = 1;
    for (int i=0;i<MAX_CLIENTS;i++) {
        if (clients[i] && clients[i]->authenticated) {
            if (!first) strncat(list, ",", sizeof(list)-strlen(list)-1);
            strncat(list, clients[i]->username, sizeof(list)-strlen(list)-1);
            first = 0;
        }
    }
    char msg[1200];
    snprintf(msg, sizeof(msg), "ACTIVE:%s", list);
    for (int i=0;i<MAX_CLIENTS;i++) {
        if (clients[i] && clients[i]->authenticated) {
            send_msg(clients[i]->sock, msg);
        }
    }
    pthread_mutex_unlock(&clients_lock);
}

// Remove client from clients[] and broadcast
void remove_client(int idx) {
    pthread_mutex_lock(&clients_lock);
    if (clients[idx]) {
        close(clients[idx]->sock);
        free(clients[idx]);
        clients[idx] = NULL;
        client_count--;
    }
    pthread_mutex_unlock(&clients_lock);
    broadcast_active_list();
}

// Find empty slot; return index or -1
int add_client_slot(client_t *c) {
    pthread_mutex_lock(&clients_lock);
    int idx = -1;
    if (client_count >= MAX_CLIENTS) {
        pthread_mutex_unlock(&clients_lock);
        return -1;
    }
    for (int i=0;i<MAX_CLIENTS;i++) {
        if (clients[i] == NULL) {
            clients[i] = c;
            client_count++;
            idx = i;
            break;
        }
    }
    pthread_mutex_unlock(&clients_lock);
    return idx;
}

// Check if username already active
int username_exists(const char *username) {
    int found = 0;
    pthread_mutex_lock(&clients_lock);
    for (int i=0;i<MAX_CLIENTS;i++) {
        if (clients[i] && clients[i]->authenticated && strcmp(clients[i]->username, username) == 0) {
            found = 1; break;
        }
    }
    pthread_mutex_unlock(&clients_lock);
    return found;
}

// Handler for each client
void *client_thread(void *arg) {
    client_t *c = (client_t*)arg;
    int sock = c->sock;
    int my_index = -1;

    // Try to add to registry
    my_index = add_client_slot(c);
    if (my_index == -1) {
        send_msg(sock, "ERROR:Server full. Try later.");
        close(sock);
        free(c);
        pthread_exit(NULL);
    }

    // 1) Expect AUTH:<username>
    char *auth_msg = recv_msg(sock);
    if (!auth_msg) { remove_client(my_index); pthread_exit(NULL); }

    if (strncmp(auth_msg, "AUTH:", 5) != 0) {
        send_msg(sock, "AUTH_FAIL:Invalid auth format");
        free(auth_msg);
        remove_client(my_index);
        pthread_exit(NULL);
    }

    char username[MAX_NAME_LEN];
    strncpy(username, auth_msg + 5, MAX_NAME_LEN-1);
    username[MAX_NAME_LEN-1] = '\0';
    free(auth_msg);

    if (strlen(username) == 0) {
        send_msg(sock, "AUTH_FAIL:Empty username");
        remove_client(my_index);
        pthread_exit(NULL);
    }
    if (username_exists(username)) {
        send_msg(sock, "AUTH_FAIL:Username already active");
        remove_client(my_index);
        pthread_exit(NULL);
    }

    // Accept authentication
    strncpy(c->username, username, MAX_NAME_LEN-1);
    c->authenticated = 1;
    send_msg(sock, "AUTH_OK:Welcome");

    printf("[SERVER] %s authenticated (slot %d)\n", c->username, my_index);
    broadcast_active_list();

    // Send question
    char qmsg[2048];
    snprintf(qmsg, sizeof(qmsg), "QUESTION:%s", QUESTION);
    send_msg(sock, qmsg);

    // Wait for answer or client disconnect
    char *ans = recv_msg(sock);
    if (!ans) {
        printf("[SERVER] %s disconnected before answering.\n", c->username);
        remove_client(my_index);
        pthread_exit(NULL);
    }

    if (strncmp(ans, "ANSWER:", 7) != 0) {
        send_msg(sock, "ERROR:Expected ANSWER:<text>");
        free(ans);
        remove_client(my_index);
        pthread_exit(NULL);
    }
    char *answer_text = ans + 7;
    printf("[SERVER] Received answer from %s : %s\n", c->username, answer_text);

    // Check correctness (case-insensitive trim)
    char answer_norm[32];
    strncpy(answer_norm, answer_text, sizeof(answer_norm)-1);
    answer_norm[sizeof(answer_norm)-1] = '\0';
    for (char *p = answer_norm; *p; ++p) if (*p >= 'a' && *p <= 'z') *p -= 32; // uppercase
    // trim whitespace
    char *start = answer_norm;
    while (*start == ' ' || *start == '\t' || *start == '\n' || *start == '\r') start++;
    char *end = start + strlen(start) - 1;
    while (end > start && (*end == ' ' || *end == '\t' || *end == '\n' || *end == '\r')) { *end = '\0'; end--; }

    if (strcmp(start, CORRECT_ANSWER) == 0) {
        send_msg(sock, "FEEDBACK:Correct!");
    } else {
        send_msg(sock, "FEEDBACK:Incorrect.");
    }

    // After single question session, end exam
    send_msg(sock, "END:Exam session ended. Thank you.");
    printf("[SERVER] Session ended for %s\n", c->username);

    free(ans);
    remove_client(my_index);
    pthread_exit(NULL);
}

volatile sig_atomic_t keep_running = 1;
void sigint_handler(int s) {
    keep_running = 0;
    printf("\n[SERVER] Shutting down...\n");
}

int main(int argc, char *argv[]) {
    if (argc < 2) { printf("Usage: %s <port>\n", argv[0]); return 1; }
    int port = atoi(argv[1]);

    signal(SIGINT, sigint_handler);

    int listen_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (listen_fd < 0) { perror("socket"); return 1; }

    int opt = 1;
    setsockopt(listen_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = INADDR_ANY;

    if (bind(listen_fd, (struct sockaddr*)&addr, sizeof(addr)) < 0) { perror("bind"); return 1; }
    if (listen(listen_fd, BACKLOG) < 0) { perror("listen"); return 1; }

    printf("[SERVER] Listening on port %d\n", port);

    while (keep_running) {
        struct sockaddr_in cliaddr;
        socklen_t len = sizeof(cliaddr);
        int conn = accept(listen_fd, (struct sockaddr*)&cliaddr, &len);
        if (conn < 0) {
            if (errno == EINTR) break;
            perror("accept");
            continue;
        }
        // create client structure
        client_t *c = malloc(sizeof(client_t));
        memset(c, 0, sizeof(client_t));
        c->sock = conn;
        c->authenticated = 0;

        pthread_t tid;
        if (pthread_create(&tid, NULL, client_thread, c) != 0) {
            perror("pthread_create");
            close(conn);
            free(c);
            continue;
        }
        pthread_detach(tid);
    }

    // cleanup
    close(listen_fd);
    pthread_mutex_lock(&clients_lock);
    for (int i=0;i<MAX_CLIENTS;i++) {
        if (clients[i]) {
            close(clients[i]->sock);
            free(clients[i]);
            clients[i] = NULL;
        }
    }
    pthread_mutex_unlock(&clients_lock);
    printf("[SERVER] Exit\n");
    return 0;
}

