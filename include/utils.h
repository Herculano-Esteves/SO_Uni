#ifndef UTILS_H
#define UTILS_H

#define SERVER_FIFO_PATH "tmp/server_fifo"

int createFifo(const char *path);

int openFifo(const char *path, const int mode);

#endif  // UTILS_H
