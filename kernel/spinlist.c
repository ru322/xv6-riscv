#include "types.h"
#include "riscv.h"
#include "defs.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "sleeplock.h"
#include "proc.h"
#include "spinlist.h"

// リストの初期化
void
spinlist_init(struct spinlist *list, char *name)
{
  list->head = 0;
  initlock(&list->lock, name);
}

// リストに要素を追加 (spinlock使用)
// 先頭に追加する
int
spinlist_insert(struct spinlist *list, int key, int value)
{
  struct listnode *node;
  
  // メモリ割り当て（ロック外で行う）
  node = (struct listnode *)kalloc();
  if(node == 0)
    return -1;  // メモリ不足
  
  node->key = key;
  node->value = value;
  
  // spinlockを取得
  acquire(&list->lock);
  
  // 先頭に挿入
  node->next = list->head;
  list->head = node;
  
  release(&list->lock);
  return 0;
}

// キーで要素を検索 (spinlock使用)
// 見つかった場合は値を返し、見つからない場合は-1を返す
int
spinlist_lookup(struct spinlist *list, int key)
{
  struct listnode *node;
  int result = -1;
  
  acquire(&list->lock);
  
  for(node = list->head; node != 0; node = node->next) {
    if(node->key == key) {
      result = node->value;
      break;
    }
  }
  
  release(&list->lock);
  return result;
}

// キーが存在するかチェック (spinlock使用)
int
spinlist_contains(struct spinlist *list, int key)
{
  struct listnode *node;
  int found = 0;
  
  acquire(&list->lock);
  
  for(node = list->head; node != 0; node = node->next) {
    if(node->key == key) {
      found = 1;
      break;
    }
  }
  
  release(&list->lock);
  return found;
}

// リストの要素数を取得 (spinlock使用)
int
spinlist_count(struct spinlist *list)
{
  struct listnode *node;
  int count = 0;
  
  acquire(&list->lock);
  
  for(node = list->head; node != 0; node = node->next) {
    count++;
  }
  
  release(&list->lock);
  return count;
}

// キーで要素を削除 (spinlock使用)
// 成功時は削除された値、失敗時は-1を返す
int
spinlist_remove(struct spinlist *list, int key)
{
  struct listnode *node, *prev;
  int result = -1;
  
  acquire(&list->lock);
  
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
      
      release(&list->lock);
      
      // メモリ解放（ロック解放後に行う）
      kfree(node);
      return result;
    }
  }
  
  release(&list->lock);
  return result;
}

// キーの値を更新 (spinlock使用)
// 成功時は0、キーが存在しない場合は-1を返す
int
spinlist_update(struct spinlist *list, int key, int newvalue)
{
  struct listnode *node;
  int result = -1;
  
  acquire(&list->lock);
  
  for(node = list->head; node != 0; node = node->next) {
    if(node->key == key) {
      node->value = newvalue;
      result = 0;
      break;
    }
  }
  
  release(&list->lock);
  return result;
}

// リスト全体をクリア (spinlock使用)
void
spinlist_clear(struct spinlist *list)
{
  struct listnode *node, *next;
  
  acquire(&list->lock);
  
  node = list->head;
  list->head = 0;
  
  release(&list->lock);
  
  // メモリ解放（ロック解放後に行う）
  while(node != 0) {
    next = node->next;
    kfree(node);
    node = next;
  }
}

// リストの全要素を表示（デバッグ用）
void
spinlist_print(struct spinlist *list)
{
  struct listnode *node;
  
  acquire(&list->lock);
  
  printf("spinlist: [");
  for(node = list->head; node != 0; node = node->next) {
    printf("(%d:%d)", node->key, node->value);
    if(node->next != 0)
      printf(" -> ");
  }
  printf("]\n");
  
  release(&list->lock);
}
