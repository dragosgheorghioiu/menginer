// implementation adapted after raddbg implementation
// NOTE: only uses strings for keys for now
#ifndef HASHMAP_MENG_
#define HASHMAP_MENG_

#include "strings.h"


typedef struct BucketNode BucketNode;
struct BucketNode {
  void *value;
  String key;

  BucketNode *prev;
  BucketNode *next;
};

typedef struct BucketList BucketList;
struct BucketList {
  BucketNode *first;
  BucketNode *last;
};

typedef struct HashMap HashMap;
struct HashMap {
  u64 count;
  u64 cap;

  BucketList *buckets;
  BucketList free_bucket_nodes;

  Arena *allocator;
};

typedef struct HashMapGetResult HashMapGetResult;
struct HashMapGetResult {
  void *res;
  b32 found;
};

HashMap *hash_map_init(Arena *arena, u64 cap);
b32 hash_map_set(HashMap *hm, String key, void *value);

HashMapGetResult hash_map_get(HashMap *hm, String key);
#define hash_map_get_typed_value(hm, key, T) ((T)(hash_map_get(hm, key).res))

b32 hash_map_delete(HashMap *hm, String key);

#endif // HASHMAP_MENG_
