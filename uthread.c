#include "types.h"
#include "user.h"
#include "uthread.h"

// Atomic exchange — used to implement the spinlock without kernel help.
static inline uint
xchg(volatile uint *addr, uint newval)
{
  uint result;
  asm volatile("lock; xchgl %0, %1"
               : "+m"(*addr), "=a"(result)
               : "1"(newval)
               : "cc");
  return result;
}

// ---- Stack allocation -----------------------------------------------------
// clone() requires a page-aligned stack base.
// sbrk(PGSIZE) returns the old brk and grows the heap by one page.
// We first align the brk to a page boundary if needed.

#define PGSIZE 4096

static void*
alloc_stack(void)
{
  uint cur = (uint)sbrk(0);
  uint rem = cur % PGSIZE;
  if(rem != 0)
    sbrk(PGSIZE - rem);   // pad to next page boundary
  void *stack = sbrk(PGSIZE);
  if(stack == (void*)-1)
    return 0;
  return stack;
}

// ---- Public API -----------------------------------------------------------

int
thread_create(void(*fcn)(void*), void *arg)
{
  void *stack = alloc_stack();
  if(stack == 0)
    return -1;
  return clone(fcn, arg, stack);
}

int
thread_join(void)
{
  void *stack;
  return join(&stack);
}

// ---- Spinlock -------------------------------------------------------------

void
lock_init(lock_t *lk)
{
  lk->flag = 0;
}

void
lock_acquire(lock_t *lk)
{
  while(xchg(&lk->flag, 1) != 0)
    ;
}

void
lock_release(lock_t *lk)
{
  xchg(&lk->flag, 0);
}
