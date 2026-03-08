#ifndef BASIC_IO_H
#define BASIC_IO_H

#include <stdio.h>
#include <sys\stat.h>
#include "vector.h"

#ifdef _WIN32
    #include <direct.h>
    #define mkdir(path, mode) _mkdir(path)
#else
    #include <unistd.h>
#endif

#ifdef _WIN32
    #include <windows.h>
    #define IS_DIR(entry, entry_path, name, len_path, result) strcpy(entry_path + len_path, name);  \
    result = ((GetFileAttributes(entry_path) & FILE_ATTRIBUTE_DIRECTORY) != 0) 
    #define PATH_SEPARATOR "\\"
    #define delete_file_(path) DeleteFile(path)
    #define delete_dir_(path) RemoveDirectory(path)
#else
    #define IS_DIR(entry, entry_path, name, len_path, result) result = (entry->d_type == DT_DIR)
    #define PATH_SEPARATOR "/"
    #define delete_file_(path) remove(path)
    #define delete_dir_(path) rmdir(path)
#endif

#define FILE_TYPE 1
#define DIR_TYPE 2

typedef struct file_type_{
    char name[256];
    uint8_t is_file;
}file_type;

uint8_t directory_exists(char* path);
uint8_t directory_new(char* path);
int read_directory(vector* read_files, char* path, int take);
char* file_to_string(char* path, int *len);
int write_to_file(char* content, int len, char* filename);
int delete_file(char* path, int recursive);

#endif