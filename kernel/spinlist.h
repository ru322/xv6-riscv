#pragma once
#include "spinlock.h"
#include "rwlist.h"  // struct listnodeを再利用

// Spinlockで保護されたリスト構造体
struct spinlist {
  struct listnode *head;
  struct spinlock lock;
};
