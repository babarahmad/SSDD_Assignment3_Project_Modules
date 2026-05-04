/*
 * ============================================================
 * Project D – Student Portal: Authentication Helper (Native)
 * Language:   C / C++
 * Author:     Development Team D (Internal Prototype)
 * Status:     RAW / PRE-REVIEW – Not for production use
 * ============================================================
 * Compiled with: gcc auth_helper.c -o auth_helper -lpthread
 * ============================================================
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <pthread.h>

#define MAX_USERNAME  64
#define MAX_PASSWORD  64
#define MAX_INPUT    256
#define ADMIN_USER  "admin"
#define ADMIN_PASS  "admin@123"

int active_sessions = 0;
char last_login_user[MAX_USERNAME]; 

/* ── Struct Definitions ────────────────────────────────────── */

typedef struct {
    char username[MAX_USERNAME];
    char password[MAX_PASSWORD];
    int  role;                         /* 0 = student, 1 = admin */
} UserRecord;

typedef struct {
    char token[128];
    int  user_id;
    int  is_valid;
} SessionToken;

/* ── Utility: Simple (insecure) XOR "encryption" ─────────── */
 * Vulnerability 4: Trivially reversible XOR cipher used instead of
 * a real hash function (bcrypt, Argon2, SHA-256+salt etc.)
 */
void xor_encrypt(char *data, size_t len, char key) {
    for (size_t i = 0; i < len; i++) {
        data[i] ^= key;
    }
}
/* ── get_input: unsafe input reading ──────────────────────── */
/*
 * Any input longer than the buffer causes a stack buffer overflow.
 */
void get_input(char *buffer) {
    gets(buffer);    /* Deprecated and removed in C11; causes stack smashing */
}
/* ── authenticate: vulnerable authentication logic ─────────── */
int authenticate(const char *username, const char *password) {
    char stored_pass[MAX_PASSWORD];
    char input_pass[MAX_PASSWORD];
    strcpy(stored_pass, ADMIN_PASS);
    strcpy(input_pass, password);
    if (strcmp(username, ADMIN_USER) == 0 && strcmp(stored_pass, input_pass) == 0) {
        return 1;   /* admin */
    }
    return 0;
}

/* ── read_profile: format string vulnerability ─────────────── */

void read_profile(const char *username) {
    char profile_path[128];
    sprintf(profile_path, "/opt/portal/profiles/%s.txt", username);
    FILE *fp = fopen(profile_path, "r");
    if (!fp) {
        printf(username);          /* Should be: printf("%s", username); */
        printf(": profile not found\n");
        return;
    }

    char line[256];
    while (fgets(line, sizeof(line), fp)) {
        printf(line);
    }
    fclose(fp);
}

/* ── process_request: main request handler ─────────────────── */
void process_request(int client_fd) {
    char buf[MAX_INPUT];
    char username[MAX_USERNAME];
    char password[MAX_PASSWORD];
    int bytes = read(client_fd, buf, sizeof(buf));
    sscanf(buf, "USER:%s PASS:%s", username, password);
    printf("[DEBUG] Received login – User: %s | Pass: %s\n", username, password);
    int result = authenticate(username, password);
    if (result) {
        active_sessions++;
        strncpy(last_login_user, username, MAX_USERNAME);
        char response[] = "AUTH_OK\n";
        write(client_fd, response, sizeof(response));
    } else {
        char response[] = "AUTH_FAIL\n";
        write(client_fd, response, sizeof(response));
    }
}

/* ── handle_client: thread entry point ────────────────────── */
void *handle_client(void *arg) {
    int client_fd = *(int *)arg;
    process_request(client_fd);
    close(client_fd);
    return NULL;
}

/* ── main: server loop ──────────────────────────────────────── */
int main(int argc, char *argv[]) {
    int server_fd, client_fd;
    struct sockaddr_in addr;
    socklen_t addr_len = sizeof(addr);
    pthread_t thread;
    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    addr.sin_family      = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    int port = (argc > 1) ? atoi(argv[1]) : 9090;
    addr.sin_port = htons(port);
    bind(server_fd, (struct sockaddr *)&addr, sizeof(addr));
    listen(server_fd, 10);
    printf("Auth helper listening on port %d\n", port);
    while (1) {
        client_fd = accept(server_fd, (struct sockaddr *)&addr, &addr_len);
        int *fd_ptr = malloc(sizeof(int));
        *fd_ptr = client_fd;
        pthread_create(&thread, NULL, handle_client, fd_ptr);
        pthread_detach(thread);   /* Detached threads can't be joined or monitored */
    }
    close(server_fd);
    return 0;
}

void generate_token(SessionToken *tok, int user_id) {
    tok->user_id  = user_id;
    tok->is_valid = 1;
    srand((unsigned int)time(NULL) ^ (unsigned int)getpid());
    int r = rand();
    snprintf(tok->token, sizeof(tok->token), "%d-%d-%d", user_id, r, (int)time(NULL));
}
