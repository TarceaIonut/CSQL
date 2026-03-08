#include "basic_file_io.h"
#include <dirent.h>

uint8_t directory_exists(char* path) {
    struct stat st = {0};
    if (stat(path, &st) == -1){
        return 0;
    }
    return S_ISDIR(st.st_mode);
}
uint8_t directory_new(char* path) {
    return mkdir(path, 0777) == 0;
}
char* file_to_string(char* path, int *len) {
    FILE* f = fopen(path, "rb");
    if (!f) return NULL;

    fseek(f, 0, SEEK_END);
    *len = ftell(f);
    rewind(f);

    char* buffer = malloc(*len + 1);
    if (buffer) {
        fread(buffer, 1, *len, f);
        buffer[*len] = '\0';
    }
    fclose(f);
    return buffer;
}
int write_to_file(char* content, int len, char* filename) {
    FILE *f = fopen(filename, "w");
    if (f == NULL) {
        printf("error opening/creating file: %s", filename);
        return 0;
    }
    int write = fwrite(content, len, 1, f);
    fclose(f);
    return write;
}
int read_directory(vector* read_files, char* path, int take){
    printf("read_directory %s\n", path);
    VECTOR_NEW(read_files, char[256]);
    DIR* dir = opendir(path);
    if (!dir){
        printf("opendir fail path = %s\n", path);
        return -1;
    }
    struct dirent *entry;
    char entry_path[1024];
    strcpy(entry_path, path);
    int len_path = strlen(path);
    entry_path[len_path] = '\\'; len_path++;
    uint8_t result;
    while (entry = readdir(dir)) {
        if (entry->d_name[0] == '.') continue;
        IS_DIR(entry, entry_path, entry->d_name, len_path, result);
        if ((result & ((take & DIR_TYPE) != 0)) || (!result & ((take & FILE_TYPE) != 0))) {
            vector_push(read_files, entry->d_name);
        }
    }
    closedir(dir);
    return 0;
}
int path_exists(char *path) {
    struct stat buffer;
    // stat() returns 0 on success, -1 on failure
    if (stat(path, &buffer) == 0) {
        return 1;
    } else {
        return 0;
    }
}
int delete_file(char* path, int recursive) {
    if (!path_exists(path)){
        return 0;
    }
    char command[521];
    #ifdef _WIN32
    sprintf(command, "rmdir /s /q %s", path);
    #else
    sprintf(command, "rm -rf %s", path);
    #endif
    //printf("system command = %s\n", command);
    system(command);
    return 1;
}
