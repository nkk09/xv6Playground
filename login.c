#include "types.h"
#include "stat.h"
#include "user.h"
#include "fcntl.h"

static void
trim_newline(char *s)
{
  int n = strlen(s);
  if(n > 0 && s[n-1] == '\n')
    s[n-1] = 0;
}

int
main(void)
{
  char user[32];
  char pass[32];
  char *sh_argv[] = { "sh", 0 };

  char *ok_user = "admin";
  char *ok_pass = "1234";

  for(;;){
    printf(1, "login\n");
    printf(1, "username: ");
    gets(user, sizeof(user));
    trim_newline(user);

    printf(1, "password: ");
    gets(pass, sizeof(pass));
    trim_newline(pass);

    if(strcmp(user, ok_user) == 0 && strcmp(pass, ok_pass) == 0)
      break;

    printf(1, "invalid credentials\n");
  }

  exec("sh", sh_argv);
  printf(1, "login: exec sh failed\n");
  exit();
}