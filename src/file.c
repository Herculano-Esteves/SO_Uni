#include "file.h"

#include <fcntl.h>
#include <glib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

MetaInfo initMetaInfo() {
  MetaInfo meta = {
    .index = -1,
    .title = "",
    .authors = "",
    .year = "",
    .path = ""
  };
  return meta;
}

FileInfo initFileInfo() {
  FileInfo file = {
    .index = {0},
    .ocupied = 0,
    .next = 0
  };
  return file;
}

void add_MetaInfo_to_file(int index, Message *input_execute) {
  
  FileInfo tempFile = initFileInfo();
  
  read_FileInfo_from_file("tmp/data.out", &tempFile, 1);
  
  if(tempFile.ocupied < FILE_MAX_WRITE){
    int pos = 0;
    MetaInfo meta = initMetaInfo();
    fill_metainfo(&meta, index, input_execute->title, input_execute->authors,
      input_execute->year, input_execute->path);
      
    for(int i = 0; i < FILE_MAX_WRITE && pos == 0; i++){
      if(tempFile.index[i] == 0){
        pos = i+1;
        tempFile.index[i] = meta.index;
        tempFile.ocupied++;
      }
    }
    
    write_MetaInfo_to_file("tmp/data.out", &meta, pos);
    
    write_FileInfo_to_file("tmp/data.out", &tempFile, 1);
    // test
    char* filetemp2;
    filetemp2 = fileinfo_to_string(&tempFile);
    write(1,filetemp2, strlen(filetemp2));
    g_free(filetemp2);
  }
}

int remove_MetaInfo_to_file(const char* file_path, int index) {
  
  FileInfo tempFile = initFileInfo();
  
  read_FileInfo_from_file(file_path, &tempFile, 1);
  
  int found = 0;
  if(tempFile.ocupied < FILE_MAX_WRITE){

    for(int i = 0; i < FILE_MAX_WRITE && found == 0; i++){
        if(tempFile.index[i] == index){
        found = 1;
        tempFile.index[i] = 0;
        tempFile.ocupied--;
    } 
  }
  
  write_FileInfo_to_file(file_path, &tempFile, 1);
  // test
  char* filetemp2;
  filetemp2 = fileinfo_to_string(&tempFile);
  write(1,filetemp2, strlen(filetemp2));
  g_free(filetemp2);
  }
  if(found) return 1;
  return 0;
}

void write_message_to_file_with_index(const char* file_path, Message *input_execute, int index){
  MetaInfo meta = initMetaInfo();
  fill_metainfo(&meta, index, input_execute->title, input_execute->authors,
    input_execute->year, input_execute->path);
  FileInfo file = initFileInfo();
  int loop = 1;
  while(loop){
    read_FileInfo_from_file(file_path, &file, loop);
    for(int i = 0; i < FILE_MAX_WRITE; i++){
      if(file.ocupied == FILE_MAX_WRITE) break;
      else if(file.index[i] == 0){
        write_MetaInfo_to_file(file_path, &meta, i+1 + ((loop-1) * FILE_MAX_WRITE));
        file.index[i] = index;
        file.ocupied++;
        if(file.ocupied == FILE_MAX_WRITE){
          file.next = 1;
          FileInfo newFile = initFileInfo();
          write_FileInfo_to_file(file_path, &newFile, loop+1);
        }
        write_FileInfo_to_file(file_path, &file, loop);
        // test
        char* filetemp2;
        filetemp2 = fileinfo_to_string(&file);
        write(1,filetemp2, strlen(filetemp2));
        g_free(filetemp2);
        return;
      }
    }
    if(file.next == 0) loop = 0;
    else loop++;
  }
  // test
  char* filetemp2;
  filetemp2 = fileinfo_to_string(&file);
  write(1,filetemp2, strlen(filetemp2));
}

MetaInfo find_metainfo_from_file(const char* file_path, int index){
  MetaInfo meta = initMetaInfo();
  FileInfo file = initFileInfo();
  int loop = 1;
  while(loop){
    read_FileInfo_from_file(file_path, &file, loop);
    for(int i = 0; i < FILE_MAX_WRITE; i++){
      if(file.index[i] == index){
        read_MetaInfo_from_file(file_path, &meta, i+1 + ((loop-1) * FILE_MAX_WRITE));
        return meta;
      }
    }
    if(file.next == 0) loop = 0;
    else loop++;
  }
  write(1, "NAO ENCONTREI\n", 15);
  strcpy(meta.title, "Nothing in file");
  return meta;
}

