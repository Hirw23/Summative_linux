// exam_client.c
// Compile: gcc -o exam_client exam_client.c
// Run: ./exam_client 127.0.0.1 5555
//
// Usage:
// - Prompts for username
// - Sends AUTH:<username>
// - Waits for server messages (QUESTION, FEEDBACK, ACTIVE, END)
// - Sends ANSWER:<choice>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <stdint.h>
#include <pthread.h>

#define BUF_MAX 4096
#define USE_XOR_OBFUSCATION 0
const char *XOR_KEY = "myexamkey";

void obfuscate(char *buf, size_t len) {
#if USE_XOR_OBFUSCATION
    size_t keylen = strlen(XOR_KEY);
    for (size_t i = 0; i < len; ++i) buf[i] ^= XOR_KEY[i % keylen];
#endif
}

int send_msg(int sock, const char *msg) {
    uint32_t len = (uint32_t)strlen(msg);
    uint32_t netlen = htonl(len);
    char *payload = malloc(len+1);
    if (!payload) return -1;
    memcpy(payload, msg, len+1);
    obfuscate(payload, len);
    if (write(sock, &netlen, sizeof(netlen)) != sizeof(netlen)) { free(payload); return -1; }
    ssize_t sent = 0;
    while (sent < (ssize_t)len) {
        ssize_t n = write(sock, payload + sent, len - sent);
        if (n <= 0) { free(payload); return -1; }
        sent += n;
    }
    free(payload);
    return 0;
}

char *recv_msg(int sock) {
    uint32_t netlen;
    ssize_t r = read(sock, &netlen, sizeof(netlen));
    if (r == 0) return NULL;
    if (r < 0) return NULL;
    if (r != sizeof(netlen)) {
        ssize_t need = sizeof(netlen) - r;
        char *p = (char*)&netlen + r;
        while (need > 0) {
            ssize_t rr = read(sock, p, need);
            if (rr <= 0) return NULL;
            need -= rr; p += rr;
        }
    }
    uint32_t len = ntohl(netlen);
    if (len > BUF_MAX) return NULL;
    char *buf = malloc(len+1);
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

int main(int argc, char *argv[]) {
    if (argc < 3) { printf("Usage: %s <server_ip> <port>\n", argv[0]); return 1; }
    char *server_ip = argv[1];
    int port = atoi(argv[2]);

    int sock = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in serv;
    serv.sin_family = AF_INET;
    serv.sin_port = htons(port);
    inet_pton(AF_INET, server_ip, &serv.sin_addr);

    if (connect(sock, (struct sockaddr*)&serv, sizeof(serv)) < 0) {
        perror("connect");
        return 1;
    }

    char username[64];
    printf("Enter username (student ID): ");
    if (!fgets(username, sizeof(username), stdin)) return 1;
    // strip newline
    char *nl = strchr(username, '\n');
    if (nl) *nl = '\0';
    if (strlen(username) == 0) { printf("Username cannot be empty\n"); close(sock); return 1; }

    // Send AUTH
    char authmsg[128];
    snprintf(authmsg, sizeof(authmsg), "AUTH:%s", username);
    if (send_msg(sock, authmsg) != 0) { printf("Failed to send auth\n"); close(sock); return 1; }

    // Expect AUTH_OK or AUTH_FAIL
    char *resp = recv_msg(sock);
    if (!resp) { printf("Disconnected\n"); close(sock); return 1; }

    if (strncmp(resp, "AUTH_OK", 7) == 0) {
        printf("[CLIENT] Authenticated successfully.\n");
    } else if (strncmp(resp, "AUTH_FAIL:", 10) == 0) {
        printf("[CLIENT] Authentication failed: %s\n", resp + 10);
        free(resp);
        close(sock);
        return 1;
    } else {
        printf("[CLIENT] Unexpected response: %s\n", resp);
        free(resp); close(sock); return 1;
    }
    free(resp);

    // Now main loop: wait for QUESTION, ACTIVE, FEEDBACK, END messages
    while (1) {
        char *msg = recv_msg(sock);
        if (!msg) { printf("[CLIENT] Server disconnected.\n"); break; }

        if (strncmp(msg, "QUESTION:", 9) == 0) {
            printf("\n=== Exam Question ===\n%s\n", msg+9);
            // Prompt for answer and send
            char answer[128];
            printf("Your answer (e.g., A/B/C): ");
            if (!fgets(answer, sizeof(answer), stdin)) { free(msg); break; }
            char *pnl = strchr(answer, '\n'); if (pnl) *pnl = '\0';
            char ansmsg[256];
            snprintf(ansmsg, sizeof(ansmsg), "ANSWER:%s", answer);
            send_msg(sock, ansmsg);
        } else if (strncmp(msg, "FEEDBACK:", 9) == 0) {
            printf("[SERVER FEEDBACK] %s\n", msg+9);
        } else if (strncmp(msg, "ACTIVE:", 7) == 0) {
            printf("[ACTIVE USERS] %s\n", msg+7);
        } else if (strncmp(msg, "END:", 4) == 0) {
            printf("%s %s\n", msg+4, username);
            free(msg);
            break;
        } else if (strncmp(msg, "ERROR:", 6) == 0) {
            printf("[ERROR from server] %s\n", msg+6);
        } else {
            printf("[UNKNOWN MESSAGE] %s\n", msg);
        }
        free(msg);
    }

    close(sock);
    return 0;
}

