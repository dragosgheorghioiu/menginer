// implementation adapted after raddbg implementation
// NOTE: only uses strings for keys for now
#ifndef HASHMAP_MENG_
#define HASHMAP_MENG_

#include "../renderer/vertex/vertex.h"
#include "strings.h"

enum BucketKeyType {
  HASH_MAP_BUCKET_KEY_TYPE_STRING,
  HASH_MAP_BUCKET_KEY_TYPE_VERTEX
};

typedef union BucketNodeKey BucketNodeKey;
union BucketNodeKey {
  String skey;
  Vertex *vkey;
};

typedef union BucketNodeValue BucketNodeValue;
union BucketNodeValue {
  void *vval;
  u32 ival;
};

typedef struct BucketNode BucketNode;
struct BucketNode {
  BucketNodeKey key;
  BucketNodeValue value;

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
  BucketNodeValue res;
  b32 found;
};

internal HashMap *hash_map_init(Arena *arena, u64 cap);

inline internal b32 hash_map_set_(HashMap *hm, BucketNodeKey key, BucketNodeValue value,
                                  enum BucketKeyType key_type);
internal b32 hash_map_set_str(HashMap *hm, String key, void *value);
internal b32 hash_map_set_vert(HashMap *hm, Vertex *key, u32 value);

inline internal HashMapGetResult hash_map_get_(HashMap *hm, BucketNodeKey key,
                                               enum BucketKeyType key_type);
internal HashMapGetResult hash_map_get_str(HashMap *hm, String key);
internal HashMapGetResult hash_map_get_vert(HashMap *hm, Vertex *key);

inline internal b32 hash_map_delete_(HashMap *hm, BucketNodeKey key,
                                     enum BucketKeyType key_type);
internal b32 hash_map_delete_str(HashMap *hm, String key);
internal b32 hash_map_delete_vert(HashMap *hm, Vertex *key);

#endif // HASHMAP_MENG_
