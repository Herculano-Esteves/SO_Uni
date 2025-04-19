#include "read.h"

#include <fcntl.h>
#include <glib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "utils.h"

void readProgram(int fds_read_server){
  // open fifo for client
  int fifo_fd = openFifo(SERVER_FIFO_PATH, O_RDONLY);
  if (fifo_fd < 0) {
    write(1, "Error opening fifo\n", 20);
    _exit(1);
  }
  
  // read and loop parameters
  int loop = 1;
  while (loop) {
    Message input = initMessage();
    if ((read(fifo_fd, &input, sizeof(Message))) == sizeof(Message)) {
      
      //write(1, "\n-- Received request --\n", 24);
      // send to pipe to execute
      write(fds_read_server, &input, sizeof(Message));
      
      // close condition
      if(input.state == STATE_CLOSE) {
        loop = 0;
      }
    }
  }
  
  // close fifo
  close(fifo_fd);
  if(unlink(SERVER_FIFO_PATH) < 0){
    write(1, "Error unlinking fifo\n", 22);
    _exit(1);
  }
  write(1, "Son is shutting down\n", 22);
  close(fifo_fd);
}
