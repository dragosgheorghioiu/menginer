#include "strings.h"
#include "arena.h"
#include <assert.h>
#include <string.h>

internal string str_cstr_to_str(const char *cstr) {
  return (string){.str = (u8 *)cstr, .size = strlen(cstr)};
}

internal char* str_str_to_cstr(Arena *arena, string str) {
  char *cstr = (char*)arena_push_array(arena, u8, str.size + 1);
  memcpy(cstr, str.str, str.size);
  cstr[str.size] = '\0';
  return cstr;
}

internal string_array str_array(string *strs, usize size, usize capacity) {
  return (string_array){.capacity = capacity, .size = size, .strs = strs};
}

// string list functions
internal string_list str_list(string_list_node *node) {
  if (node == NULL) {
    return (string_list){
        .first = node, .last = node, .count = 0, .total_size = 0};
  }
  return (string_list){
      .first = node, .last = node, .count = 1, .total_size = node->str.size};
}

internal string str_range(u8 *str, usize end) {
  return (string){.str = str, .size = end};
}

internal void str_list_push(Arena *arena, string_list *list, string *s) {
  string_list_node *node = arena_push_struct(arena, string_list_node);
  node->str              = (string){.str = s->str, .size = s->size};
  node->next             = NULL;

  if (!list->first) {
    list->first = node;
    list->last  = node;
  } else {
    list->last->next = node;
    list->last       = node;
  }

  list->count++;
  list->total_size += s->size;
}

internal string string_list_pop(string_list *strl) {
  assert(strl->first);

  string_list_node *node = strl->first;
  string res             = node->str;

  strl->first = node->next;
  if (!strl->first) {
    strl->last = NULL;
  }

  strl->count--;
  strl->total_size -= res.size;

  return res;
}

internal void str_list_concat_inplace(string_list *dst, string_list *src) {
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

internal string str_list_join(Arena *arena, string_list *strl, string *sep) {
  assert(strl->first);
  assert(strl->count > 0);

  usize total_size = strl->total_size + sep->size * (strl->count - 1);
  u8 *str          = arena_push_array(arena, u8, total_size);

  usize fill_index = 0;
  for (string_list_node *curr = strl->first; curr != strl->last;
       curr                   = curr->next) {
    memcpy(&str[fill_index], curr->str.str, curr->str.size);
    fill_index += curr->str.size;

    memcpy(&str[fill_index], sep->str, sep->size);
    fill_index += sep->size;
  }

  memcpy(&str[fill_index], strl->last->str.str, strl->last->str.size);

  return (string){.str = str, .size = total_size};
}

internal string_list str_split_list(Arena *arena, string *str, string *sep) {
  u8 *l            = str->str;
  u8 *end          = l + str->size;
  string_list strl = str_list(NULL);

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

    string range     = str_range(l, (usize)(r - l));
    string range_str = (string){.size = range.size, .str = range.str};
    str_list_push(arena, &strl, &range_str);

    l = r;
    if (is_sep) {
      l += sep->size;
    }
  }

  assert((strl.first == NULL) == (strl.last == NULL));
  assert(!strl.last || strl.last->next == NULL);
  return strl;
}

internal string str_cat(Arena *arena, string *str1, string *str2) {
  u8 *buf    = arena_push_array(arena, u8, str1->size + str2->size);
  string str = (string){.str = buf, .size = str1->size + str2->size};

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

internal u32 char_is_alpha(u8 c) { return (char_is_upper(c) || char_is_lower(c)); }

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

internal b32 str_cmp(string *str1, string *str2) {
  if (str1->size != str2->size) {
    return 0;
  }

  for (u32 i = 0; i < str1->size; ++i) {
    if (str1->str[i] != str2->str[i]) {
      return 0;
    }
  }

  return 1;
}
