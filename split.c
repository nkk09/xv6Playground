#include "types.h"
#include "stat.h"
#include "user.h"
#include "fcntl.h"
#include "fs.h"

#define OUTNAME_LEN (DIRSIZ + 1)
#define SUFFIX_LEN 4
#define MAX_PREFIX_LEN (DIRSIZ - SUFFIX_LEN)

static int
min(int a, int b)
{
  return a < b ? a : b;
}

static int
build_outname(char *prefix, int idx, char *out)
{
  int plen;

  if(idx < 1 || idx > 9999)
    return -1;

  plen = strlen(prefix);
  memmove(out, prefix, plen);

  out[plen + 0] = '0' + (idx / 1000) % 10;
  out[plen + 1] = '0' + (idx / 100) % 10;
  out[plen + 2] = '0' + (idx / 10) % 10;
  out[plen + 3] = '0' + idx % 10;
  out[plen + 4] = '\0';
  return 0;
}

static void
build_prefix(char *path, char *prefix)
{
  char *base, *dot;
  int i, len;

  base = path + strlen(path);
  while(base >= path && *base != '/')
    base--;
  base++;

  len = strlen(base);
  dot = 0;
  for(i = 0; i < len; i++){
    if(base[i] == '.')
      dot = &base[i];
  }
  if(dot != 0 && dot != base)
    len = dot - base;

  if(len > MAX_PREFIX_LEN)
    len = MAX_PREFIX_LEN;

  if(len <= 0){
    prefix[0] = 'x';
    prefix[1] = '\0';
    return;
  }

  memmove(prefix, base, len);
  prefix[len] = '\0';
}

int
main(int argc, char *argv[])
{
  int infd, outfd, chunk_size, chunk_idx;
  int nread, nwritten, remaining;
  char buf[512];
  char outname[OUTNAME_LEN];
  char prefix[MAX_PREFIX_LEN + 1];

  if(argc != 3){
    printf(2, "usage: split <filepath> <chunk_size>\n");
    exit();
  }

  chunk_size = atoi(argv[2]);
  if(chunk_size <= 0){
    printf(2, "split: chunk_size must be > 0\n");
    exit();
  }

  infd = open(argv[1], O_RDONLY);
  if(infd < 0){
    printf(2, "split: cannot open %s\n", argv[1]);
    exit();
  }

  build_prefix(argv[1], prefix);
  chunk_idx = 1;
  for(;;){
    outfd = -1;
    remaining = chunk_size;

    while(remaining > 0){
      nread = read(infd, buf, min(sizeof(buf), remaining));
      if(nread < 0){
        printf(2, "split: read error\n");
        if(outfd >= 0)
          close(outfd);
        close(infd);
        exit();
      }
      if(nread == 0)
        break;

      if(outfd < 0){
        if(build_outname(prefix, chunk_idx, outname) < 0){
          printf(2, "split: too many output chunks\n");
          close(infd);
          exit();
        }
        unlink(outname);
        outfd = open(outname, O_CREATE | O_WRONLY);
        if(outfd < 0){
          printf(2, "split: cannot create %s\n", outname);
          close(infd);
          exit();
        }
      }

      nwritten = write(outfd, buf, nread);
      if(nwritten != nread){
        printf(2, "split: write error on %s\n", outname);
        close(outfd);
        close(infd);
        exit();
      }

      remaining -= nread;
    }

    if(outfd < 0)
      break;

    close(outfd);
    chunk_idx++;
  }

  close(infd);
  exit();
}
