#ifndef UTILS_H
#define UTILS_H

#include <glib.h>

#define SERVER_FIFO_PATH "tmp/server_fifo"

#define CLIENT "tmp/client_fifo"

typedef enum {
    STATE_NONE,
    STATE_CLOSE,
    STATE_EMPTY_PROCESS,
    STATE_MORE,
    STATE_LAST
} TaskState;

typedef struct {
    char command[3];
    char title[200];
    char authors[200];
    char year[4];
    char path[64];
    int pid;
    TaskState state;
} Message;


int createFifo(const char *path);

int openFifo(const char *path, const int mode);

GArray* createQuery();

void addToQuery(GArray *query, Message input);

int removeFromQuery(GArray *query, int pid);

void clearQuery(GArray *query);

Message getFirstQuery(GArray *query);

Message doQuery(Message msg);

#endif  // UTILS_H
