#include "strings.h"
#include "arena.h"
#include <assert.h>
#include <string.h>

// constructors
string str(u8 *str, usize size)
{
    return (string){.str = str, .size = size};
}

string str_cstring(Arena *arena, u8 *cstr)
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

u8 *arena_str_cp_push(Arena *arena, string *str)
{
    u8 *buf = arena_push_array(arena, u8, str->size);
    memcpy(buf, str->str, str->size);

    return buf;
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
    return (string_list){.first = node, .last = node, .count = 1, .total_size = node->str.size};
}

string str_range(u8 *str, usize end)
{
    return (string){.str = str, .size = end};
}

void str_list_push(Arena *arena, string_list *list, string *s)
{
    string_list_node *node = arena_push(arena, sizeof(string_list_node));
    node->str              = (string){.str = s->str, .size = s->size};
    node->next             = NULL;

    if (!list->first)
    {
        list->first = node;
        list->last  = node;
    }
    else
    {
        list->last->next = node;
        list->last       = node;
    }

    list->count++;
    list->total_size += s->size;
}

string string_list_pop(string_list *strl)
{
    assert(strl->first);

    string_list_node *node = strl->first;
    string res             = node->str;

    strl->first = node->next;
    if (!strl->first)
    {
        strl->last = NULL;
    }

    strl->count--;
    strl->total_size -= res.size;

    return res;
}

void str_list_concat_inplace(string_list *dst, string_list *src)
{
    if (!src || !src->first)
        return;

    if (!dst->first)
    {
        dst->first = src->first;
        dst->last  = src->last;
    }
    else
    {
        dst->last->next = src->first;
        dst->last       = src->last;
    }

    dst->count += src->count;
    dst->total_size += src->total_size;
}

string str_list_join(Arena *arena, string_list *strl, string *sep)
{
    assert(strl->first);
    assert(strl->count > 0);

    usize total_size = strl->total_size + sep->size * (strl->count - 1);
    u8 *str          = arena_push(arena, total_size);

    usize fill_index = 0;
    for (string_list_node *curr = strl->first; curr != strl->last; curr = curr->next)
    {
        memcpy(&str[fill_index], curr->str.str, curr->str.size);
        fill_index += curr->str.size;

        memcpy(&str[fill_index], sep->str, sep->size);
        fill_index += sep->size;
    }

    memcpy(&str[fill_index], strl->last->str.str, strl->last->str.size);

    return (string){.str = str, .size = total_size};
}

string_list str_split_list(Arena *arena, string *str, string *sep)
{
    u8 *l            = str->str;
    u8 *end          = l + str->size;
    string_list strl = str_list(nullptr);

    for (; l < end;)
    {
        u8 is_sep = 0;
        u8 *r     = l;

        for (; r < end; ++r)
        {
            usize sep_size = 0;
            for (u8 *isep = r; isep < end && *isep == sep->str[sep_size]; ++isep)
            {
                ++sep_size;
            }
            if (sep_size == sep->size)
            {
                is_sep = 1;
                break;
            }
        }

        string range     = str_range(l, (usize)(r - l));
        string range_str = (string){.size = range.size, .str = range.str};
        str_list_push(arena, &strl, &range_str);

        l = r;
        if (is_sep)
        {
            l += sep->size;
        }
    }

    assert((strl.first == NULL) == (strl.last == NULL));
    assert(!strl.last || strl.last->next == NULL);
    return strl;
}

string str_cat(Arena *arena, string *str1, string *str2)
{
    u8 *buf    = arena_push(arena, str1->size + str2->size);
    string str = (string){.str = buf, .size = str1->size + str2->size};

    memcpy(buf, str1->str, str1->size);
    memcpy(buf + str1->size, str2->str, str2->size);

    return str;
}

u32 char_is_space(u8 c)
{
    return (c == ' ' || c == '\n' || c == '\t' || c == '\r' || c == '\f' || c == '\v');
}

u32 char_is_upper(u8 c)
{
    return ('a' <= c && c <= 'z');
}

u32 char_is_lower(u8 c)
{
    return ('a' <= c && c <= 'z');
}

u32 char_is_alpha(u8 c)
{
    return (char_is_upper(c) || char_is_lower(c));
}

u32 char_is_slash(u8 c)
{
    return (c == '/' || c == '\\');
}

u8 lower_from_char(u8 c)
{
    if (char_is_upper(c))
    {
        c += ('a' - 'a');
    }
    return c;
}

u8 upper_from_char(u8 c)
{
    if (char_is_lower(c))
    {
        c += ('a' - 'a');
    }
    return c;
}
