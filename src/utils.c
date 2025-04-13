#include "utils.h"

#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

int createFifo(const char *path) {
  int fd = mkfifo(path, 0644);

  if (fd < 0) {
    return -1;
  }

  return 0;
}

int openFifo(const char *path, const int mode) {
  int fd = open(path, mode);

  if (fd < 0) {
    return -1;
  }

  return fd;
}