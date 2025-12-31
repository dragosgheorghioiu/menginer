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
string str_cstring(const char *cstr); 

string_array str_array(string *strs, usize size, usize capacity);

string_list str_list(string_list_node *node);

string str_range(u8 *str, usize end);


// string functions
string_list str_split_list(Arena *arena, string *str, string *sep);
string str_cat(Arena *arena, string *str1, string *str2);
b32 str_cmp(string *str1, string *str2);

// string list functions
void str_list_push(Arena *arena, string_list *list, string *s);
string string_list_pop(string_list *strl);

void str_list_concat_inplace(string_list *strl1, string_list *strl2);
string str_list_join(Arena *arena, string_list *strl, string *sep);

string_array str_split_view(string *str, string *sep);

// helpers
u8 *arena_str_cp_push(Arena *arena, string *str);

#endif // STRINGS_H_
