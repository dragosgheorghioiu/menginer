#include "strings.h"

// constructors
string str(u8* str, usize size) {
  return (string) {
    .str = str,
    .size = size
  };
}

string str_cstring(void *cstr) {
  for (;;)
  return 
}
string str_zeroes(usize size);

string_array str_array();

// string array functions
void string_array_push(string_array str_arr, string str);
string string_array_pop(string_array str_arr);
void string_array_release(string_array str_arr);

string string_array_join(string_array str_arr);
string_array string_split(string str);

