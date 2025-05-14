#include "file.h"

#include <fcntl.h>
#include <glib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "cache.h"

MetaInfo initMetaInfo() {
  MetaInfo meta = {
      .index = -1, .title = "", .authors = "", .year = "", .path = ""};
  return meta;
}

FileInfo initFileInfo() {
  FileInfo file = {.index = {0}, .ocupied = 0, .next = 0};
  return file;
}

int write_message_to_file_with_index(const char* file_path,
                                     MessageToServer* input_execute,
                                     int* index) {
  MetaInfo meta = initMetaInfo();
  FileInfo file = initFileInfo();
  int loop = 1;
  int counter = 1;

  int fd = open(file_path, O_RDWR | O_CREAT, 0644);
  if (fd == -1) {
    write(2, "ERROR OPENING FILE 1 write_message_to_file_with_index\n", 55);
    return -1;
  }

  off_t file_size = lseek(fd, 0, SEEK_END);
  if (file_size == 0) {
    file = initFileInfo();
    if (write_FileInfo_to_file(fd, &file, 1) == -1) {
      close(fd);
      return -1;
    }
  }

  while (loop) {
    int sucess = read_FileInfo_from_file(fd, &file, loop);
    if (sucess == -1) {
      file = initFileInfo();
      write_FileInfo_to_file(fd, &file, loop);
      write(1, "epa nao deu\n", 13);
    }
    for (int i = 0; i < FILE_MAX_WRITE; i++) {
      if (file.ocupied == FILE_MAX_WRITE) {
        counter += FILE_MAX_WRITE;
        break;
      } else if (file.index[i] == 0) {
        if (*index != counter) {
          fill_metainfo(&meta, counter, input_execute->title,
                        input_execute->authors, input_execute->year,
                        input_execute->path);
          file.index[i] = counter;
        } else {
          fill_metainfo(&meta, *index, input_execute->title,
                        input_execute->authors, input_execute->year,
                        input_execute->path);
          file.index[i] = *index;
          counter = 0;
        }

        file.ocupied++;
        if (file.ocupied == FILE_MAX_WRITE && file.next == 0) {
          file.next = 1;
          FileInfo newFile = initFileInfo();
          write_FileInfo_to_file(fd, &newFile, loop + 1);
        }

        write_MetaInfo_to_file(file_path, &meta,
                               i + 1 + ((loop - 1) * FILE_MAX_WRITE));
        write_FileInfo_to_file(fd, &file, loop);
        /*
        // test
        char* filetemp2;
        filetemp2 = fileinfo_to_string(&file);
        write(1, filetemp2, strlen(filetemp2));
        g_free(filetemp2);
        */
        close(fd);
        if (counter) return counter;
        return (*index)++;
      }
      counter++;
    }
    if (file.next == 0)
      loop = 0;
    else
      loop++;
  }
  /*
  // test
  char* filetemp2;
  filetemp2 = fileinfo_to_string(&file);
  write(1, filetemp2, strlen(filetemp2));
  g_free(filetemp2);
  */

  close(fd);
  return 0;
}

MetaInfo find_metainfo_from_file(const char* file_path, int index) {
  MetaInfo meta = initMetaInfo();
  FileInfo file = initFileInfo();

  int fd = open(file_path, O_RDONLY);
  if (fd == -1) {
    write(2, "ERROR OPENING FILE find_metainfo_from_file\n", 44);
    return meta;
  }

  int pos_meta = (index - 1) / FILE_MAX_WRITE + 1;
  int index_new = (index - 1) % FILE_MAX_WRITE;
  if (read_FileInfo_from_file(fd, &file, pos_meta) == 0) {
    if (file.index[index_new] == index) {
      read_MetaInfo_from_file(
          fd, &meta, index_new + 1 + ((pos_meta - 1) * FILE_MAX_WRITE));
      close(fd);
      return meta;
    }
  }
  char buffer[32];  // enough to hold any int
  snprintf(buffer, sizeof(buffer), "NAO ENCONTREI: %d\n", index);
  write(1, buffer, strlen(buffer));
  strcpy(meta.title, "Nothing in file");

  close(fd);
  return meta;
}

