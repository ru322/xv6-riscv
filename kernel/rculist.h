#pragma once
#include "rwlist.h"  // struct listnodeを共有

// RCUで保護されたリスト構造体
struct rculist {
  struct listnode *head;
  struct spinlock lock;  // 書き込み側の排他制御用
};
