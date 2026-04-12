#include "types.h"
#include "stat.h"
#include "user.h"
#include "fs.h"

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



// int
// main()
// {
//     char buf[512];
//     char *p;
//   int fd;
//   struct dirent de;
//   struct stat st;
//     char *path = "..";
//   printf(2, "ls: %s\n", path);

//   if((fd = open(path, 0)) < 0){
//     printf(2, "ls: cannot open %s\n", path);
//     return -1;
//   }
//   read(fd, &de, sizeof(de)) == sizeof(de);
//   printf(1, "%s\n", de.name);
//   stat(path, &st);
  
//     exit();
// }

#include "types.h"
#include "stat.h"
#include "user.h"

int
main()
{
  char buf[512];

  if(getcwd(buf, sizeof(buf)) < 0){
    printf(2, "pwd: getcwd failed\n");
    exit();
  }
  printf(1, "%s\n", buf);
  exit();
}

