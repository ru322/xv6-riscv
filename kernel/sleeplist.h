#pragma once
#include "sleeplock.h"
#include "rwlist.h"  // struct listnodeを再利用

// Sleeplockで保護されたリスト構造体
struct sleeplist {
  struct listnode *head;
  struct sleeplock lock;
};
