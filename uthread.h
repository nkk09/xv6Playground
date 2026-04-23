#ifndef UTHREAD_H
#define UTHREAD_H

#include "types.h"

// Spin-lock for user-space threads.
typedef struct {
  uint flag;   // 0 = free, 1 = held
} lock_t;

// Create a kernel thread running fcn(arg).
// Allocates and manages the thread stack internally.
// Returns the new thread's pid, or -1 on error.
int thread_create(void(*fcn)(void*), void *arg);

// Wait for any thread child to exit. Returns its pid, or -1.
int thread_join(void);

void lock_init(lock_t*);
void lock_acquire(lock_t*);
void lock_release(lock_t*);

#endif
