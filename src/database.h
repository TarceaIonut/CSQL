#ifndef DATABASE_H
#define DATABASE_H

#include "vector.h"
#include <stdint.h>

typedef enum DataType_{
    INT_TYPE = 0,
    STRING = 1,
    DATA_TYPE_NR = 2
}DataType;



typedef struct table_ {
    char name[256];
    uint32_t colum_dynamic_index;
    vector colums;
    vector row_data;
}table;
typedef struct database_{
    char name[256];
    vector tables;
}database;
typedef struct table_colum_{
    char* name;
    uint32_t data_size;
    uint32_t offset;
    DataType dataType;
}table_colum;
typedef struct malloc_size_ {
    void* data;
    int size;
}malloc_size;
typedef struct colum_query_info_{
    uint32_t data_size;
    uint32_t offset;
    DataType dataType;
    uint32_t is_static;
    uint32_t table_pozition;
}colum_query_info;
typedef struct set_entity_ {
    vector colum_query_info_vector;
    vector row_data_vector_vector;
}set_entity;

void database_new(database* d, char name[256]);
int table_new(table* t, char name[256]);
int colum_new(table_colum* t, char* name, uint32_t data_size, uint32_t offset, uint8_t is_static, DataType dataType);
int create_database(char* database_name);
int read_database(database *db, const char* database_path);
int create_tablebase(table* t, char* database_name);
int database_has_table_name(database* db, char* table_name);
int table_free(table* t);
void tablebase_print(table* t, uint8_t debug);
void database_print(database* db, uint8_t debug);
void print_table_colum_vector(vector *v);
void database_free(database* db);
int read_table_from_buffer(table *t, char* buff, int len, char* name);
int database_find_table(database* db, char *table_name, table** t);
int table_find_colum(table *t, char* colum_name, table_colum** tc);
int select_query_table(vector *colum_names, table* t);

int colum_query_info_set(colum_query_info* colum_indexes, vector *colum_names, table* t);



#endif