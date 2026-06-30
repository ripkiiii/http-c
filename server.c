#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/wait.h>
#include <time.h>

#define PORT 8080
#define BUFFER_SIZE 4096

const char *content_type(const char *path) {
    const char *ext = strrchr(path, '.');
    if (!ext) return "text/plain";
    if (strcmp(ext, ".html") == 0) return "text/html";
    if (strcmp(ext, ".css") == 0)  return "text/css";
    if (strcmp(ext, ".js") == 0)   return "application/javascript";
    if (strcmp(ext, ".json") == 0) return "application/json";
    if (strcmp(ext, ".png") == 0)  return "image/png";
    if (strcmp(ext, ".jpg") == 0)  return "image/jpeg";
    return "text/plain";
}

int serve_file(int client_fd, const char *path) {
    char filepath[512];
    snprintf(filepath, sizeof(filepath), ".%s", path);

    FILE *f = fopen(filepath, "rb");
    if (!f) return 0;

    char header[256];
    int hlen = snprintf(header, sizeof(header),
        "HTTP/1.1 200 OK\r\nContent-Type: %s\r\n\r\n", content_type(path));
    write(client_fd, header, hlen);

    char filebuf[BUFFER_SIZE];
    int n;
    while ((n = fread(filebuf, 1, BUFFER_SIZE, f)) > 0)
        write(client_fd, filebuf, n);

    fclose(f);
    return 1;
}

void parse_query(char *query, char *key, char *value, size_t len) {
    char *eq = strchr(query, '=');
    if (!eq) return;
    *eq = '\0';
    strncpy(key, query, len);
    strncpy(value, eq + 1, len);
    *eq = '=';
}

void log_request(const char *method, const char *path, const char *query, const char *client_ip) {
    FILE *log = fopen("access.log", "a");
    if (!log) return;

    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    char timestamp[32];
    strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", t);

    fprintf(log, "[%s] %s \"%s %s\" query=\"%s\"\n", timestamp, client_ip, method, path, query);
    fclose(log);
}

int main() {
    int server_fd, client_fd;
    struct sockaddr_in addr;
    char buffer[BUFFER_SIZE];

    int port = PORT;
    char *env_port = getenv("PORT");
    if (env_port) port = atoi(env_port);

    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) { perror("socket"); return 1; }

    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(port);

    if (bind(server_fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("bind"); return 1;
    }

    if (listen(server_fd, 10) < 0) { perror("listen"); return 1; }

    printf("Server jalan di http://127.0.0.1:%d\n", port);
    printf("Ctrl+C untuk stop\n\n");

    while (1) {
        struct sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);

        client_fd = accept(server_fd, (struct sockaddr *)&client_addr, &client_len);
        if (client_fd < 0) { perror("accept"); continue; }

        char client_ip[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &client_addr.sin_addr, client_ip, sizeof(client_ip));

        pid_t pid = fork();
        if (pid == 0) {
            close(server_fd);
            int bytes = read(client_fd, buffer, BUFFER_SIZE - 1);
            if (bytes > 0) {
                buffer[bytes] = '\0';

            char method[16], full_path[256];
            char path[256], query[256] = "";
            char key[128] = "", value[128] = "";

            sscanf(buffer, "%s %s", method, full_path);

            char *q = strchr(full_path, '?');
            if (q) {
                *q = '\0';
                strncpy(query, q + 1, sizeof(query) - 1);
                strncpy(path, full_path, sizeof(path) - 1);
                *q = '?';
                parse_query(query, key, value, sizeof(key) - 1);
            } else {
                strncpy(path, full_path, sizeof(path) - 1);
            }

            char *newline = strchr(buffer, '\n');
            if (newline) *newline = '\0';
            printf("→ %s %s | query: \"%s\" | ip: %s\n", method, path, query, client_ip);
            log_request(method, path, query, client_ip);
            if (newline) *newline = '\n';

            if (strcmp(method, "GET") != 0) {
                write(client_fd, "HTTP/1.1 405 Method Not Allowed\r\n\r\n<h1>405</h1>", 48);
            } else if (strcmp(path, "/") == 0) {
                if (strlen(key) > 0) {
                    char resp[512];
                    int n = snprintf(resp, sizeof(resp),
                        "HTTP/1.1 200 OK\r\n\r\n<h1>Halo, %s!</h1>", value);
                    write(client_fd, resp, n);
                } else {
                    FILE *f = fopen("index.html", "r");
                    if (f) {
                        char filebuf[BUFFER_SIZE];
                        int n = fread(filebuf, 1, BUFFER_SIZE, f);
                        write(client_fd, "HTTP/1.1 200 OK\r\n\r\n", 19);
                        write(client_fd, filebuf, n);
                        fclose(f);
                    } else {
                        write(client_fd, "HTTP/1.1 500 Internal Server Error\r\n\r\n<h1>500</h1>", 50);
                    }
                }
            } else if (strcmp(path, "/about") == 0) {
                write(client_fd, "HTTP/1.1 200 OK\r\n\r\n<h1>About</h1>", 34);
            } else if (!serve_file(client_fd, path)) {
                write(client_fd, "HTTP/1.1 404 Not Found\r\n\r\n<h1>404</h1>", 38);
            }
        }
        close(client_fd);
        exit(0);
        }
        close(client_fd);
    }

    close(server_fd);
    return 0;
}
