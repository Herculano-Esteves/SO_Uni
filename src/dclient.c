#include <fcntl.h>
#include <sys/wait.h>
#include <unistd.h>

#include "utils.h"

int main(int argc, char *argv[]) {
  if (argc < 2) {
    write(1, "Usage: dclient -a <title> <authors> <year> <path>\n", 51);
    _exit(1);
  }

  int server_fd = openFifo(SERVER_FIFO_PATH, O_WRONLY);

  write(1, "-- Client started --\n", 22);
  write(server_fd, "-- Client started --\n", 22);

  wait(NULL);

  return 0;
}
