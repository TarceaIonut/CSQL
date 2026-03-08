#include "run_script.h"
#include <stdio.h>
#include "vector.h"
#include "database.h"
#include <stdint.h>
#include <dirent.h>
#include "basic_file_io.h"
#include <string.h>

#define many(f) while(f)
#define consume_white_chars(buffer, nr_buffer); many(consume_white_char(buffer, nr_buffer)){}
#define CONSUME_STR(buffer, string, nr_buffer) consume_string(buffer, string, sizeof(string) - 1, nr_buffer)

#define DEBUG_PARCER_ENTRY 1

database current_db;
int current_db_loaded;

int debug_flags;

void print_until_newline(const char *str) {
    const char *newline = strchr(str, '\n');
    int len = newline ? (int)(newline - str) : (int)strlen(str);
    printf("%.*s", len, str);
}
int consume_white_char(char* buffer, int* nr_buffer) {
    int b = (' ' == buffer[*nr_buffer] | '\n' == buffer[*nr_buffer]);
    *nr_buffer += b;
    return b;
}
int consume_char(char* buffer, char c, int *nr_buffer) {
    int b = (c == buffer[*nr_buffer]);
    *nr_buffer += b;
    return b;
}
int consume_string(char* buffer, char* string, int len, int *nr_buffer) {
    int b = (strncmp(buffer + *nr_buffer, string, len) == 0);
    *nr_buffer += len * b;
    return b;
}
char* get_string(char* buffer, char end_char, int *nr_buffer) {
    int get_lenght = *nr_buffer;
    while ((buffer[get_lenght] != 0) & (buffer[get_lenght] != ' ') & (buffer[get_lenght] != end_char) & (buffer[get_lenght] != ';')
  & (buffer[get_lenght] != '(') & (buffer[get_lenght] != ')')) {
        get_lenght++;
    }
    if (get_lenght == *nr_buffer) {
        return NULL;
    }
    char* new_string = malloc(get_lenght - *nr_buffer + 1);
    memcpy(new_string, buffer + *nr_buffer, get_lenght - *nr_buffer);
    new_string[get_lenght - *nr_buffer] = 0;
    *nr_buffer = get_lenght;
    return new_string;
}
char* get_string_alfanum(char* buffer, int *nr_buffer) {
    int get_lenght = *nr_buffer;
    while ((buffer[get_lenght] == '_') || ((buffer[get_lenght] >= '0') & (buffer[get_lenght] <= '9')) 
    || ((buffer[get_lenght] >= 'a') & (buffer[get_lenght] <= 'z'))) {
        get_lenght++;
    }
    if (get_lenght == *nr_buffer) {
        return NULL;
    }
    char* new_string = malloc(get_lenght - *nr_buffer + 1);
    memcpy(new_string, buffer + *nr_buffer, get_lenght - *nr_buffer);
    new_string[get_lenght - *nr_buffer] = 0;
    *nr_buffer = get_lenght;
    return new_string;
}
int get_string_reference_alfanum(char* buffer, int *nr_buffer, char string[256]) {
    int get_lenght = *nr_buffer;
    while ((buffer[get_lenght] == '_') || ((buffer[get_lenght] >= '0') & (buffer[get_lenght] <= '9')) 
    || ((buffer[get_lenght] >= 'a') & (buffer[get_lenght] <= 'z'))) {
        get_lenght++;
    }
    if (get_lenght == *nr_buffer) {
        return 0;
    }
    memcpy(string, buffer + *nr_buffer, get_lenght - *nr_buffer);
    string[get_lenght - *nr_buffer] = 0;
    *nr_buffer = get_lenght;
    return 1;
}
int get_string_reference(char* buffer, char end_char, int *nr_buffer, char string[256]) {
    int get_lenght = *nr_buffer;
    while ((buffer[get_lenght] != 0) & (buffer[get_lenght] != ' ') & (buffer[get_lenght] != end_char) & (buffer[get_lenght] != ';')) {
        get_lenght++;
    }
    if (get_lenght == *nr_buffer) {
        return 0;
    }
    memcpy(string, buffer + *nr_buffer, get_lenght - *nr_buffer);
    string[get_lenght - *nr_buffer] = 0;
    *nr_buffer = get_lenght;
    return 1;
}
int create_database_parcer(char* buffer, int *nr_buffer) {
    if (!consume_string(buffer, "database", sizeof("database") - 1, nr_buffer)) {
        return 0;
    }
    consume_white_chars(buffer, nr_buffer);

    char* database_name = get_string(buffer, ' ', nr_buffer);
    if (database_name == NULL) {
        printf("expected string at %s\n", buffer + *nr_buffer);
        free(database_name);
        return -1;
    }
    consume_white_chars(buffer, nr_buffer);
    if (!consume_char(buffer, ';', nr_buffer)) {
        printf("expected char ';', at %s\n", buffer + *nr_buffer);
        free(database_name);
        return -1;
    }
    create_database(database_name);
    return 1;
}
int table_colum_parcer(char* buffer, int *nr_buffer, char** new_colum_name, char* new_colum_type){
    consume_white_chars(buffer, nr_buffer);
    *new_colum_name = get_string_alfanum(buffer, nr_buffer);
    if (!*new_colum_name){
        printf("could not read colum name at %s\n", buffer + *nr_buffer);
        return -1;
    }
    consume_white_chars(buffer, nr_buffer);
    int b = get_string_reference_alfanum(buffer, nr_buffer, new_colum_type);
    if (!b){
        printf("could not read colum type at %s\n", buffer + *nr_buffer);
        return -1;
    }
    consume_white_chars(buffer, nr_buffer);
    consume_char(buffer, ',', nr_buffer);
    consume_white_chars(buffer, nr_buffer);
    return 1;
}
int get_value_string_parce(char* buffer, int *nr_buffer) {
    int string_size = 0;
    if (buffer[*nr_buffer] != '\"'){
        printf("expected string: \" \""); print_until_newline(buffer + *nr_buffer); printf("\n");
        return -1;
    }
    (*nr_buffer)++;
    while ((buffer[*nr_buffer] != 0) & (buffer[*nr_buffer] != '\"')) {
        (*nr_buffer)++;
        string_size++;
    }
    if (buffer[*nr_buffer] == '\"'){
        (*nr_buffer)++;
        return string_size;
    }
    printf("expected string: \" \""); print_until_newline(buffer + *nr_buffer); printf("\n");
    return -1;
}
int get_value_int_parce(char* buffer, int* nr_buffer, int *result) {
    *result = 0;
    int index = 0;
    int neg = consume_char(buffer, '-', nr_buffer);
    while (buffer[*nr_buffer] >= '0' & buffer[*nr_buffer] <= '9' | buffer[*nr_buffer] == '-') {
        *result = *result * 10 + buffer[*nr_buffer] - '0';
        (*nr_buffer)++;
        index++;
    }
    if (neg) *result = -(*result);
    return index;
}
int insert_query_table(vector *colum_names, table* t, char* buffer, int *nr_buffer) {
    //printf("insert_query_table\n");
    colum_query_info* colum_indexes = calloc(colum_names->size, sizeof(colum_query_info));
    colum_query_info_set(colum_indexes, colum_names, t);
    printf("insert_query_table nr_columns = %d, nr_rows = %d\n", colum_names->size, t->row_data.size);
    int done_flag = 0;
    while(1){
        vector_push_reserve(&(t->row_data));
        char* data_pointer = vector_at(&(t->row_data), t->row_data.size);
        //vector_print(&(t->row_data));
        for (int i = 0; i < colum_names->size; i++){
            if (colum_indexes[i].dataType == INT_TYPE) {
                int result;
                int get_value = get_value_int_parce(buffer, nr_buffer, &result);
                //printf("get_value = %d, result = %d, offset = %d\n", get_value, result, colum_indexes[i].offset);
                if (get_value){
                    memcpy((data_pointer + colum_indexes[i].offset), &result, sizeof(int));
                }else{
                    printf("expected number at:");print_until_newline(buffer + *nr_buffer); printf("\n");
                    return -1;
                }
                consume_white_chars(buffer, nr_buffer);
                if (!consume_char(buffer, ',', nr_buffer)){
                    if (i == colum_names->size - 1){
                        done_flag = 1;
                        break;
                    }
                    printf("to many numbers at "); print_until_newline(buffer + *nr_buffer); printf("\n");
                    printf("must be a multiple of %d\n", colum_names->size);
                    return -1;
                }
                consume_white_chars(buffer, nr_buffer);
            }else{
                int string_lenght = get_value_string_parce(buffer, nr_buffer);
                if (string_lenght == 0){
                    printf("expected string at:");print_until_newline(buffer + *nr_buffer); printf("\n");
                    return -1;
                }
                if (colum_indexes[i].is_static){
                    memcpy((data_pointer + colum_indexes[i].offset), buffer + *nr_buffer - string_lenght - 1, string_lenght);
                }else{
                    malloc_size *ms = (malloc_size*)(data_pointer + colum_indexes[i].offset);
                    ms->data = malloc(string_lenght);
                    memcpy(ms->data, buffer + *nr_buffer - string_lenght - 1, string_lenght);
                    ms->size = string_lenght;
                }
                consume_white_chars(buffer, nr_buffer);
                if (!consume_char(buffer, ',', nr_buffer)){
                    if (i == colum_names->size - 1){
                        done_flag = 1;
                        break;
                    }
                    printf("to many numbers at "); print_until_newline(buffer + *nr_buffer); printf("\n");
                    printf("must be a multiple of %d\n", colum_names->size);
                    return -1;
                }
                consume_white_chars(buffer, nr_buffer);
            }
        }
        t->row_data.size++;
        if (done_flag) break;
    }
    return 1;
}
int table_colums_from_types(vector *static_collums, vector *dynamic_colums, char* name, char* type) {
    table_colum tc;
    tc.name = name;
    if (strcmp(type, "int") == 0) {
        tc.data_size = 4;
        tc.dataType = INT_TYPE;
        vector_push(static_collums, &tc);
    }else if (strncmp(type, "char_", sizeof("char_") - 1) == 0) {
        int array_lenght = 0;
        int x = 5;
        
        int index = get_value_int_parce(type, &x, &array_lenght);
        //printf("index = %d, array_lenght = %d\n", index, array_lenght);
        if (0 >= array_lenght || index == 0){
            printf("expected array size at %s: EX char_100\n", type);
            return -1;
        }
        tc.data_size = array_lenght;
        tc.dataType = STRING;
        vector_push(static_collums, &tc);
    }else if (strncmp(type, "string", 6) == 0) {
        tc.data_size = -1;
        tc.dataType = STRING;
        vector_push(dynamic_colums, &tc);
    }
    else{
        printf("IDK what this type is: %s\n", type);
        return -1;
    }
    return 1;
}
int table_from_static_dynamic_vec(table *t, vector *static_colums, vector *dynamic_colums) {
    uint32_t current_offset = 0;
    for (int i = 0; i < static_colums->size; i++) {
        table_colum *tc = (table_colum*)vector_at(static_colums, i);
        tc->offset = current_offset;
        current_offset += tc->data_size;
    }
    t->colum_dynamic_index = static_colums->size;
    for (int i = 0; i < dynamic_colums->size; i++) {
        table_colum *tc = (table_colum*)vector_at(dynamic_colums, i);
        tc->offset = current_offset;
        current_offset += sizeof(malloc_size);
        tc->data_size = sizeof(malloc_size);
    }
    vector_add_vector(static_colums, dynamic_colums);
    vector_new(&(t->row_data), current_offset);
    t->colums = *static_colums;
    return 1;
}
int create_table_parcer(char* buffer, int *nr_buffer) {
    if (!current_db_loaded) {
        printf("current database not set\n");
        return -1;
    }
    if (!consume_string(buffer, "table", sizeof("table") - 1, nr_buffer)) {
        return 0;
    }
    consume_white_chars(buffer, nr_buffer);
    char* table_name = get_string(buffer, ' ', nr_buffer);
    if (table_name == NULL) {
        printf("table name expected at %s\n", buffer + *nr_buffer);
        return -1;
    }
    if (database_has_table_name(&current_db, table_name)) {
        printf("table %s allready exists in database = %s\n", table_name, current_db.name);
        free(table_name);
        return -1;
    }
    consume_white_chars(buffer, nr_buffer);
    if (!consume_char(buffer, '(', nr_buffer)) {
        printf("expected char (, got %s", buffer + *nr_buffer);
        return -1;
    }
    char *new_colum_name;
    vector colums, dynamic_colums;
    VECTOR_NEW(&colums, table_colum);
    VECTOR_NEW(&dynamic_colums, table_colum);
    table t;
    strcpy(t.name, table_name);
    while (1) {
        char new_colum_type[256];
        consume_white_chars(buffer, nr_buffer);
        if (consume_char(buffer, ')', nr_buffer)) {
            consume_white_chars(buffer, nr_buffer);
            if (!consume_char(buffer, ';', nr_buffer)) {
                printf("expected char ';', at %s\n", buffer + *nr_buffer);
                vector_free(&colums);
                vector_free(&dynamic_colums);
                free(table_name);
                return -1;
            }
            break;
        }
        int b = table_colum_parcer(buffer, nr_buffer, &new_colum_name, new_colum_type);
        if (b == 1){
            if (table_colums_from_types(&colums, &dynamic_colums, new_colum_name, new_colum_type) == -1){
                vector_free(&colums);
                vector_free(&dynamic_colums);
                free(table_name);
                return -1;
            }
        }else{
            printf("expected table colum at %s\n", buffer + *nr_buffer);
            vector_free(&colums);
            vector_free(&dynamic_colums);
            free(table_name);
            return -1;
        }
    }
    table_from_static_dynamic_vec(&t, &colums, &dynamic_colums);
    vector_free(&dynamic_colums);
    create_tablebase(&t, current_db.name);
    vector_push(&(current_db.tables), &t);
    free(table_name);
    return 1;
}
int get_int(char* buffer, int *buff_poz) {
    int x = *(int*)(buffer + *buff_poz);
    *buff_poz += sizeof(int);
    return x;
}
int create_parcer(char* buffer, int *nr_buffer) {
    int b = consume_string(buffer, "create", sizeof("create") - 1, nr_buffer);
    if (b) {
        consume_white_chars(buffer, nr_buffer);
        b = create_database_parcer(buffer, nr_buffer);
        if (b) return b; 
        b = create_table_parcer(buffer, nr_buffer);
        if (b) return b; 
        printf("could not parse string %s\n", buffer + *nr_buffer);
        return -1;
    }
    return b;
}
int goto_database_parcer(char* buffer, int *nr_buffer) {
    int b = consume_string(buffer, "goto", 4, nr_buffer);
    if (!b) return 0;
    consume_white_chars(buffer, nr_buffer);
    b = CONSUME_STR(buffer, "database", nr_buffer);
    if (!b) return 0;
    consume_white_chars(buffer, nr_buffer);
    char* database_name = get_string(buffer, ' ', nr_buffer);
    if (database_name == NULL){
        printf("expected database name %s\n", buffer + *nr_buffer);
        return 0;
    }
    consume_white_chars(buffer, nr_buffer);
    if (!consume_char(buffer, ';', nr_buffer)) {
        printf("char ';' expected at %s\n", buffer + *nr_buffer);
        return -1;
    }
    int read_database_r = 1;
    if (!current_db_loaded){
        read_database_r = read_database(&current_db, database_name);
    }else if (strcmp(current_db.name, database_name) != 0){
        database_free(&current_db);
        read_database_r = read_database(&current_db, database_name);
    }
    current_db_loaded = 1;
    printf("goto database_name = %s read result = %d\n", database_name, read_database_r);
    free(database_name);
    return read_database_r;
}
int debug_parcer(char* buffer, int *nr_buffer) {
    if (CONSUME_STR(buffer, "--" ,nr_buffer) == 0) {
        return 0;
    }
    if (CONSUME_STR(buffer, "printCDB" ,nr_buffer)){
        int debug = consume_char(buffer, 'D', nr_buffer);
        if (current_db_loaded){
            database_print(&current_db, debug);
        }
        else{
            printf("no database is currently loaded: You can do so with <goto database test;>\n");
            return -1;
        }
    }else{
        printf("IDK what this means:");
        print_until_newline(buffer + *nr_buffer);
        return -1;
    }
    return 1;
}
int drop_parcer(char* buffer, int *nr_buffer) {
    if (CONSUME_STR(buffer, "drop" ,nr_buffer) == 0) {
        return 0;
    }
    consume_white_chars(buffer, nr_buffer);
    int if_exists = 0;
    if (CONSUME_STR(buffer, "database" ,nr_buffer)) {
        consume_white_chars(buffer, nr_buffer);
        if (CONSUME_STR(buffer, "if" ,nr_buffer)){
            if_exists = 1;
            consume_white_chars(buffer, nr_buffer);
        }
        char path[260] = "DB"PATH_SEPARATOR; 
        get_string_reference(buffer, ';', nr_buffer, path + sizeof("DB"PATH_SEPARATOR) - 1);
        if (!delete_file(path, 1) && !if_exists){
            printf("could not delete file = %s\n", path);
            return -1;
        }
        consume_white_chars(buffer, nr_buffer);
        consume_char(buffer, ';', nr_buffer);
        return 1;
    }else if (CONSUME_STR(buffer, "table" ,nr_buffer)){
        consume_white_chars(buffer, nr_buffer);
        if (CONSUME_STR(buffer, "if" ,nr_buffer)){
            if_exists = 1;
            consume_white_chars(buffer, nr_buffer);
        }
        char path[300];
        if (!current_db_loaded){
            printf("no database is currently loaded: You can do so with <goto database test;>\n");
            return -1;
        }
        sprintf(path, "DB"PATH_SEPARATOR"%s"PATH_SEPARATOR, current_db.name);
        get_string_reference(buffer, ';', nr_buffer, path + strlen(path));
        if (!delete_file(path, 1) && !if_exists){
            printf("could not delete file = %s\n", path);
            return -1;
        }
        consume_white_chars(buffer, nr_buffer);
        consume_char(buffer, ';', nr_buffer);
        return 1;
    }
    else{
        printf("IDK what this means:");
        print_until_newline(buffer + *nr_buffer);
        return -1;
    }
    return 1;
}
int get_strings_in_vector(vector* v, char* buffer, int* nr_buffer) {
    vector_new_alloc(v, 256, 4);
    char ch[256];
    while (1){
        get_string_reference_alfanum(buffer, nr_buffer, ch);
        if (ch[0] == 0) break;
        vector_push(v, ch);
        consume_white_chars(buffer, nr_buffer);
        if (!consume_char(buffer, ',', nr_buffer)) break;
        consume_white_chars(buffer, nr_buffer);
    }
    return v->size;
}
int select_query_parcer(char* buffer, int* nr_buffer){
    vector all_colum_names;
    if (get_strings_in_vector(&all_colum_names, buffer, nr_buffer) == 0){
        printf("expected a list of colum names:"); print_until_newline(buffer + *nr_buffer); printf("\n");
        return -1;
    }
    if (!current_db_loaded) {
        printf("current database not set\n");
        return -1;
    }
    if (!CONSUME_STR(buffer, "from" ,nr_buffer)){
        printf("expected from at:"); print_until_newline(buffer + *nr_buffer); printf("\n");
        return -1;
    }
    consume_white_chars(buffer, nr_buffer);
    char table_name[256] = "";
    get_string_reference_alfanum(buffer, nr_buffer, table_name);
    if (table_name[0] == 0){
        printf("expected table name at:"); print_until_newline(buffer + *nr_buffer); printf("\n");
        return -1;
    }
    
    table* t;
    if (database_find_table(&current_db, table_name, &t) == -1) {
        printf("could not find table %s in database %s\n", table_name, current_db.name);
        return -1;
    }
    select_query_table(&all_colum_names, t);
    vector_free(&all_colum_names);
    return 1;
}
int update_query_parcer(char* buffer, int* nr_buffer){

}
int insert_query_parcer(char* buffer, int* nr_buffer){
    if (!current_db_loaded) {
        printf("current database not set\n");
        return -1;
    }
    if (!CONSUME_STR(buffer, "into" ,nr_buffer)){
        printf("expected into at:"); print_until_newline(buffer + *nr_buffer); printf("\n");
        return -1;
    }
    consume_white_chars(buffer, nr_buffer);
    char table_name[256] = "";
    get_string_reference(buffer, ';', nr_buffer, table_name);
    if (table_name[0] == 0){
        printf("expected table name at:"); print_until_newline(buffer + *nr_buffer); printf("\n");
        return -1;
    }
    table* t;
    if (database_find_table(&current_db, table_name, &t) == -1) {
        printf("could not find table %s in database %s\n", table_name, current_db.name);
        return -1;
    }
    vector all_colum_names;
    consume_white_chars(buffer, nr_buffer);
    if (get_strings_in_vector(&all_colum_names, buffer, nr_buffer) == 0){
        printf("expected a list of colum names:"); print_until_newline(buffer + *nr_buffer); printf("\n");
        return -1;
    }
    consume_white_chars(buffer, nr_buffer);
    if (!CONSUME_STR(buffer, "values" ,nr_buffer)){
        printf("expected values at:"); print_until_newline(buffer + *nr_buffer); printf("\n");
        return -1;
    }
    consume_white_chars(buffer, nr_buffer);
    int insert = insert_query_table(&all_colum_names, t, buffer, nr_buffer);
    vector_free(&all_colum_names);
    if (insert == 1){
        return create_tablebase(t, current_db.name);
    }
    return insert;
}
int delete_query_parcer(char* buffer, int* nr_buffer){

}
int query_parcer(char* buffer, int *nr_buffer) {
    if (CONSUME_STR(buffer, "select" ,nr_buffer)){
        consume_white_chars(buffer, nr_buffer);
        return select_query_parcer(buffer, nr_buffer);
    }
    if (CONSUME_STR(buffer, "update" ,nr_buffer)){
        consume_white_chars(buffer, nr_buffer);
        return update_query_parcer(buffer, nr_buffer);
    }
    if (CONSUME_STR(buffer, "insert" ,nr_buffer)){
        consume_white_chars(buffer, nr_buffer);
        return insert_query_parcer(buffer, nr_buffer);
    }
    if (CONSUME_STR(buffer, "delete" ,nr_buffer)){
        consume_white_chars(buffer, nr_buffer);
        return delete_query_parcer(buffer, nr_buffer);
    }
    return 0;
}
int run_script(char* script_buffer, int size){
    printf("sizeof(malloc_size) = %d\n", sizeof(malloc_size));
    int nr_buffer = 0;
    printf("script = \n%s\n", script_buffer);
    int b = 1;
    while((b == 1) && (nr_buffer < size) && (script_buffer[nr_buffer] != 0)){
        consume_white_chars(script_buffer, &nr_buffer);
        b = create_parcer(script_buffer, &nr_buffer);
        if (b == 1) continue; else if (b == -1) return b;
        consume_white_chars(script_buffer, &nr_buffer);
        b = goto_database_parcer(script_buffer, &nr_buffer);
        if (b == 1) continue; else if (b == -1) return b;
        consume_white_chars(script_buffer, &nr_buffer);
        b = debug_parcer(script_buffer, &nr_buffer);
        if (b == 1) continue; else if (b == -1) return b;
        consume_white_chars(script_buffer, &nr_buffer);
        b = drop_parcer(script_buffer, &nr_buffer);
        if (b == 1) continue; else if (b == -1) return b;
        consume_white_chars(script_buffer, &nr_buffer);
        b = query_parcer(script_buffer, &nr_buffer);
        if (b == 0){
            if ((nr_buffer >= size) | (script_buffer[nr_buffer] == 0)) {
                break;
            }
            printf("nr_buffer = %d, size = %d\n", nr_buffer, size);
            printf("unknown lines = %s", script_buffer + nr_buffer);
            return -1;
        }else if (b == -1){
            return b;
        }
    }
    return b;
}