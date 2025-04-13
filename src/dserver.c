#include "dserver.h"

#include <fcntl.h>
#include <glib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "sys/wait.h"
#include "utils.h"

int main(int argc, char *argv[]) {
  if (argc < 3) {
    write(1, "Usage: dserver <document_folder> <cache_size>\n", 47);
    return 1;
  }

  GHashTable *data = g_hash_table_new(g_int_hash, g_int_equal);
  int cache_size = atoi(argv[2]);

  write(1, "-- Server started --\n", 22);
  char output[256];
  snprintf(output, 256, "[INFO] Document folder: %s\n", argv[1]);
  write(1, output, strlen(output));
  snprintf(output, 256, "[INFO] Cache size: %s\n", argv[2]);
  write(1, output, strlen(output));

  // create fifo
  int fifo_res = createFifo(SERVER_FIFO_PATH);
  if (fifo_res != 0) {
    write(2, "Error creating fifo\n", 20);
    return 1;
  }

  int fifo_fd = openFifo(SERVER_FIFO_PATH, O_RDONLY);
  // int fifo_fd_mock = openFifo(SERVER_FIFO_PATH, O_WRONLY);
  if (fifo_fd < 0) {
    write(2, "Error opening fifo\n", 19);
    return 1;
  }

  int fds_read_server[2];
  pipe(fds_read_server);

  // Start reader process
  if (fork() == 0) {
    close(fds_read_server[0]);

    int read_bytes = 0;
    char buffer[256];

    while (1) {
      if ((read_bytes = read(fifo_fd, buffer, sizeof(buffer))) > 0) {
        write(1, "-- Received request --\n", 24);
        write(fds_read_server[1], buffer, read_bytes);
      }
    }
  } else {
      close(fds_read_server[1]);

      int bytes_read = 0;
      char buffer[256];
      while (1) {
          if ((bytes_read = read(fds_read_server[0], buffer, sizeof(buffer))) > 0) {
            write(1, buffer, bytes_read);
          }
      }
  }

  g_hash_table_destroy(data);

  return 0;
}

int input_file(char *base_path) {
  write(1, "Enter file name:\n", 18);
  char filename[64] = {0};
  read(0, filename, sizeof(filename));

  char *newline = strchr(filename, '\n');
  if (newline) *newline = '\0';

  char filepath[256];
  snprintf(filepath, sizeof(filepath), "%s/%s", base_path, filename);

  return open_file(filepath);
}

int index_file(GHashTable *data, char *filename) {
  int fd = open_file(filename);
  if (fd < 0) {
    return -1;
  }

  int index = g_hash_table_size(data);
  char *filename_copy = strdup(filename);
  g_hash_table_insert(data, GINT_TO_POINTER(index), filename_copy);

  return index;
}

int open_file(char *filename) {
  int fd = open(filename, O_RDONLY);

  if (fd < 0) {
    char output[256];
    snprintf(output, sizeof(output), "Error opening file %s\n", filename);
    write(2, output, strlen(output));
    return -1;
  }

  return fd;
}
