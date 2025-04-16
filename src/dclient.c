#include <fcntl.h>
#include <sys/wait.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>

#include "dclient.h"
#include "utils.h"


int main(int argc, char *argv[]) {
  if (argc < 2 || argc > 6 || strlen(argv[1]) != 2 || checkArgumentsLneght(argc, argv) > 512) {
    write(1, "Size limit for arguments: 512\n", 31);
    write(1, "Usage: dclient -a <title> <authors> <year> <path>\n", 51);
    write(1, "Exit: dclient -f\n", 18);
    _exit(1);
  }
  
  int pid = getpid();
  char client_fifo_name[50];
  sprintf(client_fifo_name, CLIENT "_%d", pid);
  if(createFifo(client_fifo_name) < 0) _exit(1);

  Mensage input;

  input.pid = pid;
  snprintf(input.command, sizeof(input.command), "%s", argv[1]);
  input.message[0] = '\0';
  for(int i = 2; i < argc; i++) {
    strncat(input.message, argv[i], sizeof(input.message) - strlen(input.message) - 1);
    if (i < argc - 1) {
        strncat(input.message, " ", sizeof(input.message) - strlen(input.message) - 1);
    }
  }
  
  // fifo to send the message
  int server_fd = openFifo(SERVER_FIFO_PATH, O_WRONLY);
  if(server_fd < 0){
    unlink(client_fifo_name);
    _exit(1);
  }

  // send message to server
  write(1, "-- Client started --\n", 22);
  write(server_fd, &input, sizeof(Mensage));
  close(server_fd);


  // fifo to recieve the task
  int client_fd = openFifo(client_fifo_name, O_RDONLY);
  if (client_fd < 0) {
    unlink(client_fifo_name);
    _exit(1);
  }

  int loop = 1;
  char answer[4];
  while (loop) {
    if (read(client_fd, &answer, sizeof(answer)) > 0) {
      write(1,answer, 4);
      loop = 0;
    }
  }

  if(unlink(client_fifo_name) < 0){
    printf("Error unlinking fifo\n");
    return 1;
  }
  return 0;
}

int checkArgumentsLneght(int argc, char *argv[]){
  int length = 0;
  for(int i = 2; i < argc; i++){
    length += strlen(argv[i]);
  }
  return length;
}