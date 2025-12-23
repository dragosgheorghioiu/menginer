#ifndef STRINGS_H_
#define STRINGS_H_

#include "platform.h"
#include "arena.h"

typedef struct string
{
    u8 *str;
    usize size;
} string;

typedef struct string_list_node
{
    string *str;
    struct string_list_node *next;
} string_list_node;

typedef struct string_list
{
    string_list_node *first;
    string_list_node *last;
    usize count;
    usize total_size;
} string_list;

typedef struct string_array
{
    string *strs;
    usize size;
    usize capacity;
} string_array;

// constructors
string str(u8 *str, usize size);
string str_cstring(u8 *cstr);
string str_cstring_cp(Arena *arena, u8 *cstr);

string_array str_array(string *strs, usize size, usize capacity);

string_list str_list(string_list_node *node);

// string list functions
string string_list_push(string_list str_list);
string string_list_pop(string_list str_list);
string string_list_push_left(string_list str_list);
string string_list_pop_right(string_list str_list);

string string_array_join(string_array str_arr);
string_array string_split(string str);

#endif // STRINGS_H_
