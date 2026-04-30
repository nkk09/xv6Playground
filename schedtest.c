// schedtest.c -- demonstrates priority + round-robin scheduler
//
// Forks 5 children:
//   A1, A2 : priority 0 (highest)  -- run-to-completion before any lower
//   B1, B2 : priority 1 (medium)   -- run after both A's finish
//   C1     : priority 2 (lowest)   -- runs last
//
// Round-robin is visible within each priority group: A1 and A2 alternate
// CPU time until both finish, then B1/B2 alternate, then C1 runs alone.
// Expected finish order: A1 and A2 interleaved first, then B1 and B2
// interleaved, then C1 last.

#include "types.h"
#include "stat.h"
#include "user.h"

#define WORK 500000000

static void
burn(void)
{
  volatile int i;
  for(i = 0; i < WORK; i++)
    ;
}

static void
child(const char *label, int prio)
{
  setpriority(getpid(), prio);
  burn();
  printf(1, "%s (priority %d) done\n", label, prio);
  exit();
}

int
main(void)
{
  int i;

  if(fork() == 0) child("child A1", 0);
  if(fork() == 0) child("child A2", 0);
  if(fork() == 0) child("child B1", 1);
  if(fork() == 0) child("child B2", 1);
  if(fork() == 0) child("child C1", 2);

  for(i = 0; i < 5; i++)
    wait();

  printf(1, "schedtest: all 5 children finished\n");
  exit();
}