int remove_metainfo_from_file(const char* file_path, int index) {
  int fd = open(file_path, O_RDWR | O_CREAT, 0644);
  if (fd == -1) {
    write(2, "ERROR OPENING FILE remove_metainfo_from_file\n", 46);
    return -1;
  }

  FileInfo file = initFileInfo();
  int pos_meta = (index - 1) / FILE_MAX_WRITE + 1;
  int index_new = (index - 1) % FILE_MAX_WRITE;
  if (read_FileInfo_from_file(fd, &file, pos_meta) == 0) {
    if (file.index[index_new] == index) {
      file.index[index_new] = 0;
      file.ocupied--;
      write_FileInfo_to_file(fd, &file, pos_meta);
      // test
      char* filetemp2;
      filetemp2 = fileinfo_to_string(&file);
      write(1, filetemp2, strlen(filetemp2));
      g_free(filetemp2);
      close(fd);
      return 1;
    }
  }
  // test
  char* filetemp2;
  filetemp2 = fileinfo_to_string(&file);
  write(1, filetemp2, strlen(filetemp2));

  close(fd);
  return 0;
}

int write_MetaInfo_to_file(const char* filename, MetaInfo* data, int pos) {
  if (pos < 1) {
    write(2, "INVALID POSITION\n", 17);
    return -1;
  }

  int fd = open(filename, O_WRONLY | O_CREAT, 0644);
  if (fd == -1) {
    write(2, "ERROR OPENING FILE write_MetaInfo_to_file\n", 43);
    return -1;
  }

  // Compute offset: skip FileInfo + (pos - 1) * sizeof(MetaInfo)
  off_t offset =
      sizeof(FileInfo) + ((pos - 1) % FILE_MAX_WRITE) * sizeof(MetaInfo);
  if (pos > FILE_MAX_WRITE) {
    offset += sizeof(FileInfo) * ((pos - 1) / FILE_MAX_WRITE) +
              sizeof(MetaInfo) * ((pos - 1) / FILE_MAX_WRITE) * FILE_MAX_WRITE;
  }
  if (lseek(fd, offset, SEEK_SET) == (off_t)-1) {
    write(2, "ERROR SEEKING FILE write_metainfo_to_file\n", 43);
    close(fd);
    return -1;
  }

  ssize_t bytes_written = write(fd, data, sizeof(MetaInfo));
  if (bytes_written == -1 || (size_t)bytes_written != sizeof(MetaInfo)) {
    write(2, "ERROR WRITING FILE metainfo_to_file\n", 37);
    close(fd);
    return -1;
  }

  close(fd);
  return 0;
}

int read_MetaInfo_from_file(int fd, MetaInfo* data, int pos) {
  if (pos < 1) {
    write(2, "INVALID POSITION\n", 17);
    return -1;
  }

  off_t offset =
      sizeof(FileInfo) + ((pos - 1) % FILE_MAX_WRITE) * sizeof(MetaInfo);
  if (pos > FILE_MAX_WRITE) {
    offset += sizeof(FileInfo) * ((pos - 1) / FILE_MAX_WRITE) +
              sizeof(MetaInfo) * ((pos - 1) / FILE_MAX_WRITE) * FILE_MAX_WRITE;
  }
  if (lseek(fd, offset, SEEK_SET) == (off_t)-1) {
    write(2, "ERROR SEEKING FILE read_metainfo_from_file\n", 44);
    close(fd);
    return -1;
  }

  ssize_t bytes_read = read(fd, data, sizeof(MetaInfo));
  if (bytes_read == -1 || (size_t)bytes_read != sizeof(MetaInfo)) {
    write(2, "ERROR READING FILE read_MetaInfo_from_file\n", 44);
    close(fd);
    return -1;
  }

  return 0;
}

