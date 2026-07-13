#ifdef _WIN32
#define _CRT_SECURE_NO_WARNINGS
#include <winsock2.h>
#include <ws2tcpip.h>
#include <direct.h>
#pragma comment(lib, "ws2_32.lib")
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define SIZE 9
#define PORT 8000
#define BUFFER_SIZE 16384
#define SAVE_FILE "sudoku_save.json"
#define FRONTEND_DIR "."

static const int DIFF_REMOVE[4] = {0, 30, 45, 55};

int is_safe(int grid[SIZE][SIZE], int row, int col, int num) {
    for (int x = 0; x < SIZE; x++) {
        if (grid[row][x] == num && x != col) return 0;
        if (grid[x][col] == num && x != row) return 0;
    }
    int start_row = row - row % 3;
    int start_col = col - col % 3;
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            int rr = start_row + i;
            int cc = start_col + j;
            if (grid[rr][cc] == num && (rr != row || cc != col)) return 0;
        }
    }
    return 1;
}

int solve_sudoku(int grid[SIZE][SIZE]) {
    int row = -1, col = -1;
    int empty_found = 0;
    for (int i = 0; i < SIZE && !empty_found; i++) {
        for (int j = 0; j < SIZE; j++) {
            if (grid[i][j] == 0) {
                row = i;
                col = j;
                empty_found = 1;
                break;
            }
        }
    }
    if (!empty_found) return 1;
    for (int num = 1; num <= SIZE; num++) {
        if (is_safe(grid, row, col, num)) {
            grid[row][col] = num;
            if (solve_sudoku(grid)) return 1;
            grid[row][col] = 0;
        }
    }
    return 0;
}

void empty_grid(int grid[SIZE][SIZE]) {
    for (int i = 0; i < SIZE; i++) {
        for (int j = 0; j < SIZE; j++) {
            grid[i][j] = 0;
        }
    }
}

int generate_puzzle(int difficulty, int play_grid[SIZE][SIZE], int solution_grid[SIZE][SIZE], int initial_grid[SIZE][SIZE]) {
    empty_grid(solution_grid);
    empty_grid(play_grid);
    empty_grid(initial_grid);

    for (int block = 0; block < SIZE; block += 3) {
        for (int r = 0; r < 3; r++) {
            for (int c = 0; c < 3; c++) {
                int attempts = 0;
                while (1) {
                    int num = (rand() % 9) + 1;
                    if (is_safe(solution_grid, block + r, block + c, num)) {
                        solution_grid[block + r][block + c] = num;
                        break;
                    }
                    attempts++;
                    if (attempts > 200) {
                        return 0;
                    }
                }
            }
        }
    }

    if (!solve_sudoku(solution_grid)) {
        return 0;
    }

    for (int i = 0; i < SIZE; i++) {
        for (int j = 0; j < SIZE; j++) {
            play_grid[i][j] = solution_grid[i][j];
        }
    }

    int cells_to_remove = DIFF_REMOVE[difficulty >= 1 && difficulty <= 3 ? difficulty : 1];
    while (cells_to_remove > 0) {
        int r = rand() % SIZE;
        int c = rand() % SIZE;
        if (play_grid[r][c] != 0) {
            play_grid[r][c] = 0;
            cells_to_remove--;
        }
    }

    for (int i = 0; i < SIZE; i++) {
        for (int j = 0; j < SIZE; j++) {
            initial_grid[i][j] = (play_grid[i][j] != 0) ? 1 : 0;
        }
    }
    return 1;
}

void send_response(int client, const char *status, const char *content_type, const char *body) {
    char header[1024];
    int body_len = (int)strlen(body);
    int header_len = snprintf(header, sizeof(header),
        "HTTP/1.1 %s\r\n"
        "Content-Type: %s\r\n"
        "Content-Length: %d\r\n"
        "Connection: close\r\n"
        "\r\n",
        status, content_type, body_len);
    send(client, header, header_len, 0);
    send(client, body, body_len, 0);
}

