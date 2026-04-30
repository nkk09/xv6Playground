#ifndef UTIL_H
#define UTIL_H

// Simple glob pattern matcher supporting * and ?
static inline int
match(char *pattern, char *name)
{
  if(*pattern == '\0')
    return *name == '\0';

  if(*pattern == '*')
    return match(pattern + 1, name) || (*name && match(pattern, name + 1));

  if(*pattern == '?')
    return *name && match(pattern + 1, name + 1);

  if(*pattern == *name)
    return match(pattern + 1, name + 1);

  return 0;
}

#endif // UTIL_H