int write_FileInfo_to_file(int fd, FileInfo* data, int pos) {
  off_t offset = sizeof(FileInfo) * ((pos - 1)) +
                 sizeof(MetaInfo) * ((pos - 1)) * FILE_MAX_WRITE;

  if (lseek(fd, offset, SEEK_SET) == (off_t)-1) {
    write(2, "ERROR SEEKING FILE write_fileinfo_to_file\n", 43);
    close(fd);
    return -1;
  }

  ssize_t bytes_written = write(fd, data, sizeof(FileInfo));
  if (bytes_written == -1 || (size_t)bytes_written != sizeof(FileInfo)) {
    write(2, "ERROR WRITING FILE fileinfo_to_file\n", 37);
    close(fd);
    return -1;
  }

  return 0;
}

int read_FileInfo_from_file(int fd, FileInfo* data, int pos) {
  off_t offset = sizeof(FileInfo) * ((pos - 1)) +
                 sizeof(MetaInfo) * ((pos - 1)) * FILE_MAX_WRITE;

  if (lseek(fd, offset, SEEK_SET) == (off_t)-1) {
    write(2, "ERROR SEEKING FILE read_fileinfo_from_file\n", 44);
    close(fd);
    return -1;
  }

  ssize_t bytes_read = read(fd, data, sizeof(FileInfo));
  if (bytes_read == -1 || (size_t)bytes_read != sizeof(FileInfo)) {
    write(2, "ERROR READING FILE read_FileInfo_from_file\n", 44);
    close(fd);
    return -1;
  }

  return 0;
}

MessageToServer* metainfo_to_message(MetaInfo* meta) {
  MessageToServer* msg = g_new(MessageToServer, 1);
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

char* metainfo_to_string(const MetaInfo* info) {
  const size_t max_len = 10 + 201 + 201 + 5 + 65 + 4 + 1 + 1;  // 488 bytes

  // Allocate memory for the string
  char* result = (char*)malloc(max_len);
  if (!result) {
    return NULL;
  }

  // Format the string
  int written = snprintf(result, max_len, "%d;%s;%s;%s;%s\n", info->index,
                         info->title, info->authors, info->year, info->path);
  if (written < 0 || (size_t)written >= max_len) {
    free(result);
    return NULL;  // Formatting error or truncation
  }

  // Reallocate to exact size
  char* exact = (char*)realloc(result, written + 1);
  if (!exact) {
    return result;
  }
  return exact;
}

char* fileinfo_to_string(const FileInfo* info) {
  if (!info) {
    return NULL;
  }

  // Max length: "ocupied;" + x * (11 digits + 1 comma) + newline + null
  const size_t max_len = 16 + (12 * FILE_MAX_WRITE);
  char* result = (char*)malloc(max_len);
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
    int written =
        snprintf(result + offset, max_len - offset, "%d%s", info->index[i],
                 (i < FILE_MAX_WRITE - 1) ? "," : "\n");
    if (written < 0 || written >= (int)(max_len - offset)) {
      free(result);
      return NULL;
    }
    offset += written;
  }

  char* exact = realloc(result, offset + 1);
  return exact ? exact : result;
}

int fill_metainfo(MetaInfo* info, int index, const char* title,
                  const char* authors, const char* year, const char* path) {
  if (strlen(title) > 200 || strlen(authors) > 200 || strlen(year) > 4 ||
      strlen(path) > 64) {
    return -1;  // Input too long
  }

  // Fill the structure
  info->index = index;
  strncpy(info->title, title, 200);
  info->title[200] = '\0';  // Ensure null termination
  strncpy(info->authors, authors, 200);
  info->authors[200] = '\0';
  strncpy(info->year, year, 4);
  info->year[4] = '\0';
  strncpy(info->path, path, 64);
  info->path[64] = '\0';

  return 0;
}

