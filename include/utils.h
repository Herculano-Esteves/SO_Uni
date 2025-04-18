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
    char title[201]; // will be used as input but also the line of output
    char authors[201];
    char year[5];
    char path[65];
    int pid;
    TaskState state;
} Message;

typedef struct {
    int key;
    int metrict;
} CachePriority;


int createFifo(const char *path);

int openFifo(const char *path, const int mode);

Message initMessage();

GArray* createQuery();

void addToQuery(GArray *query, Message input);

int removeFromQuery(GArray *query, int pid);

void clearQuery(GArray *query);

Message getFirstQuery(GArray *query);

Message doQuery(Message msg);

int count_lines_with_word_exec(const char *word, const char *filename);

#endif  // UTILS_H
