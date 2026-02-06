#include "hash_map.h"
#include "arena.h"
#include "os.h"
#include "strings.h"
#include <string.h>

internal HashMap *hash_map_init(Arena *arena, u64 cap) {
  HashMap *hm   = arena_push_array(arena, HashMap, 1);
  hm->buckets   = arena_push_array(arena, BucketList, cap);
  hm->cap       = cap;
  hm->allocator = arena;

  return hm;
}

internal b32 hash_map_set_str(HashMap *hm, String key, void *value) {
  BucketNodeKey bn_key     = {.skey = key};
  BucketNodeValue bn_value = {.vval = value};
  return hash_map_set_(hm, bn_key, bn_value, HASH_MAP_BUCKET_KEY_TYPE_STRING);
}

internal b32 hash_map_set_vert(HashMap *hm, Vertex *key, u32 value) {
  BucketNodeKey bn_key = {.vkey = key};
  BucketNodeValue bn_value = {.ival = value};
  return hash_map_set_(hm, bn_key, bn_value, HASH_MAP_BUCKET_KEY_TYPE_VERTEX);
}

inline internal b32 hash_map_set_(HashMap *hm, BucketNodeKey key, BucketNodeValue value,
                                  enum BucketKeyType key_type) {
  BucketNode *new_node = NULL;
  if (hm->free_bucket_nodes.first != NULL) {
    new_node                    = hm->free_bucket_nodes.first;
    hm->free_bucket_nodes.first = hm->free_bucket_nodes.first->next;
  } else {
    new_node = arena_push_array(hm->allocator, BucketNode, 1);
  }
  new_node->next  = NULL;
  new_node->value = value;
  new_node->key   = key;
  u64 index       = 0;

  switch (key_type) {
  case HASH_MAP_BUCKET_KEY_TYPE_STRING: {
    index = str_gen_hash(new_node->key.skey) % hm->cap;
  } break;
  case HASH_MAP_BUCKET_KEY_TYPE_VERTEX: {
    index = vertex_gen_hash(new_node->key.vkey) % hm->cap;
  } break;
  default: {
    puts("invalid key type in hash map");
    os_abort(1);
  }
  }

  if (hm->buckets[index].first != NULL) {
    BucketNode *temp         = hm->buckets[index].first;
    hm->buckets[index].first = new_node;
    new_node->next           = temp;
    temp->prev               = new_node;
  } else {
    hm->buckets[index].first = new_node;
    hm->buckets[index].last  = new_node;

    hm->buckets[index].first->next = NULL;
    hm->buckets[index].last->prev  = NULL;
  }
  ++hm->count;

  return 0;
}

internal HashMapGetResult hash_map_get_str(HashMap *hm, String key) {
  BucketNodeKey bn_key = {.skey = key};
  return hash_map_get_(hm, bn_key, HASH_MAP_BUCKET_KEY_TYPE_STRING);
}

internal HashMapGetResult hash_map_get_vert(HashMap *hm, Vertex *key) {
  BucketNodeKey bn_key = {.vkey = key};
  return hash_map_get_(hm, bn_key, HASH_MAP_BUCKET_KEY_TYPE_VERTEX);
}

inline internal HashMapGetResult hash_map_get_(HashMap *hm, BucketNodeKey key,
                                               enum BucketKeyType key_type) {
  HashMapGetResult res    = {0};
  BucketList bucket       = {0};
  BucketNode *bucket_node = {0};
  u64 index               = 0;

  switch (key_type) {
  case HASH_MAP_BUCKET_KEY_TYPE_STRING: {
    index       = str_gen_hash(key.skey) % hm->cap;
    bucket      = hm->buckets[index];
    bucket_node = bucket.first;

    for (; bucket_node != NULL && !str_eq(bucket_node->key.skey, key.skey);) {
      bucket_node = bucket_node->next;
    }
  } break;
  case HASH_MAP_BUCKET_KEY_TYPE_VERTEX: {
    index       = vertex_gen_hash(key.vkey) % hm->cap;
    bucket      = hm->buckets[index];
    bucket_node = bucket.first;

    for (;
         bucket_node != NULL && !vertex_eq(bucket_node->key.vkey, key.vkey);) {
      bucket_node = bucket_node->next;
    }
  } break;
  default: {
    puts("invalid key type in hash map");
    os_abort(1);
  }
  }

  if (bucket_node != NULL) {
    res = (HashMapGetResult){.found = 1, .res = bucket_node->value};
  }

  return res;
}

internal b32 hash_map_delete_str(HashMap *hm, String key) {
  BucketNodeKey bn_key = {.skey = key};
  return hash_map_delete_(hm, bn_key, HASH_MAP_BUCKET_KEY_TYPE_STRING);
}

internal b32 hash_map_delete_vert(HashMap *hm, Vertex *key) {
  BucketNodeKey bn_key = {.vkey = key};
  return hash_map_delete_(hm, bn_key, HASH_MAP_BUCKET_KEY_TYPE_VERTEX);
}

internal b32 hash_map_delete_(HashMap *hm, BucketNodeKey key,
                              enum BucketKeyType key_type) {
  BucketList *bucket      = {0};
  BucketNode *bucket_node = {0};
  switch (key_type) {
  case HASH_MAP_BUCKET_KEY_TYPE_STRING: {
    u64 index               = str_gen_hash(key.skey) % hm->cap;
    BucketList *bucket      = &hm->buckets[index];
    BucketNode *bucket_node = bucket->first;

    for (; bucket_node != NULL && !str_eq(bucket_node->key.skey, key.skey);) {
      bucket_node = bucket_node->next;
    }
  } break;
  case HASH_MAP_BUCKET_KEY_TYPE_VERTEX: {
    u64 index               = vertex_gen_hash(key.vkey) % hm->cap;
    BucketList *bucket      = &hm->buckets[index];
    BucketNode *bucket_node = bucket->first;

    for (;
         bucket_node != NULL && !vertex_eq(bucket_node->key.vkey, key.vkey);) {
      bucket_node = bucket_node->next;
    }
  }
  default: {
    puts("unsupported key type");
    os_abort(1);
  }
  }

  if (bucket_node == NULL) {
    return 1;
  }

  // "delete" the node from the bucket
  if (bucket_node == bucket->first) {
    bucket->first = bucket_node->next;
  } else {
    bucket_node->prev->next = bucket_node->next;
  }
  if (bucket_node == bucket->last) {
    bucket->last = bucket_node->prev;
  } else {
    bucket_node->next->prev = bucket_node->prev;
  }

  BucketList *free_list = &hm->free_bucket_nodes;
  // "add" the node to the free list
  if (free_list->first != NULL) {
    BucketNode *temp = free_list->first;
    free_list->first = bucket_node;
    temp->prev       = bucket_node;

    bucket_node->next = temp;
    bucket_node->prev = NULL;
  } else {
    free_list->first = bucket_node;
    free_list->last  = bucket_node;

    bucket_node->next = NULL;
    bucket_node->prev = NULL;
  }

  --hm->count;
  return 0;
}
