#include "types.h"
#include "riscv.h"
#include "defs.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "sleeplock.h"
#include "proc.h"
#include "rculist.h"

// リストの初期化
void
rculist_init(struct rculist *list, char *name)
{
  list->head = 0;
  initlock(&list->lock, name);
}

// リストに要素を追加 (rcu_write_lock必要)
// 先頭に追加する
int
rculist_insert(struct rculist *list, int key, int value)
{
  struct listnode *node;
  
  // メモリ割り当て（ロック外で行う）
  node = (struct listnode *)kalloc();
  if(node == 0)
    return -1;  // メモリ不足
  
  node->key = key;
  node->value = value;
  
  // 書き込みロックを取得
  acquire(&list->lock);
  
  // 先頭に挿入（メモリバリア付き）
  node->next = list->head;
  __sync_synchronize();  // node->nextの書き込みが先に見えるようにする
  list->head = node;
  
  release(&list->lock);
  return 0;
}

// キーで要素を検索 (rcu_read_lock使用)
// 見つかった場合は値を返し、見つからない場合は-1を返す
int
rculist_lookup(struct rculist *list, int key)
{
  struct listnode *node;
  int result = -1;
  
  // RCU読み取りロックを取得
  rcu_read_lock();
  
  for(node = list->head; node != 0; node = node->next) {
    if(node->key == key) {
      result = node->value;
      break;
    }
  }
  
  rcu_read_unlock();
  return result;
}

// キーが存在するかチェック (rcu_read_lock使用)
int
rculist_contains(struct rculist *list, int key)
{
  struct listnode *node;
  int found = 0;
  
  rcu_read_lock();
  
  for(node = list->head; node != 0; node = node->next) {
    if(node->key == key) {
      found = 1;
      break;
    }
  }
  
  rcu_read_unlock();
  return found;
}

// リストの要素数を取得 (rcu_read_lock使用)
int
rculist_count(struct rculist *list)
{
  struct listnode *node;
  int count = 0;
  
  rcu_read_lock();
  
  for(node = list->head; node != 0; node = node->next) {
    count++;
  }
  
  rcu_read_unlock();
  return count;
}

// キーで要素を削除 (書き込みロック必要)
// 成功時は削除された値、失敗時は-1を返す
int
rculist_remove(struct rculist *list, int key)
{
  struct listnode *node, *prev;
  int result = -1;
  
  acquire(&list->lock);
  
  prev = 0;
  for(node = list->head; node != 0; prev = node, node = node->next) {
    if(node->key == key) {
      result = node->value;
      
      // リストから削除（メモリバリア付き）
      if(prev == 0) {
        // 先頭の要素
        list->head = node->next;
      } else {
        prev->next = node->next;
      }
      __sync_synchronize();
      
      release(&list->lock);
      
      // RCU grace periodを待ってからメモリ解放
      synchronize_rcu();
      kfree(node);
      return result;
    }
  }
  
  release(&list->lock);
  return result;
}

// キーの値を更新 (書き込みロック必要)
// 成功時は0、キーが存在しない場合は-1を返す
int
rculist_update(struct rculist *list, int key, int newvalue)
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

// リスト全体をクリア (書き込みロック必要)
void
rculist_clear(struct rculist *list)
{
  struct listnode *node, *next;
  
  acquire(&list->lock);
  
  node = list->head;
  list->head = 0;
  __sync_synchronize();
  
  release(&list->lock);
  
  // RCU grace periodを待ってからメモリ解放
  synchronize_rcu();
  
  while(node != 0) {
    next = node->next;
    kfree(node);
    node = next;
  }
}

// リストの全要素を表示（デバッグ用）
void
rculist_print(struct rculist *list)
{
  struct listnode *node;
  
  rcu_read_lock();
  
  printf("rculist: [");
  for(node = list->head; node != 0; node = node->next) {
    printf("(%d:%d)", node->key, node->value);
    if(node->next != 0)
      printf(" -> ");
  }
  printf("]\n");
  
  rcu_read_unlock();
}
