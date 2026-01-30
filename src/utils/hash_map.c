#include "hash_map.h"
#include "arena.h"
#include "strings.h"

HashMap *hash_map_init(Arena *arena, u64 cap) {
  HashMap *hm   = arena_push_array(arena, HashMap, 1);
  hm->buckets   = arena_push_array(arena, BucketList, cap);
  hm->cap       = cap;
  hm->allocator = arena;

  return hm;
}

b32 hash_map_set(HashMap *hm, String key, void *value) {
  BucketNode *new_node = NULL;
  if (hm->free_bucket_nodes.first != NULL) {
    new_node                    = hm->free_bucket_nodes.first;
    hm->free_bucket_nodes.first = hm->free_bucket_nodes.first->next;
  } else {
    new_node = arena_push_array(hm->allocator, BucketNode, 1);
  }
  new_node->next  = NULL;
  new_node->key   = key;
  new_node->value = value;

  u64 index = str_gen_hash(key) % hm->cap;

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

HashMapGetResult hash_map_get(HashMap *hm, String key) {
  HashMapGetResult res    = {0};
  u64 index               = str_gen_hash(key) % hm->cap;
  BucketList bucket       = hm->buckets[index];
  BucketNode *bucket_node = bucket.first;

  while (bucket_node != NULL && !str_eq(&bucket_node->key, &key)) {
    bucket_node = bucket_node->next;
  }

  if (bucket_node != NULL) {
    res = (HashMapGetResult){.found = 1, .res = bucket_node->value};
  }

  return res;
}

b32 hash_map_delete(HashMap *hm, String key) {
  u64 index               = str_gen_hash(key) % hm->cap;
  BucketList *bucket      = &hm->buckets[index];
  BucketNode *bucket_node = bucket->first;

  while (bucket_node != NULL && !str_eq(&bucket_node->key, &key)) {
    bucket_node = bucket_node->next;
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
