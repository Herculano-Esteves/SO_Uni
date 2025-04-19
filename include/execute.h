#ifndef EXECUTE_H
#define EXECUTE_H

#include <glib.h>

void executeProgram(char *argv[], int fds_execution_server, int fds_read_server);

char* garray_to_string(GArray* array);

#endif  // EXECUTE_H
