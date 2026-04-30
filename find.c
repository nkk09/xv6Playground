#include "types.h"
#include "stat.h"
#include "user.h"
#include "fs.h"
#include "util.h"

#define MAX_RESULTS 256

static char results[MAX_RESULTS][512];
static int result_count = 0;

static char *
namepart(char *path)
{
  char *p;

  for(p = path + strlen(path); p >= path && *p != '/'; p--)
    ;
  return p + 1;
}

static void
add_result(char *path)
{
  if(result_count >= MAX_RESULTS){
    printf(1, "find: too many results\n");
    return;
  }
  strcpy(results[result_count], path);
  result_count++;
}

static void
find(char *path, char *pattern)
{
  char buf[512];
  char name[DIRSIZ + 1];
  char *p;
  int fd;
  struct stat st;
  struct dirent de;

  if(stat(path, &st) < 0){
    printf(1, "find: cannot stat %s\n", path);
    return;
  }

  if(match(pattern, namepart(path)))
    add_result(path);

  if(st.type != T_DIR)
    return;

  if(strlen(path) + 1 + DIRSIZ + 1 > sizeof(buf)){
    printf(1, "find: path too long\n");
    return;
  }

  if((fd = open(path, 0)) < 0){
    printf(1, "find: cannot open %s\n", path);
    return;
  }

  strcpy(buf, path);
  p = buf + strlen(buf);
  *p++ = '/';

  while(read(fd, &de, sizeof(de)) == sizeof(de)){
    if(de.inum == 0)
      continue;

    memmove(name, de.name, DIRSIZ);
    name[DIRSIZ] = 0;

    if(strcmp(name, ".") == 0 || strcmp(name, "..") == 0)
      continue;

    memmove(p, name, DIRSIZ);
    p[DIRSIZ] = 0;

    if(stat(buf, &st) < 0){
      printf(1, "find: cannot stat %s\n", buf);
      continue;
    }

    if(match(pattern, name))
      add_result(buf);

    if(st.type == T_DIR)
      find(buf, pattern);
  }

  close(fd);
}

int
main(int argc, char *argv[])
{
  char *pattern;
  char *directory;
  int i;

  if(argc < 2 || argc > 3){
    printf(2, "usage: find <filename> [directory]\n");
    exit();
  }

  pattern = argv[1];
  directory = argc == 3 ? argv[2] : ".";

  find(directory, pattern);

  if(result_count == 0){
    printf(1, "No matching file found\n");
  } else {
    for(i = 0; i < result_count; i++){
      printf(1, "%s\n", results[i]);
    }
  }

  exit();
}
