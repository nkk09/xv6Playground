#include "types.h"
#include "stat.h"
#include "user.h"

int
main(void)
{
  int pid;
  int child;

  pid = fork();

  if(pid < 0){
    printf(1, "fork failed\n");
    exit();
  }

  if(pid == 0){
    // child
    child = getpid();
    printf(1, "child pid = %d, parent ppid = %d\n\n", child, getppid());
    exit();
  } else {
    // parent
    printf(1, "parent pid = %d, child pid = %d\n", getpid(), pid);
    wait();
    exit();
  }
}