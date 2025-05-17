#ifndef UTILS_H
#define UTILS_H

#include <glib.h>

#define SERVER_FIFO_PATH "tmp/server_fifo"

#define CLIENT "tmp/client_fifo"

typedef enum {
  STATE_NONE,
  STATE_CLOSE,
  STATE_EMPTY_PROCESS,
  STATE_EMPTY_PROCESS_AND_CLOSE,
  STATE_MORE,
  STATE_LAST,
  STATE_SEARCH_END
} TaskState;

typedef enum {
  COMMAND_NONE,
  COMMAND_A,
  COMMAND_C,
  COMMAND_D,
  COMMAND_L,
  COMMAND_S,
  COMMAND_F
} CommandType;

typedef struct {
  CommandType type;
  char title[201];
  char authors[201];
  char year[5];
  char path[65];
  int pid;
  TaskState state;
} MessageToServer;

typedef struct {
  char text[520];
  int numbers[300];
  int count;
  TaskState state;
} MessageToClient;

int createFifo(const char* path);

int openFifo(const char* path, const int mode);

MessageToServer initMessage();

MessageToClient initMessageToClient();

GArray* createQuery();

void addToQuery(GArray* query, MessageToServer input);

void clearQuery(GArray* query);

void freeQuery(GArray* query);

int count_lines_with_word_exec(const char* word, const char* filename);

// Function to print the contents of a GArray of CachePriority for debugging
void print_CachePriority_garray(GArray* array);

char* garray_to_string(GArray* array);

#include <glib.h>
#include <unistd.h>

// For debugging purposes
void print_query_len(int len);

#endif  // UTILS_H
