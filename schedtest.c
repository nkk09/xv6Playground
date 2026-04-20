#include "types.h"
#include "stat.h"
#include "user.h"

int main(void)
{
    int pid;

    // Test 1: Mixed priorities
    printf(1, "\n=== TEST 1: Mixed priorities ===\n");
    printf(1, "Expecting HIGH to run before MID before LOW\n\n");

    pid = fork();
    if (pid == 0) {
        setpriority(getpid(), 10);  // low priority
        printf(1, "[LOW  pri=10] pid=%d running\n", getpid());
        exit();
    }

    pid = fork();
    if (pid == 0) {
        setpriority(getpid(), 1);   // high priority
        printf(1, "[HIGH pri=1 ] pid=%d running\n", getpid());
        exit();
    }

    pid = fork();
    if (pid == 0) {
        setpriority(getpid(), 5);   // mid priority
        printf(1, "[MID  pri=5 ] pid=%d running\n", getpid());
        exit();
    }

    wait(); wait(); wait();

    // Test 2: Equal priorities — round robin
    printf(1, "\n=== TEST 2: Equal priorities (round-robin) ===\n");
    printf(1, "Expecting P1 P2 P3 to alternate\n\n");

    for (int i = 1; i <= 3; i++) {
        pid = fork();
        if (pid == 0) {
            setpriority(getpid(), 5);
            // spin a little so we can observe alternation
            for (int j = 0; j < 3; j++) {
                printf(1, "[EQUAL pri=5] P%d pid=%d tick %d\n",
                       i, getpid(), j);
            }
            exit();
        }
    }

    wait(); wait(); wait();

    // Test 3: Mixed + equal
    printf(1, "\n=== TEST 3: Mixed + equal ===\n");
    printf(1, "Top tier (pri=1) should finish before mid (pri=5)\n\n");

    for (int i = 1; i <= 2; i++) {
        pid = fork();
        if (pid == 0) {
            setpriority(getpid(), 1);
            printf(1, "[TOP  pri=1] P%d pid=%d running\n", i, getpid());
            exit();
        }
    }

    pid = fork();
    if (pid == 0) {
        setpriority(getpid(), 5);
        printf(1, "[MID  pri=5] pid=%d running\n", getpid());
        exit();
    }

    wait(); wait(); wait();

    printf(1, "\n=== All tests done ===\n");
    exit();
}