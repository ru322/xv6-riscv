#pragma once
#include "rwlock.h"
// リストノード構造体
struct listnode {
  int key;
  int value;
  struct listnode *next;
};

// Reader-Writer Lockで保護されたリスト構造体
struct rwlist {
  struct listnode *head;
  struct rwlock lock;
};
