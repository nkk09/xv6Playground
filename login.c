#include "types.h"
#include "stat.h"
#include "user.h"
#include "fcntl.h"

static int
is_space(char c)
{
  return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

static void
trim_newline(char *s)
{
  int n = strlen(s);
  if(n > 0 && s[n-1] == '\n')
    s[n-1] = 0;
}

static int
parse_credential_line(char *line, char *user, int usz, char *pass, int psz)
{
  int i = 0;
  int j = 0;

  while(line[i] && is_space(line[i]))
    i++;

  if(line[i] == 0 || line[i] == '#')
    return 0;

  while(line[i] && !is_space(line[i])){
    if(j + 1 >= usz)
      return -1;
    user[j++] = line[i++];
  }
  user[j] = 0;

  while(line[i] && is_space(line[i]))
    i++;

  if(line[i] == 0)
    return -1;

  j = 0;
  while(line[i] && !is_space(line[i])){
    if(j + 1 >= psz)
      return -1;
    pass[j++] = line[i++];
  }
  pass[j] = 0;
  return 1;
}

static int
is_allowed_login(char *input_user, char *input_pass)
{
  int fd;
  int n;
  int i;
  int start;
  char data[1024];
  char line[128];
  char file_user[32];
  char file_pass[32];

  fd = open("secrets.txt", O_RDONLY);
  if(fd < 0)
    return 0;

  n = read(fd, data, sizeof(data) - 1);
  close(fd);
  if(n <= 0)
    return 0;

  data[n] = 0;
  i = 0;
  while(i < n){
    int k;
    int len;
    int status;

    start = i;
    while(i < n && data[i] != '\n')
      i++;

    len = i - start;
    if(len > 0 && len < sizeof(line)){
      for(k = 0; k < len; k++)
        line[k] = data[start + k];
      line[len] = 0;

      status = parse_credential_line(line, file_user, sizeof(file_user),
                                     file_pass, sizeof(file_pass));
      if(status > 0 && strcmp(input_user, file_user) == 0 &&
         strcmp(input_pass, file_pass) == 0)
        return 1;
    }

    if(i < n && data[i] == '\n')
      i++;
  }

  return 0;
}

int
main(void)
{
  char user[32];
  char pass[32];
  char *sh_argv[] = { "sh", 0 };

  for(;;){
    printf(1, "login\n");
    printf(1, "username: ");
    gets(user, sizeof(user));
    trim_newline(user);

    printf(1, "password: ");
    gets(pass, sizeof(pass));
    trim_newline(pass);

    if(is_allowed_login(user, pass))
      break;

    printf(1, "invalid credentials\n");
  }

  exec("sh", sh_argv);
  printf(1, "login: exec sh failed\n");
  exit();
}