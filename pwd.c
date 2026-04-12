#include "types.h"
#include "stat.h"
#include "user.h"

// int
// main() {
//     char buf[512];
//     if (getcwd(buf, sizeof(buf)) < 0) {
//         fprintf(2, "pwd: getcwd failed\n");
//         exit();
//     }
//     fprintf(1, "%s\n", buf);
//     exit();
// }

int
main()
{
    char buf[512];
    getcwd(buf, sizeof(buf));
    exit();
}