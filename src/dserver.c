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

  int cache_size = atoi(argv[2]);
  
  write(1, "-- Server started --\n", 22);
  char output[256];
  snprintf(output, 256, "[INFO] Document folder: %s\n", argv[1]);
  write(1, output, strlen(output));
  snprintf(output, 256, "[INFO] Cache size: %s\n", argv[2]);
  write(1, output, strlen(output));
    
  // create fifo for server
  if (createFifo(SERVER_FIFO_PATH) != 0) {
    printf("Error creating fifo\n");
    return 1;
  }
  // open fifo for client
  int fifo_fd = openFifo(SERVER_FIFO_PATH, O_RDONLY);
  if (fifo_fd < 0) {
    printf("Error opening fifo\n");
    return 1;
  }
  
  int fds_read_server[2];
  pipe(fds_read_server);
  
  // Start reader process
  if (fork() == 0) {
    // close unused pipe end
    close(fds_read_server[0]);
    
    // read and loop parameters
    int read_bytes = 0;
    int loop = 1;
    while (loop) {

      Mensage input;
      if ((read_bytes = read(fifo_fd, &input, sizeof(Mensage))) == sizeof(Mensage)) {

        write(1, "\n-- Received request --\n", 24);
        printf("PID: %d, Command: %s, Message: %s\n", input.pid, input.command, input.message);
        // send to pipe to execute
        write(fds_read_server[1], &input, read_bytes);
        
        // close condition
        if(strncmp(input.command, "-f", 2) == 0) {
          loop = 0;
        }
      }
    }
    write(1, "Son is shutting down\n", 14);
    close(fifo_fd);
    close(fds_read_server[1]);
    
    _exit(0);
  } else {
    close(fds_read_server[1]);
    
    GHashTable *data = g_hash_table_new(g_int_hash, g_int_equal);
    
    int bytes_read = 0;
    Mensage input;
    int loop = 1;
    while (loop) {
      if ((bytes_read = read(fds_read_server[0], &input, sizeof(Mensage))) > 0) {
        printf("PID: %d, Command: %s, Message: %s\n", input.pid, input.command, input.message);
        // close condition
        if(strncmp(input.command, "-f", 2) == 0) {
          printf("Server is shuting down\n");
          strcpy(input.message, "Server is shutting down");
          loop = 0;
        }
        
        // open client fifo
        char client_fifo_name[50];
        sprintf(client_fifo_name, CLIENT "_%d", input.pid);
        int fd_client = openFifo(client_fifo_name, O_WRONLY);
        
        // temporary answer to client
        write(fd_client, &input, sizeof(Mensage));
        
        close(fd_client);
      }
    }
    
    g_hash_table_destroy(data);
    close(fds_read_server[0]);
  }
  
  wait(NULL);
  
  // close fifo
  close(fifo_fd);
  if(unlink(SERVER_FIFO_PATH) < 0){
    printf("Error unlinking fifo\n");
    return 1;
  }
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
