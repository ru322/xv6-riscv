#pragma once
#include "types.h"
#include "spinlock.h"
// Long-term locks for processes
struct rwlock {
  uint locked;       // Is the lock held?
  struct spinlock lk; // spinlock protecting this rwlock
  uint readers;      
  uint writers;      // Number of writers waiting or active
  
  // For debugging:
  char *name;        // Name of lock.
  int pid;           // Process holding lock
};

