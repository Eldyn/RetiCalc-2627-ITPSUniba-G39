# Consegna TCP — Gruppo G39

- Protocollo: **TCP**
- Sistema operativo: **Fedora Linux 44 (Sway)**

## Progetti

| Cartella | Ruolo |
|---|---|
| `client-TCP_G39/` | client Eclipse CDT |
| `serverTCP_G39/` | server Eclipse CDT |

Il client legge da tastiera l'IP e la porta del server, poi invia terne
`n1 n2 n3`. Il server risponde con `n1 + n2 - n3`; quando il risultato è 100
invia `QUIT` e chiude la sessione.

## Compilazione

Aprire i due progetti in Eclipse CDT e selezionare la configurazione
`Debug-Linux`, `Debug-macOS` o `Debug-Windows`.

Da terminale, su Linux e macOS:

```sh
gcc -std=c11 -Wall -Wextra -pedantic -o server serverTCP_G39/src/main.c
gcc -std=c11 -Wall -Wextra -pedantic -o client client-TCP_G39/src/main.c
```

Su Windows con MinGW, `-lws2_32` va dopo il file sorgente:

```sh
gcc -std=c11 -Wall -Wextra -pedantic -o server serverTCP_G39/src/main.c -lws2_32
gcc -std=c11 -Wall -Wextra -pedantic -o client client-TCP_G39/src/main.c -lws2_32
```

Il linker considera una libreria solo per i simboli già incontrati, quindi
metterla prima del sorgente non basta.

## Esecuzione

```sh
./server -p 56700
./client
```

Il client chiede IP e porta. Con il server sulla stessa macchina:
`127.0.0.1` e `56700`. Il server resta in ascolto dopo ogni sessione.