int remove_metainfo_from_file(const char* file_path, int index){

}

FileInfo find_fileinfo_from_file(){

}

int remove_fileinfo_from_file(){

}

MetaInfo get_metainfo_from_file(const char* file_path, int index_of_file){
  MetaInfo meta = initMetaInfo();

  int index_pos = get_pos_from_file(file_path, index_of_file);
  if(index_pos > 0){
    read_MetaInfo_from_file(file_path, &meta, index_pos);
  }

  return meta;
}

int get_pos_from_file(const char* file_path, int index){
  FileInfo file = initFileInfo();
  read_FileInfo_from_file(file_path, &file, 1);

  for(int i = 0; i < FILE_MAX_WRITE; i++){
    if(file.index[i] == index){
      return i+1;
    }
  }
  return 0;
}

int write_MetaInfo_to_file(const char *filename, MetaInfo *data, int pos) {
  if (pos < 1) {
      write(1, "INVALID POSITION\n", 17);
      return -1;
  }

  int fd = open(filename, O_WRONLY | O_CREAT, 0644);
  if (fd == -1) {
      write(1, "ERROR OPENING FILE\n", 20);
      return -1;
  }

  // Compute offset: skip FileInfo + (pos - 1) * sizeof(MetaInfo)
  off_t offset = sizeof(FileInfo) + ((pos - 1) % FILE_MAX_WRITE) * sizeof(MetaInfo);
  if(pos > FILE_MAX_WRITE){
    offset += sizeof(FileInfo) * ((pos-1) / FILE_MAX_WRITE) + sizeof(MetaInfo) * ((pos-1) / FILE_MAX_WRITE) * FILE_MAX_WRITE;
  }
  if (lseek(fd, offset, SEEK_SET) == (off_t)-1) {
      write(1, "ERROR SEEKING FILE\n", 20);
      close(fd);
      return -1;
  }

  ssize_t bytes_written = write(fd, data, sizeof(MetaInfo));
  if (bytes_written == -1 || (size_t)bytes_written != sizeof(MetaInfo)) {
      write(1, "ERROR WRITING FILE\n", 20);
      close(fd);
      return -1;
  }

  close(fd);
  return 0;
}


int read_MetaInfo_from_file(const char *filename, MetaInfo *data, int pos) {
  if (pos < 1) {
    write(1, "INVALID POSITION\n", 17);
    return -1;
  }

  int fd = open(filename, O_RDONLY);
  if (fd == -1) {
    write(1, "ERROR OPENING FILE\n", 20);
    return -1;
  }

  off_t offset = sizeof(FileInfo) + ((pos - 1) % FILE_MAX_WRITE) * sizeof(MetaInfo);
  if(pos > FILE_MAX_WRITE){
    offset += sizeof(FileInfo) * ((pos-1) / FILE_MAX_WRITE) + sizeof(MetaInfo) * ((pos-1) / FILE_MAX_WRITE) * FILE_MAX_WRITE;
  }
  if (lseek(fd, offset, SEEK_SET) == (off_t)-1) {
    write(1, "ERROR SEEKING FILE\n", 20);
    close(fd);
    return -1;
  }

  ssize_t bytes_read = read(fd, data, sizeof(MetaInfo));
  if (bytes_read == -1 || (size_t)bytes_read != sizeof(MetaInfo)) {
    write(1, "ERROR READING FILE read_MetaInfo_from_file\n", 44);
    close(fd);
    return -1;
  }

  close(fd);
  return 0;
}

int write_FileInfo_to_file(const char *filename, FileInfo *data, int pos) {
  int fd = open(filename, O_WRONLY | O_CREAT, 0644);
  if (fd == -1) {
      write(1, "ERROR OPENING FILE\n", 20);
      return -1;
  }

  off_t offset = sizeof(FileInfo) * ((pos-1)) + sizeof(MetaInfo) * ((pos-1)) * FILE_MAX_WRITE;

  if (lseek(fd, offset, SEEK_SET) == (off_t)-1) {
    write(1, "ERROR SEEKING FILE\n", 20);
    close(fd);
    return -1;
  }

  ssize_t bytes_written = write(fd, data, sizeof(FileInfo));
  if (bytes_written == -1 || (size_t)bytes_written != sizeof(FileInfo)) {
      write(1, "ERROR WRITING FILE\n", 20);
      close(fd);
      return -1;
  }

  close(fd);
  return 0;
}


