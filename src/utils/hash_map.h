// implementation adapted after raddbg implementation
// NOTE: only uses strings for keys for now

#ifndef HASHMAP_MENG_
#define HASHMAP_MENG_

#include "strings.h"

typedef struct BucketNode BucketNode;
struct BucketNode {
  String key;
  void *value;

  BucketNode *prev;
  BucketNode *next;
};

typedef struct BucketList BucketList;
struct BucketList {
  BucketNode *first;
  BucketNode *last;
};

typedef struct HashTable HashTable;
struct HashTable {
  u64 count;
  u64 cap;

  BucketList *buckets;
  BucketList free_buckets;
};

// search operations
// add operations
// delete operations

// include hashing for keys should be implemented in the strings file

#endif // HASHMAP_MENG_
