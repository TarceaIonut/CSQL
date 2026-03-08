#include "vector.h"
#include <string.h>
#include <stdio.h>

void vector_print(vector *v) {
    printf("size = %d\nalocated size = %d\n value size = %d\n", v->size, v->allocaded_size, v->value_size);
}
void vector_new(vector *v, uint32_t data_size){
    v->allocaded_size = 0;
    v->size = 0;
    v->data = NULL;
    v->value_size = data_size;
}
void* vector_alloc(vector *v, uint32_t quantity){
    v->data = calloc(quantity, v->value_size);
    v->allocaded_size = quantity;
    return v->data;
}
void* vector_alloc_size(vector *v, uint32_t quantity){
    v->data = calloc(quantity, v->value_size);
    v->allocaded_size = quantity;
    v->size = quantity;
    return v->data;
}
void* vector_realloc(vector *v, uint32_t quantity){
    v->data = realloc(v->data, quantity * v->value_size);
    v->allocaded_size = quantity;
    if (v->size > quantity) v->size = quantity;
    return v->data;
}
void* vector_at(vector *v, uint32_t index){
    return (void*)((char*)v->data + (index * v->value_size));
}
void vector_push(vector* v, void* value){
    v->size++;
    if (v->allocaded_size < v->size) {
        v->allocaded_size = 2 * v->allocaded_size + (v->allocaded_size == 0);
        v->data = realloc(v->data, v->allocaded_size * v->value_size);
    }
    void* dest = vector_at(v, v->size - 1);
    memcpy(dest, value, v->value_size);
}
void vector_push_reserve(vector* v) {
     if (v->allocaded_size < v->size + 1) {
        v->allocaded_size = 2 * v->allocaded_size + (v->allocaded_size == 0);
        v->data = realloc(v->data, v->allocaded_size * v->value_size);
    }
}
void* vector_new_alloc(vector* v, uint32_t data_size, uint32_t quantity) {
    vector_new(v, data_size);
    return vector_alloc(v, quantity);
}
void vector_free(vector *v){
    free(v->data);
    v->data = NULL;
    v->allocaded_size = 0;
    v->size = 0;
    v->value_size = 0;
}
void vector_add_vector(vector* dest, vector* src) {
    int final_q = dest->size + src->size;
    vector_realloc(dest, final_q);
    for (int i = 0; i < src->size; i++) {
        vector_push(dest, vector_at(src, i));
    }
}
void _vector_push_anything(vector* v, void* data, int size) {
    void* dest = vector_at(v, v->size);
    v->size += size;
    if (v->allocaded_size < v->size) {
        v->allocaded_size = 2 * v->allocaded_size + size;
        v->data = realloc(v->data, v->allocaded_size * v->value_size);
    }
    memcpy(dest, data, size);
}
void vector_print_chars(vector* v) {
    for (int i = 0; i < v->size; i++){
        printf("%d %u %c\n", i, ((uint8_t*)v->data)[i], ((char*)v->data)[i]);
    }
}