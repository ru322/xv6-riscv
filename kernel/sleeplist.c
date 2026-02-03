#include "types.h"
#include "riscv.h"
#include "defs.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "sleeplock.h"
#include "proc.h"
#include "sleeplist.h"

// リストの初期化
void
sleeplist_init(struct sleeplist *list, char *name)
{
  list->head = 0;
  initsleeplock(&list->lock, name);
}

// リストに要素を追加 (sleeplock使用)
// 先頭に追加する
int
sleeplist_insert(struct sleeplist *list, int key, int value)
{
  struct listnode *node;
  
  // メモリ割り当て（ロック外で行う）
  node = (struct listnode *)kalloc();
  if(node == 0)
    return -1;  // メモリ不足
  
  node->key = key;
  node->value = value;
  
  // sleeplockを取得
  acquiresleep(&list->lock);
  
  // 先頭に挿入
  node->next = list->head;
  list->head = node;
  
  releasesleep(&list->lock);
  return 0;
}

// キーで要素を検索 (sleeplock使用)
// 見つかった場合は値を返し、見つからない場合は-1を返す
int
sleeplist_lookup(struct sleeplist *list, int key)
{
  struct listnode *node;
  int result = -1;
  
  acquiresleep(&list->lock);
  
  for(node = list->head; node != 0; node = node->next) {
    if(node->key == key) {
      result = node->value;
      break;
    }
  }
  
  releasesleep(&list->lock);
  return result;
}

// キーが存在するかチェック (sleeplock使用)
int
sleeplist_contains(struct sleeplist *list, int key)
{
  struct listnode *node;
  int found = 0;
  
  acquiresleep(&list->lock);
  
  for(node = list->head; node != 0; node = node->next) {
    if(node->key == key) {
      found = 1;
      break;
    }
  }
  
  releasesleep(&list->lock);
  return found;
}

// リストの要素数を取得 (sleeplock使用)
int
sleeplist_count(struct sleeplist *list)
{
  struct listnode *node;
  int count = 0;
  
  acquiresleep(&list->lock);
  
  for(node = list->head; node != 0; node = node->next) {
    count++;
  }
  
  releasesleep(&list->lock);
  return count;
}

// キーで要素を削除 (sleeplock使用)
// 成功時は削除された値、失敗時は-1を返す
int
sleeplist_remove(struct sleeplist *list, int key)
{
  struct listnode *node, *prev;
  int result = -1;
  
  acquiresleep(&list->lock);
  
  prev = 0;
  for(node = list->head; node != 0; prev = node, node = node->next) {
    if(node->key == key) {
      result = node->value;
      
      // リストから削除
      if(prev == 0) {
        // 先頭の要素
        list->head = node->next;
      } else {
        prev->next = node->next;
      }
      
      releasesleep(&list->lock);
      
      // メモリ解放（ロック解放後に行う）
      kfree(node);
      return result;
    }
  }
  
  releasesleep(&list->lock);
  return result;
}

// キーの値を更新 (sleeplock使用)
// 成功時は0、キーが存在しない場合は-1を返す
int
sleeplist_update(struct sleeplist *list, int key, int newvalue)
{
  struct listnode *node;
  int result = -1;
  
  acquiresleep(&list->lock);
  
  for(node = list->head; node != 0; node = node->next) {
    if(node->key == key) {
      node->value = newvalue;
      result = 0;
      break;
    }
  }
  
  releasesleep(&list->lock);
  return result;
}

// リスト全体をクリア (sleeplock使用)
void
sleeplist_clear(struct sleeplist *list)
{
  struct listnode *node, *next;
  
  acquiresleep(&list->lock);
  
  node = list->head;
  list->head = 0;
  
  releasesleep(&list->lock);
  
  // メモリ解放（ロック解放後に行う）
  while(node != 0) {
    next = node->next;
    kfree(node);
    node = next;
  }
}

// リストの全要素を表示（デバッグ用）
void
sleeplist_print(struct sleeplist *list)
{
  struct listnode *node;
  
  acquiresleep(&list->lock);
  
  printf("sleeplist: [");
  for(node = list->head; node != 0; node = node->next) {
    printf("(%d:%d)", node->key, node->value);
    if(node->next != 0)
      printf(" -> ");
  }
  printf("]\n");
  
  releasesleep(&list->lock);
}