char *read_file(const char *path, int *out_size) {
    FILE *file = fopen(path, "rb");
    if (!file) return NULL;
    fseek(file, 0, SEEK_END);
    long len = ftell(file);
    rewind(file);
    char *buffer = malloc(len + 1);
    if (!buffer) { fclose(file); return NULL; }
    if (fread(buffer, 1, len, file) != (size_t)len) {
        free(buffer);
        fclose(file);
        return NULL;
    }
    buffer[len] = '\0';
    fclose(file);
    if (out_size) *out_size = (int)len;
    return buffer;
}

int parse_content_length(const char *headers) {
    const char *ptr = strstr(headers, "Content-Length:");
    if (!ptr) return 0;
    ptr += strlen("Content-Length:");
    while (*ptr == ' ' || *ptr == '\t') ptr++;
    return atoi(ptr);
}

void parse_query_int(const char *query, const char *key, int *out) {
    const char *pos = strstr(query, key);
    if (!pos) return;
    pos += strlen(key);
    if (*pos != '=') return;
    pos++;
    *out = atoi(pos);
}

void handle_client(int client) {
    char buffer[BUFFER_SIZE];
    int received = recv(client, buffer, sizeof(buffer) - 1, 0);
    if (received <= 0) return;
    buffer[received] = '\0';

    char method[16], path[256], protocol[16];
    if (sscanf(buffer, "%15s %255s %15s", method, path, protocol) != 3) {
        send_response(client, "400 Bad Request", "text/plain", "Bad request");
        return;
    }

    const char *headers_end = strstr(buffer, "\r\n\r\n");
    int content_length = 0;
    char *body = NULL;
    if (headers_end) {
        content_length = parse_content_length(buffer);
        body = (char *)(headers_end + 4);
        int body_bytes = received - (int)(body - buffer);
        while (body_bytes < content_length) {
            int chunk = recv(client, buffer + received, sizeof(buffer) - received - 1, 0);
            if (chunk <= 0) break;
            received += chunk;
            body_bytes += chunk;
            buffer[received] = '\0';
            body = (char *)(headers_end + 4);
        }
    }

    if (strcmp(method, "GET") == 0) {
        if (strcmp(path, "/") == 0 || strcmp(path, "/index.html") == 0) {
            char file_path[512];
            snprintf(file_path, sizeof(file_path), "%s/index.html", FRONTEND_DIR);
            int file_size;
            char *content = read_file(file_path, &file_size);
            if (!content) {
                send_response(client, "404 Not Found", "text/plain", "File not found");
                return;
            }
            send_response(client, "200 OK", "text/html; charset=utf-8", content);
            free(content);
            return;
        }
        if (strncmp(path, "/api/new", 8) == 0) {
            int difficulty = 1;
            const char *query = strchr(path, '?');
            if (query) {
                parse_query_int(query + 1, "difficulty", &difficulty);
            }
            if (difficulty < 1 || difficulty > 3) difficulty = 1;
            int play_grid[SIZE][SIZE];
            int solution_grid[SIZE][SIZE];
            int initial_grid[SIZE][SIZE];
            if (!generate_puzzle(difficulty, play_grid, solution_grid, initial_grid)) {
                send_response(client, "500 Internal Server Error", "application/json", "{\"error\":\"Generation failed\"}");
                return;
            }
            char body_json[32768];
            int pos = snprintf(body_json, sizeof(body_json), "{\"playGrid\":[");
            for (int i = 0; i < SIZE; i++) {
                pos += snprintf(body_json + pos, sizeof(body_json) - pos, "[");
                for (int j = 0; j < SIZE; j++) {
                    pos += snprintf(body_json + pos, sizeof(body_json) - pos, "%d%s", play_grid[i][j], j < SIZE-1 ? "," : "");
                }
                pos += snprintf(body_json + pos, sizeof(body_json) - pos, "]%s", i < SIZE-1 ? "," : "");
            }
            pos += snprintf(body_json + pos, sizeof(body_json) - pos, "],\"solutionGrid\":[");
            for (int i = 0; i < SIZE; i++) {
                pos += snprintf(body_json + pos, sizeof(body_json) - pos, "[");
                for (int j = 0; j < SIZE; j++) {
                    pos += snprintf(body_json + pos, sizeof(body_json) - pos, "%d%s", solution_grid[i][j], j < SIZE-1 ? "," : "");
                }
                pos += snprintf(body_json + pos, sizeof(body_json) - pos, "]%s", i < SIZE-1 ? "," : "");
            }
            pos += snprintf(body_json + pos, sizeof(body_json) - pos, "],\"initialGrid\":[");
            for (int i = 0; i < SIZE; i++) {
                pos += snprintf(body_json + pos, sizeof(body_json) - pos, "[");
                for (int j = 0; j < SIZE; j++) {
                    pos += snprintf(body_json + pos, sizeof(body_json) - pos, "%d%s", initial_grid[i][j], j < SIZE-1 ? "," : "");
                }
                pos += snprintf(body_json + pos, sizeof(body_json) - pos, "]%s", i < SIZE-1 ? "," : "");
            }
            pos += snprintf(body_json + pos, sizeof(body_json) - pos,
                "],\"score\":1000,\"difficulty\":%d}", difficulty);
            send_response(client, "200 OK", "application/json; charset=utf-8", body_json);
            return;
        }
        if (strcmp(path, "/api/load") == 0) {
            int file_size;
            char *content = read_file(SAVE_FILE, &file_size);
            if (!content) {
                send_response(client, "404 Not Found", "application/json", "{\"error\":\"No saved game available\"}");
                return;
            }
            send_response(client, "200 OK", "application/json; charset=utf-8", content);
            free(content);
            return;
        }
        send_response(client, "404 Not Found", "text/plain", "Not found");
        return;
    }

    if (strcmp(method, "POST") == 0) {
        if (strcmp(path, "/api/save") == 0) {
            if (!body || content_length == 0) {
                send_response(client, "400 Bad Request", "application/json", "{\"error\":\"Missing body\"}");
                return;
            }
            FILE *file = fopen(SAVE_FILE, "wb");
            if (!file) {
                send_response(client, "500 Internal Server Error", "application/json", "{\"error\":\"Cannot write save file\"}");
                return;
            }
            fwrite(body, 1, content_length, file);
            fclose(file);
            send_response(client, "200 OK", "application/json; charset=utf-8", "{\"status\":\"saved\"}");
            return;
        }
        send_response(client, "404 Not Found", "text/plain", "Not found");
        return;
    }

    send_response(client, "405 Method Not Allowed", "text/plain", "Method not allowed");
}

