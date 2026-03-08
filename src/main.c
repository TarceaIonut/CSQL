#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "run_script.h"


int ci_parse(int argument_nr, int nr_args, char** args) {
    if (argument_nr >= nr_args) {
        goto unexpectedEnd;    
    }
    if (strcmp(args[argument_nr], "-f") == 0) {
        argument_nr++;
        if (argument_nr >= nr_args) {
            goto unexpectedEnd;
        }
        FILE* file = fopen(args[argument_nr], "r");
        if (!file){
            goto canNotFindFile;
        }
        fseek(file, 0, SEEK_END);
        int file_size = ftell(file);
        rewind(file);
        char* file_buffer = malloc(file_size + 1);
        fread(file_buffer, 1, file_size, file);
        file_buffer[file_size] = 0;
        fclose(file);
        run_script(file_buffer, file_size);
    }
    if (strcmp(args[argument_nr], "-s") == 0) {
        argument_nr++;
        if (argument_nr >= nr_args) {
            goto unexpectedEnd;
        }
        run_script(args[argument_nr], (int)strlen(args[argument_nr]));
    }
    return 0;
unexpectedEnd:
    printf("general parse at last number\n");
    return -1;
canNotFindFile:
    printf("file not found\n");
    return -1;
}

int main(int args_nr, char** args) {
    printf("%s\n", args[0]);
    if (args_nr == 1) {
        printf("version fuck me:%s\n", args[0]);
        exit(0);
    }
    ci_parse(1, args_nr, args);
}