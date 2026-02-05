#ifndef STRINGS_H_
#define STRINGS_H_

#include "arena.h"
#include "platform.h"

typedef struct String String;
struct String {
  u8 *str;
  u64 size;
};

typedef struct StringListNode StringListNode;
struct StringListNode {
  String str;
  StringListNode *next;
};

typedef struct StringList StringList;
struct StringList {
  StringListNode *first;
  StringListNode *last;
  usize count;
  usize total_size;
};

typedef struct StringArray StringArray;
struct StringArray {
  String *strs;
  u64 count;
};

// constructors
#define STR_LIT(s) ((String){.str = (u8 *)s, .size = sizeof(s) - 1})
#define STR_FMT(s) (i32) s.size, s.str
internal inline String str_from_cstr(const char *cstr);
internal char *str_to_cstr(Arena *arena, String str);
internal String str_cp(Arena *arena, String str);

internal StringArray str_array(String *strs, usize size, usize capacity);

internal StringList str_list(StringListNode *node);

internal String str_range(u8 *str, usize end);

// string functions
internal StringList str_split_list(Arena *arena, String *str, String *sep);
internal StringList str_split_list_words(Arena *arena, String *str);
internal String str_cat(Arena *arena, String *str1, String *str2);
internal b32 str_eq(String str1, String str2);
internal i32 str_cmp(String str1, String str2);
internal i32 str_to_i32(String s);
internal f32 str_to_f32(String s);

// char functions
internal u32 char_is_space(u8 c);
internal u32 char_is_upper(u8 c);
internal u32 char_is_lower(u8 c);
internal u32 char_is_alpha(u8 c);
internal u32 char_is_slash(u8 c);
internal u8 lower_from_char(u8 c);
internal u8 upper_from_char(u8 c);

// string list functions
internal void str_list_push(Arena *arena, StringList *list, String s);
internal String StringList_pop(StringList *strl);

internal void str_list_concat_inplace(StringList *strl1, StringList *strl2);
internal String str_list_join(Arena *arena, StringList *strl, String sep);

internal StringArray str_split_view(String str, String sep);
internal StringArray str_split_array_words(Arena *arena, String str,
                                           u32 (*split_condition)(u8));
#define str_split_array_words_ws(arena, str)                                   \
  str_split_array_words((arena), (str), (NULL));

internal String str_array_join(Arena *arena, StringArray *stra, String sep);

internal u64 str_gen_hash_with_seed(u64 seed, String string);
internal u64 str_gen_hash(String string);

#endif // STRINGS_H_
