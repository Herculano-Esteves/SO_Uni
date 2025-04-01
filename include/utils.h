#ifndef UTILS_H
#define UTILS_H

#define SERVER_FIFO_PATH "tmp/server_fifo"

#define CLIENT "tmp/client_fifo"

typedef struct {
    char command[3];
    char message[518]; // 512 bytes plus spaces and end of string
    int pid;
} Mensage;


int createFifo(const char *path);

int openFifo(const char *path, const int mode);

#endif  // UTILS_H
