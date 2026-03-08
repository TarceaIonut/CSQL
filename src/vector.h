#ifndef VECTOR_H
#define VECTOR_H

#include <stdlib.h>
#include <stdint.h>

#define VECTOR_NEW(vector, data_name) vector_new(vector, sizeof(data_name))
#define VECTOR_NEW_SIZE(vector, data_name, size) vector_new(vector, sizeof(data_name)); vector_alloc(vector, size)

typedef struct vector_{
    uint32_t size;
    uint32_t allocaded_size;
    uint32_t value_size;
    void* data;
}vector;

void* vector_at(vector *v, uint32_t index);
void vector_new(vector *v, uint32_t data_size);
void* vector_new_alloc(vector* v, uint32_t data_size, uint32_t quantity);
void* vector_alloc(vector *v, uint32_t quantity);
void* vector_realloc(vector *v, uint32_t quantity);
void vector_push(vector* v, void* value);
void vector_print(vector *v);
void vector_free(vector *v);
void vector_add_vector(vector* dest, vector* src);
void _vector_push_anything(vector* v, void* data, int size);
void vector_print_chars(vector* v);
void* vector_alloc_size(vector *v, uint32_t quantity);
void vector_push_reserve(vector* v);

#endif