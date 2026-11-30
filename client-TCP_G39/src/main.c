/*
 * main.c
 *
 * Client TCP per la prima esercitazione di Reti di Calcolatori.
 *
 * Legge da stdin l'indirizzo e la porta del server, stampa il saluto e
 * invia richieste "n1 n2 n3" finché il server risponde QUIT.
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
#include <netdb.h>
#include <netinet/in.h>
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

static int read_line(const char *prompt, char *buffer, size_t size)
{
    printf("%s", prompt);
    fflush(stdout);

    if (fgets(buffer, (int)size, stdin) == NULL) {
        return -1;
    }
    buffer[strcspn(buffer, "\r\n")] = '\0';
    return 0;
}

/*
 * Reads three integers from stdin. Spaces and newlines are both accepted as
 * separators, so the numbers can be entered on one line or on separate lines.
 * Returns 0 on success, 1 on invalid input, and -1 on EOF.
 */
static int read_request(int *n1, int *n2, int *n3)
{
    int ch;

    if (scanf("%d %d %d", n1, n2, n3) == 3) {
        while ((ch = getchar()) != '\n' && ch != EOF) {
        }
        return 0;
    }

    while ((ch = getchar()) != '\n' && ch != EOF) {
    }
    return ch == EOF ? -1 : 1;
}

int main(void)
{
    int exit_code = EXIT_FAILURE;
    socket_t socket_fd = INVALID_FD;
    struct addrinfo *addresses = NULL;

#if defined(_WIN32)
    WSADATA wsa_data;
    if (WSAStartup(MAKEWORD(2, 2), &wsa_data) != 0) {
        fprintf(stderr, "Errore in WSAStartup\n");
        return EXIT_FAILURE;
    }
#endif

    char host[256];
    char port_text[16];

    if (read_line("IP del server: ", host, sizeof(host)) != 0 ||
        read_line("Porta del server: ", port_text, sizeof(port_text)) != 0) {
        fprintf(stderr, "Input non disponibile\n");
        goto cleanup;
    }

    int port;
    if (parse_port(port_text, &port) != 0) {
        fprintf(stderr, "Porta non valida: %s\n", port_text);
        goto cleanup;
    }
    snprintf(port_text, sizeof(port_text), "%d", port);

    struct addrinfo hints;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;

    int gai_result = getaddrinfo(host, port_text, &hints, &addresses);
    if (gai_result != 0) {
        fprintf(stderr, "Indirizzo non valido: %s\n", gai_strerror(gai_result));
        goto cleanup;
    }

    socket_fd = socket(addresses->ai_family, addresses->ai_socktype,
                       addresses->ai_protocol);
    if (socket_fd == INVALID_FD) {
        print_last_error("socket");
        goto cleanup;
    }

    if (connect(socket_fd, addresses->ai_addr, (int)addresses->ai_addrlen) < 0) {
        print_last_error("connect");
        goto cleanup;
    }

    struct sockaddr_in peer_addr;
    socklen_type peer_len = sizeof(peer_addr);
    char peer_ip[INET_ADDRSTRLEN];

    if (getpeername(socket_fd, (struct sockaddr *)&peer_addr, &peer_len) == 0 &&
        inet_ntop(AF_INET, &peer_addr.sin_addr, peer_ip, sizeof(peer_ip)) != NULL) {
        /* La traccia chiede al client di stampare l'indirizzo del peer con questa dicitura. */
        printf("connesso con il client il cui nome IP: %s\n", peer_ip);
    }

    char line[MAX_LINE];

    if (recv_line(socket_fd, line, sizeof(line)) <= 0) {
        fprintf(stderr, "Il server non ha inviato il saluto\n");
        goto cleanup;
    }
    printf("%s\n", line);

    for (;;) {
        int n1, n2, n3;
        int request_status;

        printf("Inserisci n1 n2 n3: ");
        fflush(stdout);

        request_status = read_request(&n1, &n2, &n3);
        if (request_status < 0) {
            break;
        }
        if (request_status > 0) {
            fprintf(stderr, "Input non valido: inserisci tre interi\n");
            continue;
        }

        char request[MAX_LINE];
        snprintf(request, sizeof(request), "%d %d %d\n", n1, n2, n3);

        if (send_all(socket_fd, request, strlen(request)) < 0) {
            print_last_error("send");
            break;
        }

        if (recv_line(socket_fd, line, sizeof(line)) <= 0) {
            fprintf(stderr, "Connessione chiusa dal server\n");
            break;
        }
        printf("%s\n", line);

        if (strcmp(line, QUIT_MESSAGE) == 0) {
            exit_code = EXIT_SUCCESS;
            break;
        }
    }

cleanup:
    if (socket_fd != INVALID_FD) {
        closesocket(socket_fd);
    }
    if (addresses != NULL) {
        freeaddrinfo(addresses);
    }
    close_winsock();
    return exit_code;
}
