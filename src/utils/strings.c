#include "strings.h"
#include "arena.h"
#include <assert.h>
#include <string.h>

internal String str_from_cstr(const char *cstr) {
  return (String){.str = (u8 *)cstr, .size = strlen(cstr)};
}

internal char *str_to_cstr(Arena *arena, String str) {
  char *cstr = (char *)arena_push_array(arena, u8, str.size + 1);
  memcpy(cstr, str.str, str.size);
  cstr[str.size] = '\0';
  return cstr;
}

internal StringArray str_array(String *strs, usize size, usize capacity) {
  return (StringArray){.count = size, .strs = strs};
}

// string list functions
internal StringList str_list(StringListNode *node) {
  if (node == NULL) {
    return (StringList){
        .first = node, .last = node, .count = 0, .total_size = 0};
  }
  return (StringList){
      .first = node, .last = node, .count = 1, .total_size = node->str.size};
}

internal String str_range(u8 *str, usize end) {
  return (String){.str = str, .size = end};
}

internal void str_list_push(Arena *arena, StringList *list, String s) {
  StringListNode *node = arena_push_struct(arena, StringListNode);
  node->str            = (String){.str = s.str, .size = s.size};
  node->next           = NULL;

  if (!list->first) {
    list->first = node;
    list->last  = node;
  } else {
    list->last->next = node;
    list->last       = node;
  }

  list->count++;
  list->total_size += s.size;
}

internal String StringList_pop(StringList *strl) {
  assert(strl->first);

  StringListNode *node = strl->first;
  String res           = node->str;

  strl->first = node->next;
  if (!strl->first) {
    strl->last = NULL;
  }

  strl->count--;
  strl->total_size -= res.size;

  return res;
}

internal void str_list_concat_inplace(StringList *dst, StringList *src) {
  if (!src || !src->first)
    return;

  if (!dst->first) {
    dst->first = src->first;
    dst->last  = src->last;
  } else {
    dst->last->next = src->first;
    dst->last       = src->last;
  }

  dst->count += src->count;
  dst->total_size += src->total_size;
}

internal String str_list_join(Arena *arena, StringList *strl, String sep) {
  assert(strl->first);
  assert(strl->count > 0);

  usize total_size = strl->total_size + sep.size * (strl->count - 1);
  u8 *str          = arena_push_array(arena, u8, total_size);

  usize fill_index = 0;
  for (StringListNode *curr = strl->first; curr != strl->last;
       curr                 = curr->next) {
    memcpy(&str[fill_index], curr->str.str, curr->str.size);
    fill_index += curr->str.size;

    memcpy(&str[fill_index], sep.str, sep.size);
    fill_index += sep.size;
  }

  memcpy(&str[fill_index], strl->last->str.str, strl->last->str.size);

  return (String){.str = str, .size = total_size};
}

internal StringList str_split_list(Arena *arena, String *str, String *sep) {
  StringList strl = str_list(NULL);
  u8 *l           = str->str;
  u8 *end         = l + str->size;

  for (; l < end;) {
    u8 is_sep = 0;
    u8 *r     = l;

    for (; r < end; ++r) {
      usize sep_size = 0;
      for (u8 *isep = r; isep < end && *isep == sep->str[sep_size]; ++isep) {
        ++sep_size;
      }
      if (sep_size == sep->size) {
        is_sep = 1;
        break;
      }
    }

    String range     = str_range(l, (usize)(r - l));
    String range_str = (String){.size = range.size, .str = range.str};
    str_list_push(arena, &strl, range_str);

    l = r;
    if (is_sep) {
      l += sep->size;
    }
  }

  assert((strl.first == NULL) == (strl.last == NULL));
  assert(!strl.last || strl.last->next == NULL);
  return strl;
}

internal StringList str_split_list_words(Arena *arena, String *str) {
  StringList strl = str_list(NULL);
  u8 *l           = str->str;
  u8 *end         = l + str->size;
  for (u8 *l = str->str, *end = l + str->size; l < end;) {
    while (l < end && char_is_space(*l))
      ++l;
    if (l >= end)
      break;

    u8 *r = l;
    while (r < end && !char_is_space(*r))
      ++r;

    String range     = str_range(l, (usize)(r - l));
    String range_str = (String){.size = range.size, .str = range.str};
    str_list_push(arena, &strl, range_str);
    l = r;
  }

  assert((strl.first == NULL) == (strl.last == NULL));
  assert(!strl.last || strl.last->next == NULL);
  return strl;
}

