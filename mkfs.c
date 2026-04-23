#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <assert.h>

#define stat xv6_stat  // avoid clash with host struct stat
#include "types.h"
#include "fs.h"
#include "stat.h"
#include "param.h"

#ifndef static_assert
#define static_assert(a, b) do { switch (0) case 0: case (a): ; } while (0)
#endif

#define NINODES 200

// Disk layout:
// [ boot block | sb block | log | inode blocks | free bit map | data blocks ]

int nbitmap = FSSIZE/(BSIZE*8) + 1;
int ninodeblocks = NINODES / IPB + 1;
int nlog = LOGSIZE;
int nmeta;    // Number of meta blocks (boot, sb, nlog, inode, bitmap)
int nblocks;  // Number of data blocks

int fsfd;
struct superblock sb;
char zeroes[BSIZE];
uint freeinode = 1;
uint freeblock;


void balloc(int);
void wsect(uint, void*);
void winode(uint, struct dinode*);
void rinode(uint inum, struct dinode *ip);
void rsect(uint sec, void *buf);
uint ialloc(ushort type);
void iappend(uint inum, void *p, int n);
void iread(uint inum, uint off, void *p, int n);
int dirlookup(uint dirino, const char *name, uint *inum);
void dirlink(uint dirino, const char *name, uint inum);
uint mkdir_if_needed(uint parentino, const char *name);
void add_file_from_host(uint parentino, const char *name, const char *hostpath);

// convert to intel byte order
ushort
xshort(ushort x)
{
  ushort y;
  uchar *a = (uchar*)&y;
  a[0] = x;
  a[1] = x >> 8;
  return y;
}

uint
xint(uint x)
{
  uint y;
  uchar *a = (uchar*)&y;
  a[0] = x;
  a[1] = x >> 8;
  a[2] = x >> 16;
  a[3] = x >> 24;
  return y;
}

int
main(int argc, char *argv[])
{
  int i;
  uint rootino, off;
  struct dirent de;
  struct dinode din;


  static_assert(sizeof(int) == 4, "Integers must be 4 bytes!");

  if(argc < 2){
    fprintf(stderr, "Usage: mkfs fs.img files...\n");
    exit(1);
  }

  assert((BSIZE % sizeof(struct dinode)) == 0);
  assert((BSIZE % sizeof(struct dirent)) == 0);

  fsfd = open(argv[1], O_RDWR|O_CREAT|O_TRUNC, 0666);
  if(fsfd < 0){
    perror(argv[1]);
    exit(1);
  }

  // 1 fs block = 1 disk sector
  nmeta = 2 + nlog + ninodeblocks + nbitmap;
  nblocks = FSSIZE - nmeta;

  sb.size = xint(FSSIZE);
  sb.nblocks = xint(nblocks);
    char buf[BSIZE];
  sb.ninodes = xint(NINODES);
  sb.nlog = xint(nlog);
  sb.logstart = xint(2);
  sb.inodestart = xint(2+nlog);
  sb.bmapstart = xint(2+nlog+ninodeblocks);

  printf("nmeta %d (boot, super, log blocks %u inode blocks %u, bitmap blocks %u) blocks %d total %d\n",
         nmeta, nlog, ninodeblocks, nbitmap, nblocks, FSSIZE);

  freeblock = nmeta;     // the first free block that we can allocate

  for(i = 0; i < FSSIZE; i++)
    wsect(i, zeroes);

  memset(buf, 0, sizeof(buf));
  memmove(buf, &sb, sizeof(sb));
  wsect(1, buf);

  rootino = ialloc(T_DIR);
  assert(rootino == ROOTINO);

  bzero(&de, sizeof(de));
  de.inum = xshort(rootino);
  strcpy(de.name, ".");
  iappend(rootino, &de, sizeof(de));

  bzero(&de, sizeof(de));
  de.inum = xshort(rootino);
  strcpy(de.name, "..");
  iappend(rootino, &de, sizeof(de));

  for(i = 2; i < argc; i++){
    char fspath[512];
    char *component, *next, *saveptr;
    uint parentino;

    if(strlen(argv[i]) >= sizeof(fspath)){
      fprintf(stderr, "mkfs: path too long: %s\n", argv[i]);
      exit(1);
    }

    strncpy(fspath, argv[i], sizeof(fspath));
    fspath[sizeof(fspath) - 1] = '\0';

    // Keep historic behavior for flat user programs like _cat.
    if(index(fspath, '/') == 0 && fspath[0] == '_')
      memmove(fspath, fspath + 1, strlen(fspath));

    component = strtok_r(fspath, "/", &saveptr);
    if(component == 0)
      continue;

    parentino = rootino;
    while(component){
      next = strtok_r(0, "/", &saveptr);
      if(next == 0){
        add_file_from_host(parentino, component, argv[i]);
        break;
      }
      parentino = mkdir_if_needed(parentino, component);
      component = next;
    }
  }

  // fix size of root inode dir
  rinode(rootino, &din);
  off = xint(din.size);
  off = ((off/BSIZE) + 1) * BSIZE;
  din.size = xint(off);
  winode(rootino, &din);

  balloc(freeblock);

  exit(0);
}

