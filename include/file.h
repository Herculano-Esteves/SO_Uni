#ifndef FILE_H
#define FILE_H

#include "utils.h"

#define FILE_MAX_WRITE 10000

#define PATH_TO_WRITE "tmp/data.out"
#define PATH_TO_SERVER "tmp/server.out"

typedef struct {
  int index;
  char title[201];
  char authors[201];
  char year[5];
  char path[65];
} MetaInfo;

typedef struct {
  int ocupied;
  int index[FILE_MAX_WRITE];
  int next;
} FileInfo;

typedef struct {
  int prevIndex;
  int prevCacheSize;
} ServerCache;

MetaInfo initMetaInfo();

FileInfo initFileInfo();

char* metainfo_to_string(const MetaInfo* info);

MessageToServer* metainfo_to_message(MetaInfo* meta);

char* fileinfo_to_string(const FileInfo* info);

int fill_metainfo(MetaInfo* info, int index, const char* title,
                  const char* authors, const char* year, const char* path);

int write_MetaInfo_to_file(const char* filename, MetaInfo* data, int pos);

int read_MetaInfo_from_file(int fd, MetaInfo* data, int pos);

int write_FileInfo_to_file(int fd, FileInfo* data, int pos);

int read_FileInfo_from_file(int fd, FileInfo* data, int pos);

int write_message_to_file_with_index(const char* file_path,
                                     MessageToServer* input_execute,
                                     int* index);

MetaInfo find_metainfo_from_file(const char* file_path, int index);

int remove_metainfo_from_file(const char* file_path, int index);

int load_server(ServerCache* server_cache, GArray* cache_keys, int size);

ServerCache initServerCache();

int save_server(ServerCache* server_cache, GArray* cache_keys);

#endif  // FILE_H