ServerCache initServerCache() {
  ServerCache server_cache = {.prevIndex = 1, .prevCacheSize = 0};
  return server_cache;
}

int load_server(ServerCache* server_cache, GArray* cache_keys, int size) {
  // Create in case it doesnt exist
  int fd = open(PATH_TO_SERVER, O_RDWR | O_CREAT, 0644);
  if (fd == -1) {
    write(2, "ERROR OPENING FILE load_server\n", 32);
    return -1;
  }

  if (lseek(fd, 0, SEEK_SET) == (off_t)-1) {
    write(2, "ERROR SEEKING FILE load_server 1\n", 34);
    close(fd);
    return -1;
  }

  ssize_t bytes_read = read(fd, server_cache, sizeof(ServerCache));
  if (bytes_read == -1) {
    write(2, "ERROR READING FILE load_server 1\n", 34);
    close(fd);
    return -1;
  }

  char logbuf[25] = {0};
  if (bytes_read == 0) {
    if (lseek(fd, 0, SEEK_SET) == (off_t)-1) {
      write(2, "ERROR SEEKING FILE load_server 2\n", 34);
      close(fd);
      return -1;
    }

    server_cache->prevIndex = 1;

    snprintf(logbuf, sizeof(logbuf), "CRIOU COM INDEX %d\n",
             server_cache->prevIndex);
    write(1, logbuf, strlen(logbuf));

    write(fd, server_cache, sizeof(ServerCache));
  } else {
    if (lseek(fd, sizeof(ServerCache), SEEK_SET) == (off_t)-1) {
      write(2, "ERROR SEEKING FILE load_server 2\n", 34);
      close(fd);
      return -1;
    }

    int real_size = 0;
    if (server_cache->prevCacheSize > size)
      real_size = size;
    else
      real_size = server_cache->prevCacheSize;

    g_array_set_size(cache_keys, real_size);

    bytes_read = read(fd, cache_keys->data, sizeof(CachePriority) * real_size);
    if (bytes_read == -1) {
      write(2, "ERROR READING FILE load_server\n", 32);
      close(fd);
      return -1;
    }

    snprintf(logbuf, sizeof(logbuf), "TEM DE INDEX %d\n",
             server_cache->prevIndex);
    write(1, logbuf, strlen(logbuf));
  }

  close(fd);
  return 0;
}

int save_server(ServerCache* server_cache, GArray* cache_keys) {
  int fd = open(PATH_TO_SERVER, O_WRONLY | O_CREAT, 0644);
  if (fd == -1) {
    write(2, "ERROR OPENING FILE save_server\n", 32);
    return -1;
  }

  if (lseek(fd, 0, SEEK_SET) == (off_t)-1) {
    write(2, "ERROR SEEKING FILE save_server 1\n", 34);
    close(fd);
    return -1;
  }

  ssize_t bytes_written = write(fd, server_cache, sizeof(ServerCache));
  if (bytes_written == -1 || (size_t)bytes_written != sizeof(ServerCache)) {
    write(2, "ERROR WRITING FILE 1 save server\n", 34);
    close(fd);
    return -1;
  }

  if (lseek(fd, sizeof(ServerCache), SEEK_SET) == (off_t)-1) {
    write(2, "ERROR SEEKING FILE save_server 2\n", 34);
    close(fd);
    return -1;
  }

  bytes_written =
      write(fd, cache_keys->data, sizeof(CachePriority) * cache_keys->len);
  if (bytes_written == -1 ||
      (size_t)bytes_written != sizeof(CachePriority) * cache_keys->len) {
    write(2, "ERROR WRITING FILE 2 save server\n", 34);
    close(fd);
    return -1;
  }

  char logbuf[25];
  snprintf(logbuf, sizeof(logbuf), "salvou DE INDEX %d\n",
           server_cache->prevIndex);
  write(1, logbuf, strlen(logbuf));

  close(fd);
  return 0;
}