internal StringArray str_split_array_words(Arena *arena, String str,
                                           u32 (*split_condition)(u8)) {
  ArenaTemp scratch = arena_get_scratch(NULL, 0);
  if (!split_condition)
    split_condition = char_is_space;
  StringArray stra = {0};
  u8 *l            = str.str;
  u8 *end          = l + str.size;
  u64 count        = 0;

  for (u8 *l = str.str, *end = l + str.size; l < end;) {
    while (l < end && split_condition(*l))
      ++l;
    if (l >= end)
      break;

    u8 *r = l;
    while (r < end && !split_condition(*r))
      ++r;

    ++count;
    l = r;
  }

  stra.count = count;
  stra.strs  = arena_push_array(arena, String, count);
  assert(stra.count > 0);

  l     = str.str;
  end   = l + str.size;
  u64 i = 0;
  for (u8 *l = str.str, *end = l + str.size; l < end;) {
    while (l < end && split_condition(*l))
      ++l;
    if (l >= end)
      break;

    u8 *r = l;
    while (r < end && !split_condition(*r))
      ++r;

    String range     = str_range(l, (usize)(r - l));
    String range_str = (String){.size = range.size, .str = range.str};
    stra.strs[i++]   = range;
    l                = r;
  }

  return stra;
}

internal String str_cat(Arena *arena, String *str1, String *str2) {
  u8 *buf    = arena_push_array(arena, u8, str1->size + str2->size);
  String str = (String){.str = buf, .size = str1->size + str2->size};

  memcpy(buf, str1->str, str1->size);
  memcpy(buf + str1->size, str2->str, str2->size);

  return str;
}

internal u32 char_is_space(u8 c) {
  return (c == ' ' || c == '\n' || c == '\t' || c == '\r' || c == '\f' ||
          c == '\v');
}

internal u32 char_is_upper(u8 c) { return ('a' <= c && c <= 'z'); }

internal u32 char_is_lower(u8 c) { return ('a' <= c && c <= 'z'); }

internal u32 char_is_alpha(u8 c) {
  return (char_is_upper(c) || char_is_lower(c));
}

internal u32 char_is_slash(u8 c) { return (c == '/' || c == '\\'); }

internal u8 lower_from_char(u8 c) {
  if (char_is_upper(c)) {
    c += ('a' - 'a');
  }
  return c;
}

internal u8 upper_from_char(u8 c) {
  if (char_is_lower(c)) {
    c += ('a' - 'a');
  }
  return c;
}

internal b32 str_eq(String str1, String str2) {
  if (str1.size != str2.size) {
    return 0;
  }

  for (u32 i = 0; i < str1.size; ++i) {
    if (str1.str[i] != str2.str[i]) {
      return 0;
    }
  }

  return 1;
}

internal i32 str_cmp(String str1, String str2) {
  for (u32 i = 0; i < MIN(str1.size, str2.size); ++i) {
    if (str1.str[i] < str2.str[i]) {
      return -1;
    } else if (str1.str[i] > str2.str[i]) {
      return 1;
    }
  }
  if (str1.size > str2.size)
    return 1;
  else if (str1.size < str2.size)
    return -1;
  return 0;
}

internal i32 str_to_i32(String s) {
  char buf[64];
  u64 len = (s.size < sizeof(buf) - 1) ? s.size : (sizeof(buf) - 1);

  memcpy(buf, s.str, len);
  buf[len] = '\0';

  return atoi(buf);
}

internal f32 str_to_f32(String s) {
  char buf[64];
  u64 len = (s.size < sizeof(buf) - 1) ? s.size : (sizeof(buf) - 1);

  memcpy(buf, s.str, len);
  buf[len] = '\0';

  return strtof(buf, NULL);
}

internal u64 str_gen_hash_with_seed(u64 seed, String string) {
  u64 result = XXH3_64bits_withSeed(string.str, string.size, seed);
  return result;
}

internal u64 str_gen_hash(String string) {
  u64 result = str_gen_hash_with_seed(7090, string);
  return result;
}

internal String str_array_join(Arena *arena, StringArray *stra, String sep) {
  u64 total_size = 0;
  for (u64 i = 0; i < stra->count - 1; ++i) {
    total_size += stra->strs[i].size + sep.size;
  }
  total_size += stra->strs[stra->count - 1].size;

  String str = {
    .str  = arena_push_array(arena, u8, total_size),
    .size = total_size 
  };

  u8 *copy_dest = str.str;
  for (u64 i = 0; i < stra->count - 1; ++i) {
    memcpy(copy_dest, stra->strs[i].str, stra->strs[i].size);
    copy_dest += stra->strs[i].size;
    memcpy(copy_dest, sep.str, sep.size);
    copy_dest += sep.size;
  }
  memcpy(copy_dest, stra->strs[stra->count - 1].str, stra->strs[stra->count - 1].size);

  return str;
}

internal String str_cp(Arena *arena, String str) {
  String res = {
    .str  = arena_push_array(arena, u8, str.size),
    .size = str.size,
  };

  for (u64 i = 0; i < str.size; ++i) {
    res.str[i] = str.str[i];
  }

  return res;
}