int read_FileInfo_from_file(const char *filename, FileInfo *data, int pos) {

  int fd = open(filename, O_RDONLY);
  if (fd == -1) {
    write(1, "ERROR OPENING FILE\n", 20);
    return -1;
  }

  off_t offset = sizeof(FileInfo) * ((pos-1)) + sizeof(MetaInfo) * ((pos-1)) * FILE_MAX_WRITE;

  if (lseek(fd, offset, SEEK_SET) == (off_t)-1) {
    write(1, "ERROR SEEKING FILE\n", 20);
    close(fd);
    return -1;
  }

  ssize_t bytes_read = read(fd, data, sizeof(FileInfo));
  if (bytes_read == -1 || (size_t)bytes_read != sizeof(FileInfo)) {
    write(1, "ERROR READING FILE read_FileInfo_from_file\n", 44);
    close(fd);
    return -1;
  }

  close(fd);
  return 0;
}

Message* metainfo_to_message(MetaInfo *meta){
  Message *msg = g_new(Message, 1);
  *msg = initMessage();
  strncpy(msg->title, meta->title, sizeof(msg->title));
  msg->title[sizeof(msg->title) - 1] = '\0';  // Ensure null-termination

  strncpy(msg->authors, meta->authors, sizeof(msg->authors));
  msg->authors[sizeof(msg->authors) - 1] = '\0';

  strncpy(msg->year, meta->year, sizeof(msg->year));
  msg->year[sizeof(msg->year) - 1] = '\0';

  strncpy(msg->path, meta->path, sizeof(msg->path));
  msg->path[sizeof(msg->path) - 1] = '\0';
  return msg;
}

char* metainfo_to_string(const MetaInfo *info) {
  const size_t max_len = 10 + 201 + 201 + 5 + 65 + 4 + 1 + 1; // 488 bytes

  // Allocate memory for the string
  char *result = (char *)malloc(max_len);
  if (!result) {
      return NULL;
  }

  // Format the string
  int written = snprintf(result, max_len, "%d;%s;%s;%s;%s\n",
                        info->index, info->title, info->authors, info->year, info->path);
  if (written < 0 || (size_t)written >= max_len) {
      free(result);
      return NULL; // Formatting error or truncation
  }

  // Reallocate to exact size
  char *exact = (char *)realloc(result, written + 1);
  if (!exact) {
      return result;
  }
  return exact;
}

char* fileinfo_to_string(const FileInfo *info) {
  if (!info) {
      return NULL;
  }

  // Max length: "ocupied;" + x * (11 digits + 1 comma) + newline + null
  const size_t max_len = 16 + (12 * FILE_MAX_WRITE);
  char *result = (char *)malloc(max_len);
  if (!result) {
      return NULL;
  }

  // Write ocupied
  int offset = snprintf(result, max_len, "%d;", info->ocupied);
  if (offset < 0) {
      free(result);
      return NULL;
  }

  // Write all x indexes
  for (int i = 0; i < FILE_MAX_WRITE; ++i) {
      int written = snprintf(result + offset, max_len - offset, "%d%s",
                             info->index[i], (i < FILE_MAX_WRITE-1) ? "," : "\n");
      if (written < 0 || written >= (int)(max_len - offset)) {
          free(result);
          return NULL;
      }
      offset += written;
  }

  char *exact = realloc(result, offset + 1);
  return exact ? exact : result;
}



int fill_metainfo(MetaInfo *info, int index, const char *title, const char *authors,
  const char *year, const char *path) {
  if (strlen(title) > 200 || strlen(authors) > 200 ||
  strlen(year) > 4 || strlen(path) > 64) {
  return -1; // Input too long
  }

  // Fill the structure
  info->index = index;
  strncpy(info->title, title, 200);
  info->title[200] = '\0'; // Ensure null termination
  strncpy(info->authors, authors, 200);
  info->authors[200] = '\0';
  strncpy(info->year, year, 4);
  info->year[4] = '\0';
  strncpy(info->path, path, 64);
  info->path[64] = '\0';

return 0;
}