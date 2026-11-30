/*
 * main.c
 *
 * Server TCP per la prima esercitazione di Reti di Calcolatori.
 *
 * Accetta un client alla volta, invia il saluto e risponde a ogni
 * richiesta "n1 n2 n3" con n1 + n2 - n3. Un risultato di 100 chiude
 * la sessione con QUIT; il server attende poi il client successivo.
 */

#if !defined(_WIN32)
#define _POSIX_C_SOURCE 200809L
#endif

#if defined(_WIN32)
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <signal.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
#define closesocket close
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "protocol.h"

#if defined(_WIN32)
typedef SOCKET socket_t;
typedef int socklen_type;
typedef int io_result;
#define INVALID_FD INVALID_SOCKET
#else
typedef int socket_t;
typedef socklen_t socklen_type;
typedef ssize_t io_result;
#define INVALID_FD (-1)
#endif

static void close_winsock(void)
{
#if defined(_WIN32)
    WSACleanup();
#endif
}

static void print_last_error(const char *what)
{
#if defined(_WIN32)
    fprintf(stderr, "%s: errore Winsock %d\n", what, WSAGetLastError());
#else
    perror(what);
#endif
}

static int send_all(socket_t socket_fd, const char *data, size_t length)
{
    size_t sent = 0;

    while (sent < length) {
        io_result written = send(socket_fd, data + sent, (int)(length - sent), 0);

        if (written < 0) {
#if defined(_WIN32)
            if (WSAGetLastError() == WSAEINTR) {
                continue;
            }
#else
            if (errno == EINTR) {
                continue;
            }
#endif
            return -1;
        }
        if (written == 0) {
            return -1;
        }
        sent += (size_t)written;
    }
    return 0;
}

/*
 * Legge una riga terminata da newline. Rimuove '\r' e '\n' finali.
 * Restituisce la lunghezza della riga, oppure -1 in caso di errore
 * del socket o di EOF.
 */
static int recv_line(socket_t socket_fd, char *line, size_t size)
{
    size_t used = 0;

    while (used + 1 < size) {
        char ch;
        io_result received = recv(socket_fd, &ch, 1, 0);

        if (received == 0) {
            break;
        }
        if (received < 0) {
#if defined(_WIN32)
            if (WSAGetLastError() == WSAEINTR) {
                continue;
            }
#else
            if (errno == EINTR) {
                continue;
            }
#endif
            return -1;
        }
        if (ch == '\n') {
            break;
        }
        if (ch != '\r') {
            line[used++] = ch;
        }
    }
    line[used] = '\0';
    return (int)used;
}

static int parse_port(const char *text, int *port)
{
    char *end = NULL;
    long value = strtol(text, &end, 10);

    if (text[0] == '\0' || *end != '\0' || value < 1 || value > 65535) {
        return -1;
    }
    *port = (int)value;
    return 0;
}

int main(int argc, char *argv[])
{
    int port = SERVER_PORT;
    socket_t listen_fd = INVALID_FD;

    setvbuf(stdout, NULL, _IONBF, 0);

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-p") == 0 && i + 1 < argc) {
            if (parse_port(argv[++i], &port) != 0) {
                fprintf(stderr, "Porta non valida: %s\n", argv[i]);
                return EXIT_FAILURE;
            }
        } else {
            fprintf(stderr, "Uso: %s [-p porta]\n", argv[0]);
            return EXIT_FAILURE;
        }
    }

#if defined(_WIN32)
    WSADATA wsa_data;
    if (WSAStartup(MAKEWORD(2, 2), &wsa_data) != 0) {
        fprintf(stderr, "Errore in WSAStartup\n");
        return EXIT_FAILURE;
    }
#else
    signal(SIGPIPE, SIG_IGN);
#endif

    listen_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (listen_fd == INVALID_FD) {
        print_last_error("socket");
        goto cleanup;
    }

    int reuse = 1;
    if (setsockopt(listen_fd, SOL_SOCKET, SO_REUSEADDR,
                   (const char *)&reuse, sizeof(reuse)) < 0) {
        print_last_error("setsockopt");
        goto cleanup;
    }

    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    server_addr.sin_port = htons((unsigned short)port);

    if (bind(listen_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        print_last_error("bind");
        goto cleanup;
    }
    if (listen(listen_fd, QUEUE_SIZE) < 0) {
        print_last_error("listen");
        goto cleanup;
    }

    printf("Server in ascolto sulla porta %d\n", port);

    for (;;) {
        struct sockaddr_in client_addr;
        socklen_type client_len = sizeof(client_addr);
        socket_t client_fd = accept(listen_fd, (struct sockaddr *)&client_addr,
                                    &client_len);

        if (client_fd == INVALID_FD) {
#if defined(_WIN32)
            if (WSAGetLastError() == WSAEINTR) {
                continue;
            }
#else
            if (errno == EINTR) {
                continue;
            }
#endif
            print_last_error("accept");
            goto cleanup;
        }

        char client_ip[INET_ADDRSTRLEN];
        if (inet_ntop(AF_INET, &client_addr.sin_addr, client_ip,
                      sizeof(client_ip)) == NULL) {
            client_ip[0] = '?';
            client_ip[1] = '\0';
        }
        printf("connesso con il client il cui nome IP: %s\n", client_ip);

        if (send_all(client_fd, GREETING "\n", sizeof(GREETING "\n") - 1) < 0) {
            closesocket(client_fd);
            continue;
        }

        for (;;) {
            char line[MAX_LINE];

            if (recv_line(client_fd, line, sizeof(line)) <= 0) {
                break;
            }

            int n1, n2, n3;
            if (sscanf(line, "%d %d %d", &n1, &n2, &n3) != 3) {
                break;
            }

            long long result = (long long)n1 + (long long)n2 - (long long)n3;
            printf("la somma di %d+%d-%d=%lld\n", n1, n2, n3, result);

            char reply[MAX_LINE];
            if (result == QUIT_RESULT) {
                snprintf(reply, sizeof(reply), "%s\n", QUIT_MESSAGE);
            } else {
                snprintf(reply, sizeof(reply), "%lld\n", result);
            }

            if (send_all(client_fd, reply, strlen(reply)) < 0) {
                break;
            }
            if (result == QUIT_RESULT) {
                break;
            }
        }

        closesocket(client_fd);
    }

cleanup:
    if (listen_fd != INVALID_FD) {
        closesocket(listen_fd);
    }
    close_winsock();
    return EXIT_FAILURE;
}
