#ifndef DSERVER_H
#define DSERVER_H

#include <glib.h>

int open_file(char *filename);

int input_file(char *base_path);

int index_file(GHashTable *data, char *filename);

#endif  // DSERVER_H