int main(void) {
#ifdef _WIN32
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        fprintf(stderr, "WSAStartup failed\n");
        return 1;
    }
#endif

    srand((unsigned int)time(NULL));

    int server_socket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (server_socket < 0) {
        fprintf(stderr, "Could not create socket\n");
        return 1;
    }

    int opt = 1;
    setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR, (const char *)&opt, sizeof(opt));

    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);

    if (bind(server_socket, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        fprintf(stderr, "Failed to bind socket to port %d\n", PORT);
#ifdef _WIN32
        closesocket(server_socket);
        WSACleanup();
#else
        close(server_socket);
#endif
        return 1;
    }

    if (listen(server_socket, 10) < 0) {
        fprintf(stderr, "Listen failed\n");
#ifdef _WIN32
        closesocket(server_socket);
        WSACleanup();
#else
        close(server_socket);
#endif
        return 1;
    }

    printf("Serving Sudoku on http://localhost:%d/\n", PORT);

    while (1) {
        struct sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);
        int client = accept(server_socket, (struct sockaddr *)&client_addr, &client_len);
        if (client < 0) continue;
        handle_client(client);
#ifdef _WIN32
        closesocket(client);
#else
        close(client);
#endif
    }

#ifdef _WIN32
    closesocket(server_socket);
    WSACleanup();
#else
    close(server_socket);
#endif
    return 0;
}
