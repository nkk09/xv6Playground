#include "types.h"
#include "stat.h"
#include "user.h"

#define MAXLINES 200
#define MAXBUF   16384

static char  buf1[MAXBUF];
static char  buf2[MAXBUF];
static char *lines1[MAXLINES], *lines2[MAXLINES];
static int   lens1[MAXLINES],   lens2[MAXLINES];
static int   n1, n2;

// LCS DP table: dp[i][j] = LCS length of first i lines of file1, first j of file2
static short dp[MAXLINES+1][MAXLINES+1];

// Collected edit ops in reverse order (printed forward)
static char ops[MAXLINES*2];
static int  src[MAXLINES*2];   // index into lines1 ('-') or lines2 ('+')
static int  nops;

static int
readall(int fd, char *buf, int max)
{
  int n, tot = 0;
  while((n = read(fd, buf + tot, max - tot - 1)) > 0)
    tot += n;
  buf[tot] = '\0';
  return tot;
}

static int
splitlines(char *buf, int len, char **lp, int *ll, int max)
{
  int n = 0, i = 0, j, linelen;
  while(i < len && n < max){
    lp[n] = buf + i;
    for(j = i; j < len && buf[j] != '\n'; j++)
      ;
    linelen = j - i;
    if(linelen > 0 && buf[i + linelen - 1] == '\r')
      linelen--;           // strip \r so \r\n files compare equal to \n files
    ll[n++] = linelen;
    i = j + 1;
  }
  return n;
}

static int
lineq(int i, int j)
{
  int k;
  if(lens1[i] != lens2[j])
    return 0;
  for(k = 0; k < lens1[i]; k++)
    if(lines1[i][k] != lines2[j][k])
      return 0;
  return 1;
}

static void
buildlcs(void)
{
  int i, j;
  for(i = 0; i <= n1; i++) dp[i][0] = 0;
  for(j = 0; j <= n2; j++) dp[0][j] = 0;
  for(i = 1; i <= n1; i++)
    for(j = 1; j <= n2; j++)
      if(lineq(i-1, j-1))
        dp[i][j] = dp[i-1][j-1] + 1;
      else
        dp[i][j] = dp[i-1][j] > dp[i][j-1] ? dp[i-1][j] : dp[i][j-1];
}

// Walk the DP table backward from (n1,n2) to (0,0), recording '-' and '+'
// operations. Common lines are silently skipped.
static void
collectops(void)
{
  int i = n1, j = n2;
  nops = 0;
  while(i > 0 || j > 0){
    if(i > 0 && j > 0 && lineq(i-1, j-1)){
      i--; j--;
    } else if(j > 0 && (i == 0 || dp[i][j-1] >= dp[i-1][j])){
      ops[nops] = '+';
      src[nops++] = --j;
    } else {
      ops[nops] = '-';
      src[nops++] = --i;
    }
  }
}

static void
writeline(char prefix, char *line, int len)
{
  char hdr[2];
  hdr[0] = prefix; hdr[1] = ' ';
  write(1, hdr, 2);
  write(1, line, len);
  write(1, "\n", 1);
}

static void
printdiff(char *f1, char *f2)
{
  int k, changed = 0;
  for(k = 0; k < nops; k++)
    if(ops[k] != '='){ changed = 1; break; }

  if(!changed){
    printf(1, "Files %s and %s are identical\n", f1, f2);
    return;
  }

  printf(1, "--- %s\n", f1);
  printf(1, "+++ %s\n", f2);

  for(k = nops - 1; k >= 0; k--){
    if(ops[k] == '-')
      writeline('-', lines1[src[k]], lens1[src[k]]);
    else
      writeline('+', lines2[src[k]], lens2[src[k]]);
  }
}

int
main(int argc, char *argv[])
{
  int fd1, fd2, len1, len2;

  if(argc != 3){
    printf(2, "usage: diff file1 file2\n");
    exit();
  }

  fd1 = open(argv[1], 0);
  if(fd1 < 0){
    printf(2, "diff: cannot open %s\n", argv[1]);
    exit();
  }
  fd2 = open(argv[2], 0);
  if(fd2 < 0){
    printf(2, "diff: cannot open %s\n", argv[2]);
    close(fd1);
    exit();
  }

  len1 = readall(fd1, buf1, MAXBUF);
  len2 = readall(fd2, buf2, MAXBUF);
  close(fd1);
  close(fd2);

  n1 = splitlines(buf1, len1, lines1, lens1, MAXLINES);
  n2 = splitlines(buf2, len2, lines2, lens2, MAXLINES);

  buildlcs();
  collectops();
  printdiff(argv[1], argv[2]);

  exit();
}
