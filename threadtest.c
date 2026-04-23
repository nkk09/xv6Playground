#include "types.h"
#include "user.h"
#include "uthread.h"

// ---- Test 1: shared counter protected by a lock ---------------------------

static lock_t lock;
static volatile int counter;

static void
increment(void *arg)
{
  int i, n = (int)arg;
  for(i = 0; i < n; i++){
    lock_acquire(&lock);
    counter++;
    lock_release(&lock);
  }
  exit();
}

static void
test_lock(void)
{
  int nthreads = 3, iters = 1000;
  printf(1, "test_lock: %d threads x %d increments\n", nthreads, iters);

  lock_init(&lock);
  counter = 0;

  int t;
  for(t = 0; t < nthreads; t++)
    if(thread_create(increment, (void*)iters) < 0){
      printf(1, "thread_create failed\n");
      exit();
    }

  for(t = 0; t < nthreads; t++)
    thread_join();

  int expected = nthreads * iters;
  if(counter == expected)
    printf(1, "test_lock PASSED: counter = %d\n", counter);
  else
    printf(1, "test_lock FAILED: counter = %d (expected %d)\n",
           counter, expected);
}

// ---- Test 2: thread receives an argument and prints it --------------------

static void
print_arg(void *arg)
{
  printf(1, "  thread sees arg = %d\n", (int)arg);
  exit();
}

static void
test_args(void)
{
  printf(1, "test_args: spawning 4 threads with distinct arguments\n");
  int i;
  for(i = 1; i <= 4; i++)
    thread_create(print_arg, (void*)i);
  for(i = 0; i < 4; i++)
    thread_join();
  printf(1, "test_args PASSED\n");
}

// ---- main -----------------------------------------------------------------

int
main(void)
{
  test_lock();
  test_args();
  exit();
}
