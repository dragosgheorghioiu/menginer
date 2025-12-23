#include "strings.h"
#include <string.h>

// constructors
string str(u8 *str, usize size)
{
    return (string){.str = str, .size = size};
}

string str_cstring(u8 *cstr)
{
    u8 *curr = cstr;
    for (; *curr++;)
        ;

    // without '\0'
    usize size = (usize)(curr - cstr - 1);

    return (string){.str = cstr, .size = size};
}

string str_cstring_cp(Arena *arena, u8 *cstr)
{
    u8 *curr = cstr;
    for (; *curr++;)
        ;

    // without '\0'
    usize size = (usize)(curr - cstr - 1);

    u8 *new_str = (u8 *)(arena_push(arena, size));
    memcpy(new_str, cstr, size);

    return (string){.str = new_str, .size = size};
}

string_array str_array(string *strs, usize size, usize capacity)
{
    return (string_array){.capacity = capacity, .size = size, .strs = strs};
}

// string list functions
string_list str_list(string_list_node *node)
{
    if (node == nullptr)
    {
        return (string_list){.first = node, .last = node, .count = 0, .total_size = 0};
    }
    return (string_list){.first = node, .last = node, .count = 1, .total_size = node->str->size};
}
