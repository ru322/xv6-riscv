#pragma once
#include "types.h"
#include "spinlock.h"
// Long-term locks for processes
struct rwlock {
  uint locked;       // Is the lock held?
  struct spinlock r; // spinlock protecting this sleep lock
  struct spinlock g;
  uint readers;      
  
  // For debugging:
  char *name;        // Name of lock.
  int pid;           // Process holding lock
};

