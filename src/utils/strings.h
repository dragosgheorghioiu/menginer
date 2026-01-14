#ifndef STRINGS_H_
#define STRINGS_H_

#include "arena.h"
#include "platform.h"

typedef struct string string;
struct string {
  u8 *str;
  usize size;
};

typedef struct string_list_node string_list_node;
struct string_list_node {
  string str;
  string_list_node *next;
};

typedef struct string_list string_list;
struct string_list {
  string_list_node *first;
  string_list_node *last;
  usize count;
  usize total_size;
};

typedef struct string_array string_array;
struct string_array {
  string *strs;
  usize size;
  usize capacity;
};

// constructors
#define STR_LIT(s) ((string){.str = (u8 *)s, .size = sizeof(s) - 1})
#define STR_FMT(s) (i32) s.size, s.str
internal inline string str_cstr_to_str(const char *cstr); 
internal char* str_str_to_cstr(Arena *arena, string str); 

internal string_array str_array(string *strs, usize size, usize capacity);

internal string_list str_list(string_list_node *node);

internal string str_range(u8 *str, usize end);


// string functions
internal string_list str_split_list(Arena *arena, string *str, string *sep);
internal string str_cat(Arena *arena, string *str1, string *str2);
internal b32 str_cmp(string *str1, string *str2);

// string list functions
internal void str_list_push(Arena *arena, string_list *list, string *s);
internal string string_list_pop(string_list *strl);

internal void str_list_concat_inplace(string_list *strl1, string_list *strl2);
internal string str_list_join(Arena *arena, string_list *strl, string *sep);

internal string_array str_split_view(string *str, string *sep);

// helpers
internal u8 *arena_str_cp_push(Arena *arena, string *str);

#endif // STRINGS_H_
