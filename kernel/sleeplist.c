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