void
wsect(uint sec, void *buf)
{
  if(lseek(fsfd, sec * BSIZE, 0) != sec * BSIZE){
    perror("lseek");
    exit(1);
  }
  if(write(fsfd, buf, BSIZE) != BSIZE){
    perror("write");
    exit(1);
  }
}

void
winode(uint inum, struct dinode *ip)
{
  char buf[BSIZE];
  uint bn;
  struct dinode *dip;

  bn = IBLOCK(inum, sb);
  rsect(bn, buf);
  dip = ((struct dinode*)buf) + (inum % IPB);
  *dip = *ip;
  wsect(bn, buf);
}

void
rinode(uint inum, struct dinode *ip)
{
  char buf[BSIZE];
  uint bn;
  struct dinode *dip;

  bn = IBLOCK(inum, sb);
  rsect(bn, buf);
  dip = ((struct dinode*)buf) + (inum % IPB);
  *ip = *dip;
}

void
rsect(uint sec, void *buf)
{
  if(lseek(fsfd, sec * BSIZE, 0) != sec * BSIZE){
    perror("lseek");
    exit(1);
  }
  if(read(fsfd, buf, BSIZE) != BSIZE){
    perror("read");
    exit(1);
  }
}

uint
  #define min(a, b) ((a) < (b) ? (a) : (b))
ialloc(ushort type)
{
  uint inum = freeinode++;
  struct dinode din;

  bzero(&din, sizeof(din));
  din.type = xshort(type);
  din.nlink = xshort(1);
  din.size = xint(0);
  winode(inum, &din);
  return inum;
}

#define min(a, b) ((a) < (b) ? (a) : (b))

void
iread(uint inum, uint off, void *xp, int n)
{
  char *p = (char*)xp;
  struct dinode din;
  char buf[BSIZE];
  uint indirect[NINDIRECT];
  uint fbn, n1, x;

  rinode(inum, &din);
  assert(off + n <= xint(din.size));
  while(n > 0){
    fbn = off / BSIZE;
    assert(fbn < MAXFILE);
    if(fbn < NDIRECT){
      x = xint(din.addrs[fbn]);
    } else {
      rsect(xint(din.addrs[NDIRECT]), (char*)indirect);
      x = xint(indirect[fbn - NDIRECT]);
    }
    assert(x != 0);
    n1 = min(n, (fbn + 1) * BSIZE - off);
    rsect(x, buf);
    bcopy(buf + off - (fbn * BSIZE), p, n1);
    n -= n1;
    off += n1;
    p += n1;
  }
}

int
dirlookup(uint dirino, const char *name, uint *inum)
{
  struct dinode din;
  struct dirent de;
  uint off;

  rinode(dirino, &din);
  assert(xshort(din.type) == T_DIR);
  for(off = 0; off + sizeof(de) <= xint(din.size); off += sizeof(de)){
    iread(dirino, off, &de, sizeof(de));
    if(de.inum == 0)
      continue;
    if(strncmp(name, de.name, DIRSIZ) == 0){
      *inum = xshort(de.inum);
      return 1;
    }
  }
  return 0;
}

