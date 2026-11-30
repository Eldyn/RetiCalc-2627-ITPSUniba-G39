/*
 * protocol.h
 *
 * Protocollo applicativo condiviso da client e server.
 * I messaggi sono righe di testo terminate da newline su un flusso TCP.
 */

#ifndef PROTOCOL_H_
#define PROTOCOL_H_

#define SERVER_PORT 56700
#define QUEUE_SIZE 5

#define GREETING "connessione avvenuta"
#define QUIT_MESSAGE "QUIT"
#define QUIT_RESULT 100

#define MAX_LINE 64

#endif /* PROTOCOL_H_ */
