#ifndef FILE_H
#define FILE_H

#include "utils.h"

#define FILE_MAX_WRITE 10

#define PATH_TO_WRITE "tmp/data.out"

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

MetaInfo initMetaInfo();

FileInfo initFileInfo();

void add_MetaInfo_to_file(int index, Message *input_execute);

int remove_MetaInfo_to_file(const char* file_path, int index);

MetaInfo get_metainfo_from_file(const char* file_path, int index_of_file);

int get_pos_from_file(const char* file_path, int index);

char* metainfo_to_string(const MetaInfo *info);

Message* metainfo_to_message(MetaInfo *meta);

char* fileinfo_to_string(const FileInfo *info);

int fill_metainfo(MetaInfo *info, int index, const char *title, const char *authors,
  const char *year, const char *path);





int write_MetaInfo_to_file(const char *filename, MetaInfo *data, int pos);

int read_MetaInfo_from_file(const char *filename, MetaInfo *data, int pos);

int write_FileInfo_to_file(const char *filename, FileInfo *data, int pos);

int read_FileInfo_from_file(const char *filename, FileInfo *data, int pos);



void write_message_to_file_with_index(const char* file_path, Message *input_execute, int index);

MetaInfo find_metainfo_from_file(const char* file_path, int index);

#endif  // FILE_H