void
dirlink(uint dirino, const char *name, uint inum)
{
  struct dirent de;

  if(strlen(name) >= DIRSIZ){
    fprintf(stderr, "mkfs: name too long: %s\n", name);
    exit(1);
  }

  bzero(&de, sizeof(de));
  de.inum = xshort(inum);
  strncpy(de.name, name, DIRSIZ);
  iappend(dirino, &de, sizeof(de));
}

uint
mkdir_if_needed(uint parentino, const char *name)
{
  uint inum;
  struct dirent de;
  struct dinode din;

  if(dirlookup(parentino, name, &inum)){
    rinode(inum, &din);
    if(xshort(din.type) != T_DIR){
      fprintf(stderr, "mkfs: %s exists but is not a directory\n", name);
      exit(1);
    }
    return inum;
  }

  inum = ialloc(T_DIR);

  bzero(&de, sizeof(de));
  de.inum = xshort(inum);
  strcpy(de.name, ".");
  iappend(inum, &de, sizeof(de));

  bzero(&de, sizeof(de));
  de.inum = xshort(parentino);
  strcpy(de.name, "..");
  iappend(inum, &de, sizeof(de));

  dirlink(parentino, name, inum);
  return inum;
}

void
add_file_from_host(uint parentino, const char *name, const char *hostpath)
{
  int cc, fd;
  uint inum;
  uint existing;
  char buf[BSIZE];

  if(dirlookup(parentino, name, &existing)){
    fprintf(stderr, "mkfs: duplicate path entry: %s\n", hostpath);
    exit(1);
  }

  fd = open(hostpath, 0);
  if(fd < 0){
    perror(hostpath);
    exit(1);
  }

  inum = ialloc(T_FILE);
  dirlink(parentino, name, inum);

  while((cc = read(fd, buf, sizeof(buf))) > 0)
    iappend(inum, buf, cc);

  close(fd);
}

void
balloc(int used)
{
  uchar buf[BSIZE];
  int i;

  printf("balloc: first %d blocks have been allocated\n", used);
  assert(used < BSIZE*8);
  bzero(buf, BSIZE);
  for(i = 0; i < used; i++){
    buf[i/8] = buf[i/8] | (0x1 << (i%8));
  }
  printf("balloc: write bitmap block at sector %d\n", sb.bmapstart);
  wsect(sb.bmapstart, buf);
}

void
iappend(uint inum, void *xp, int n)
{
  char *p = (char*)xp;
  uint fbn, off, n1;
  struct dinode din;
  char buf[BSIZE];
  uint indirect[NINDIRECT];
  uint x;

  rinode(inum, &din);
  off = xint(din.size);
  // printf("append inum %d at off %d sz %d\n", inum, off, n);
  while(n > 0){
    fbn = off / BSIZE;
    assert(fbn < MAXFILE);
    if(fbn < NDIRECT){
      if(xint(din.addrs[fbn]) == 0){
        din.addrs[fbn] = xint(freeblock++);
      }
      x = xint(din.addrs[fbn]);
    } else {
      if(xint(din.addrs[NDIRECT]) == 0){
        din.addrs[NDIRECT] = xint(freeblock++);
      }
      rsect(xint(din.addrs[NDIRECT]), (char*)indirect);
      if(indirect[fbn - NDIRECT] == 0){
        indirect[fbn - NDIRECT] = xint(freeblock++);
        wsect(xint(din.addrs[NDIRECT]), (char*)indirect);
      }
      x = xint(indirect[fbn-NDIRECT]);
    }
    n1 = min(n, (fbn + 1) * BSIZE - off);
    rsect(x, buf);
    bcopy(p, buf + off - (fbn * BSIZE), n1);
    wsect(x, buf);
    n -= n1;
    off += n1;
    p += n1;
  }
  din.size = xint(off);
  winode(inum, &din);
}
