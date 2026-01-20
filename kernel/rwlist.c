#include "types.h"
#include "riscv.h"
#include "defs.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "sleeplock.h"
#include "proc.h"
#include "rwlock.h"
#include "rwlist.h"

// リストの初期化
void
rwlist_init(struct rwlist *list, char *name)
{
  list->head = 0;
  initrwlock(&list->lock, name);
}

// リストに要素を追加 (writer lock必要)
// 先頭に追加する
int
rwlist_insert(struct rwlist *list, int key, int value)
{
  struct listnode *node;
  
  // メモリ割り当て（ロック外で行う）
  node = (struct listnode *)kalloc();
  if(node == 0)
    return -1;  // メモリ不足
  
  node->key = key;
  node->value = value;
  
  // 書き込みロックを取得
  acquirewrite(&list->lock);
  
  // 先頭に挿入
  node->next = list->head;
  list->head = node;
  
  releasewrite(&list->lock);
  return 0;
}

// キーで要素を検索 (reader lock使用)
// 見つかった場合は値を返し、見つからない場合は-1を返す
int
rwlist_lookup(struct rwlist *list, int key)
{
  struct listnode *node;
  int result = -1;
  
  // 読み取りロックを取得
  acquireread(&list->lock);
  
  for(node = list->head; node != 0; node = node->next) {
    if(node->key == key) {
      result = node->value;
      break;
    }
  }
  
  releaseread(&list->lock);
  return result;
}

// キーが存在するかチェック (reader lock使用)
int
rwlist_contains(struct rwlist *list, int key)
{
  struct listnode *node;
  int found = 0;
  
  acquireread(&list->lock);
  
  for(node = list->head; node != 0; node = node->next) {
    if(node->key == key) {
      found = 1;
      break;
    }
  }
  
  releaseread(&list->lock);
  return found;
}

// リストの要素数を取得 (reader lock使用)
int
rwlist_count(struct rwlist *list)
{
  struct listnode *node;
  int count = 0;
  
  acquireread(&list->lock);
  
  for(node = list->head; node != 0; node = node->next) {
    count++;
  }
  
  releaseread(&list->lock);
  return count;
}

// キーで要素を削除 (writer lock必要)
// 成功時は削除された値、失敗時は-1を返す
int
rwlist_remove(struct rwlist *list, int key)
{
  struct listnode *node, *prev;
  int result = -1;
  
  acquirewrite(&list->lock);
  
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
      
      releasewrite(&list->lock);
      
      // メモリ解放（ロック解放後に行う）
      kfree(node);
      return result;
    }
  }
  
  releasewrite(&list->lock);
  return result;
}

// キーの値を更新 (writer lock必要)
// 成功時は0、キーが存在しない場合は-1を返す
int
rwlist_update(struct rwlist *list, int key, int newvalue)
{
  struct listnode *node;
  int result = -1;
  
  acquirewrite(&list->lock);
  
  for(node = list->head; node != 0; node = node->next) {
    if(node->key == key) {
      node->value = newvalue;
      result = 0;
      break;
    }
  }
  
  releasewrite(&list->lock);
  return result;
}

// リスト全体をクリア (writer lock必要)
void
rwlist_clear(struct rwlist *list)
{
  struct listnode *node, *next;
  
  acquirewrite(&list->lock);
  
  node = list->head;
  list->head = 0;
  
  releasewrite(&list->lock);
  
  // メモリ解放（ロック解放後に行う）
  while(node != 0) {
    next = node->next;
    kfree(node);
    node = next;
  }
}

// リストの全要素を表示（デバッグ用）
void
rwlist_print(struct rwlist *list)
{
  struct listnode *node;
  
  acquireread(&list->lock);
  
  printf("rwlist: [");
  for(node = list->head; node != 0; node = node->next) {
    printf("(%d:%d)", node->key, node->value);
    if(node->next != 0)
      printf(" -> ");
  }
  printf("]\n");
  
  releaseread(&list->lock);
}

// グローバルテスト用リスト
// static struct rwlist testlist;
// static int testlist_initialized = 0;

// sys_listtest - リスト操作のテストを実行するシステムコール
// uint64
// sys_listtest(void)
// {
//   int i, val, count;
  
//   // 初期化（初回のみ）
//   if(!testlist_initialized) {
//     rwlist_init(&testlist, "testlist");
//     testlist_initialized = 1;
//   }
  
//   printf("\n=== RWList Test Start ===\n");
  
//   // テスト1: 要素の挿入
//   printf("\n[Test 1] Inserting elements...\n");
//   for(i = 0; i < 5; i++) {
//     if(rwlist_insert(&testlist, i, i * 100) == 0) {
//       printf("  Inserted key=%d, value=%d\n", i, i * 100);
//     } else {
//       printf("  Failed to insert key=%d\n", i);
//     }
//   }
//   rwlist_print(&testlist);
  
//   // テスト2: 要素数の確認
//   printf("\n[Test 2] Counting elements...\n");
//   count = rwlist_count(&testlist);
//   printf("  List count: %d\n", count);
  
//   // テスト3: 要素の検索
//   printf("\n[Test 3] Looking up elements...\n");
//   for(i = 0; i < 7; i++) {
//     val = rwlist_lookup(&testlist, i);
//     if(val >= 0) {
//       printf("  Found key=%d, value=%d\n", i, val);
//     } else {
//       printf("  Key=%d not found\n", i);
//     }
//   }
  
//   // テスト4: 要素の存在確認
//   printf("\n[Test 4] Contains check...\n");
//   printf("  Contains key=2: %s\n", rwlist_contains(&testlist, 2) ? "yes" : "no");
//   printf("  Contains key=10: %s\n", rwlist_contains(&testlist, 10) ? "yes" : "no");
  
//   // テスト5: 要素の更新
//   printf("\n[Test 5] Updating elements...\n");
//   if(rwlist_update(&testlist, 2, 999) == 0) {
//     printf("  Updated key=2 to value=999\n");
//   }
//   val = rwlist_lookup(&testlist, 2);
//   printf("  Lookup key=2: value=%d\n", val);
//   rwlist_print(&testlist);
  
//   // テスト6: 要素の削除
//   printf("\n[Test 6] Removing elements...\n");
//   val = rwlist_remove(&testlist, 1);
//   if(val >= 0) {
//     printf("  Removed key=1, had value=%d\n", val);
//   }
//   val = rwlist_remove(&testlist, 10);
//   if(val < 0) {
//     printf("  Key=10 not found for removal\n");
//   }
//   rwlist_print(&testlist);
  
//   // テスト7: リストのクリア
//   printf("\n[Test 7] Clearing list...\n");
//   rwlist_clear(&testlist);
//   count = rwlist_count(&testlist);
//   printf("  List count after clear: %d\n", count);
//   rwlist_print(&testlist);
  
//   printf("\n=== RWList Test Complete ===\n\n");
  
//   return 0;
// }
