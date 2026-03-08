#include "database.h"
#include "basic_file_io.h"
#include <string.h>
#include <dirent.h>

void tablebase_print(table* t, uint8_t debug);

void database_new(database* d, char name[256]){
    strcpy(d->name, name);
    VECTOR_NEW(&(d->tables), table);
}
int table_new(table* t, char name[256]){
    strcpy(t->name, name);
    VECTOR_NEW(&(t->colums), table_colum);
}
int colum_new(table_colum* t, char* name, uint32_t data_size, uint32_t offset, uint8_t is_static, DataType dataType){
    int len = strlen(name) + 1;
    t->name = malloc(len);
    memcpy(t->name, name, len);
    t->dataType = dataType;
    t->data_size = data_size;
    t->offset = offset;
    return (t->name == NULL);
}
int create_database(char* database_name) {
    int len = strlen("DB"PATH_SEPARATOR) + strlen(database_name);
    char* dir_path = malloc(len+1);
    dir_path[len] = 0;
    sprintf(dir_path, "DB"PATH_SEPARATOR"%s", database_name);
    int u;
    if (directory_exists(dir_path)) {
        printf("database %s exists\n", database_name);
        u = 0;
    }
    else{
        printf("create_database = %s\n", database_name);
        directory_new(dir_path);
        u = 1;
    }
    free(dir_path);
    return u;
}
void write_string(vector *buffer, char* string) {
    int len = strlen(string) + 1;
    _vector_push_anything(buffer, string, len);
}
void write_int(vector *buffer, int val) {
    _vector_push_anything(buffer, &val, sizeof(int));
}
int create_tablebase(table* t, char* database_name) {
    printf("create_tablebase = %s for database = %s\n", t->name, database_name);
    vector buffer;
    vector_new_alloc(&buffer, 1, 10000);
    int nr_rows = t->row_data.size;
    int nr_colums = t->colums.size;
    int colum_dynamic_index = t->colum_dynamic_index;
    write_int(&buffer, nr_rows);
    write_int(&buffer, nr_colums);
    write_int(&buffer, colum_dynamic_index);
    int row_alocated_lenght = t->row_data.value_size;
    for (int i = 0; i < nr_colums; i++) {
        table_colum* colum = (table_colum*)vector_at(&(t->colums), i);
        write_string(&buffer, colum->name);
        write_int(&buffer, colum->data_size);
        write_int(&buffer, colum->offset);
        write_int(&buffer, colum->dataType);
    }
    int len_static;
    if (t->colum_dynamic_index == t->colums.size) {
        len_static = row_alocated_lenght;
    }else{
        len_static = ((table_colum*)vector_at(&(t->colums), t->colum_dynamic_index))->offset;
    }
    for (int i = 0; i < nr_rows; i++) {
        void* row = vector_at(&(t->row_data), i);
        _vector_push_anything(&buffer, row, len_static);
        char* row_dynamic_start = (char*)row + len_static;
        for (int j = colum_dynamic_index; j < nr_colums; j++){
            malloc_size ms = ((malloc_size*)(row_dynamic_start))[j - t->colum_dynamic_index];
            write_int(&buffer, ms.size);
            _vector_push_anything(&buffer, ms.data, ms.size);
        }
    }
    char path[256];
    sprintf(path, "DB"PATH_SEPARATOR"%s"PATH_SEPARATOR"%s", database_name, t->name);
    write_to_file(buffer.data, buffer.size, path);
    vector_free(&buffer);
    return 1;
}

int get_int_buffer(char* buffer, int *buff_poz) {
    int x = *(int*)(buffer + *buff_poz);
    *buff_poz += sizeof(int);
    return x;
}
uint8_t get_bool_buffer(char* buffer, int *buff_poz) {
    uint8_t x = (uint8_t)buffer[*buff_poz];
    *buff_poz++;
    return x;
}
char* get_string_buffer(char* buffer, int *buff_poz){
    char* string_start = buffer + *buff_poz;
    int len = strlen(string_start);
    char* string = malloc(len + 1);
    memcpy(string, string_start, len + 1);
    *buff_poz += len + 1;
    return string;
}
void memcpy_buffer(void* dest, char* buffer, int size, int *buff_poz) {
    memcpy(dest, buffer, size);
    buff_poz += size;
}
int read_table_colum(table_colum *tc, char* buff, int* buff_poz) {
    tc->name = get_string_buffer(buff, buff_poz);
    tc->data_size = get_int_buffer(buff, buff_poz);
    tc->offset = get_int_buffer(buff, buff_poz);
    tc->dataType = get_int_buffer(buff, buff_poz);
}
int read_table_from_buffer(table *t, char* buff, int len, char* name) {
    strcpy(t->name, name);
    int buff_poz = 0;
    int nr_rows = get_int_buffer(buff, &buff_poz);
    int nr_colums = get_int_buffer(buff, &buff_poz);
    t->colum_dynamic_index = get_int_buffer(buff, &buff_poz);
    VECTOR_NEW(&(t->colums), table_colum);
    vector_alloc_size(&(t->colums), nr_colums);
    
    int row_alocated_lenght = 0;
    for (int i = 0; i < nr_colums; i++) {
        table_colum* colum = (table_colum*)vector_at(&(t->colums), i);
        read_table_colum(colum, buff, &buff_poz);
        if (i < t->colum_dynamic_index) {
            row_alocated_lenght += colum->data_size;
        }else{
            row_alocated_lenght += sizeof(malloc_size);
        }
    }
    vector_new(&(t->row_data), row_alocated_lenght);
    vector_alloc_size(&(t->row_data), nr_rows);
    int len_static;
    if (t->colum_dynamic_index == t->colums.size) {
        len_static = row_alocated_lenght;
    }else{
        len_static = ((table_colum*)vector_at(&(t->colums), t->colum_dynamic_index))->offset;
    }
    for (int i = 0; i < nr_rows; i++) {
        void* row = vector_at(&(t->row_data), i);
        memcpy_buffer(row, buff, len_static, &buff_poz);
        char* row_dynamic_start = (char*)row + len_static;
        for (int j = t->colum_dynamic_index; j < nr_colums; j++) {
            int dynamic_element_size = get_int_buffer(buff, &buff_poz);
            void* new_dynamic_element = malloc(dynamic_element_size);
            memcpy_buffer(new_dynamic_element, buff, dynamic_element_size, &buff_poz);
            ((malloc_size*)(row_dynamic_start))[j - t->colum_dynamic_index].data = new_dynamic_element;
            ((malloc_size*)(row_dynamic_start))[j - t->colum_dynamic_index].size = dynamic_element_size;
        }
    }
    return 0;
}
int read_database(database *db, const char* database_name){
    VECTOR_NEW(&(db->tables), table);
    char database_path[256];
    sprintf(database_path, "DB"PATH_SEPARATOR"%s", database_name);
    DIR* dir = opendir(database_path);
    if (!dir){
        printf("opendir fail path = %s\n", database_path);
        return -1;
    }
    strcpy(db->name, database_name);
    struct dirent *entry;
    char entry_path[1024];
    strcpy(entry_path, database_path);
    int len_path = strlen(database_path);
    entry_path[len_path] = PATH_SEPARATOR[0]; len_path++;
    uint8_t result;
    table t;
    while (entry = readdir(dir)) {
        if (entry->d_name[0] == '.') continue;
        strcpy(entry_path + len_path, entry->d_name);
        if (!directory_exists(entry_path)) {
            int len;
            char* file_buff = file_to_string(entry_path, &len);
            read_table_from_buffer(&t, file_buff, len, entry->d_name);
            vector_push(&(db->tables), &t);
            free(file_buff);
        }
    }
    printf("read_database %s\n", database_name);
    closedir(dir);
    return 1;
}
int database_has_table_name(database* db, char* table_name){
    for (int i = 0; i < db->tables.size; i++) {
        table *t = (table*)vector_at(&(db->tables), i);
        if (strcmp(t->name, table_name) == 0) {
            return 1;
        }
    }
    return 0;
}
int table_free(table* t){
    if (t->colum_dynamic_index < t->colums.size) {
        int offset_dynamic = ((table_colum*)vector_at(&(t->colums), t->colum_dynamic_index))->offset;
        for (int j = 0; j < t->row_data.size; j++) {
            int off = offset_dynamic;
            void** row = vector_at(&(t->row_data), j);
            for (int i = t->colum_dynamic_index; i < t->colums.size; i++){
                free(*(void**)(row + off));
                off += sizeof(void*);
            }
        }
    }
    vector_free(&(t->row_data));
    for (int i = 0; i < t->colums.size; i++) {
        free(((table_colum*)vector_at(&(t->colums), i))->name);
    }
    vector_free(&(t->colums));
}
void database_free(database* db) {
    for (int i = 0; i < db->tables.size; i++){
        table_free(vector_at(&(db->tables), i));
    }
    vector_free(&(db->tables));
}
void tablebase_print(table* t, uint8_t debug) {
    if (debug) {
        printf("colum_dynamic_index = %d, row lenght = %d\n", t->colum_dynamic_index, t->row_data.value_size);
        
    }
    printf("table name = %s\n", t->name);
    for (int i = 0; i < t->colums.size; i++) {
        table_colum* tc = vector_at(&(t->colums), i);
        printf("colum %d name = %s\n", i, tc->name);
        if (debug) {
            printf("data_size = %d, dataType = %d, offset = %d\n", tc->data_size, tc->dataType, tc->offset);
        }
    }
}
void database_print(database* db, uint8_t debug) {
    printf("database name = %s\n", db->name);
    printf("number of tables = %d\n", db->tables.size);
    for (int i = 0; i < db->tables.size; i++) {
        printf("table %d:\n", i + 1);
        tablebase_print(vector_at(&(db->tables), i), debug);
    }
}
void print_table_colum_vector(vector *v) {
    for (int i = 0; i < v->size; i++) {
        table_colum *tc = vector_at(v, i);
        printf("colum %d name = %s\n", i, tc->name);
        printf("data_size = %d, dataType = %d, offset = %d\n", tc->data_size, tc->dataType, tc->offset);
    }
}
int database_find_table(database* db, char *table_name, table** t){
    for (int i = 0; i < db->tables.size; i++){
        table* t_c = vector_at(&(db->tables), i);
        if (strcmp(t_c->name, table_name) == 0){
            *t = t_c;
            return i;
        }
    }
    return -1;
}
int table_find_colum(table *t, char* colum_name, table_colum** tc){
    for (int i = 0; i < t->colums.size; i++){
        table_colum* tc_c = vector_at(&(t->colums), i);
        if (strcmp(tc_c->name, colum_name) == 0){
            *tc = tc_c;
            return i;
        }
    }
    return -1;
}
int colum_query_info_create_print_string(colum_query_info *info, int size, char* string) {
    int index = 0;
    for (int i = 0; i < size; i++){
        if (info[index].dataType == INT_TYPE){
            memcpy(string + index, "%.*s ", sizeof("%d ") - 1);
            index += sizeof("%d ") - 1;
        }else{
            memcpy(string + index, "%.*s ", sizeof("%.*s ") - 1);
            index += sizeof("%.*s ") - 1;
        }
    }
    string[index] = '\n';
    string[index+1] = 0;
    return index + 2;
}
int colum_query_info_set(colum_query_info* colum_indexes, vector *colum_names, table* t){
    int colum_indexes_index = 0;
    for (int i = 0; i < colum_names->size; i++) {
        char* colum_name = vector_at(colum_names, i);
        table_colum* tc;
        int index = table_find_colum(t, colum_name, &tc);
        if (index == -1) {
            printf("could not find colum name = %s in table %s\n", colum_name, t->name);
            free(colum_indexes);
            return -1;
        }
        colum_indexes[colum_indexes_index].data_size = tc->data_size;
        colum_indexes[colum_indexes_index].dataType = tc->dataType;
        colum_indexes[colum_indexes_index].offset = tc->offset;
        colum_indexes[colum_indexes_index].is_static = (t->colum_dynamic_index > index);
        colum_indexes_index++;
    }
}
int select_query_table(vector *colum_names, table* t){
    colum_query_info* colum_indexes = calloc(colum_names->size, sizeof(colum_query_info));
    colum_query_info_set(colum_indexes, colum_names, t);
    for (int i = 0; i < t->row_data.size; i++) {
        char* row = vector_at(&(t->row_data), i);
        for (int j = 0; j < colum_names->size; j++) {
            if (colum_indexes[j].dataType == INT_TYPE) {
                printf("%d ", *((int*)(row + colum_indexes[j].offset)));
            }else if (colum_indexes[j].is_static){
                printf("%.*s ", colum_indexes[j].data_size, (char*)(row + colum_indexes[j].offset));
            }else{
                malloc_size* ms = (malloc_size*)(row + colum_indexes[j].offset); 
                printf("%.*s ", ms->size, (char*)(ms->data));
            }

        }
        printf("\n");
    }
    free(colum_indexes);
    return 1;
}
