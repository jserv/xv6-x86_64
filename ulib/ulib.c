#include "types.h"
#include "stat.h"
#include "fcntl.h"
#include "user.h" // user.h includes types.h and syscall declarations
// #include "x86.h" // Should not be needed; low-level functions via syscalls or user.h

char*
strcpy(char *s, const char *t)
{
  char *os;

  os = s;
  while((*s++ = *t++) != 0)
    ;
  return os;
}

int
strcmp(const char *p, const char *q)
{
  while(*p && *p == *q)
    p++, q++;
  return (uchar)*p - (uchar)*q;
}

uint
strlen(const char *s)
{
  int n;

  for(n = 0; s[n]; n++)
    ;
  return n;
}

void*
memset(void *dst, int c, size_t n) // Changed uint n to size_t n
{
  char *cdst = (char *) dst;
  size_t i;
  for(i = 0; i < n; i++){
    cdst[i] = c;
  }
  return dst;
}

char*
strchr(const char *s, char c)
{
  for(; *s; s++)
    if(*s == c)
      return (char*)s;
  return 0;
}

char*
gets(char *buf, size_t max) // Changed int max to size_t max
{
  size_t i; // Changed int i to size_t i
  int cc;
  char c;

  // Ensure max is not 0 to prevent issues with i+1 < max if max is 0.
  // Or ensure loop condition handles max = 0 correctly.
  // If max is 0, i=0, i+1 < 0 is false. Loop doesn't run. Correct.
  // If max is 1, i=0, i+1 < 1 is false. Loop doesn't run. buf[0] = '\0'. Correct.
  for(i=0; i+1 < max; ){ // i is size_t, max is size_t
    cc = read(0, &c, 1); // read expects size_t for count, 1 is fine
    if(cc < 1)
      break;
    buf[i++] = c;
    if(c == '\n' || c == '\r')
      break;
  }
  buf[i] = '\0'; // i is size_t
  return buf;
}

int
stat(const char *n, struct stat *st)
{
  int fd;
  int r;

  fd = open(n, O_RDONLY);
  if(fd < 0)
    return -1;
  r = fstat(fd, st);
  close(fd);
  return r;
}

int
atoi(const char *s)
{
  int n;

  n = 0;
  while('0' <= *s && *s <= '9')
    n = n*10 + *s++ - '0';
  return n;
}

void*
memmove(void *vdst, const void *vsrc, size_t n) // Changed int n to size_t n
{
  char *dst;
  const char *src;
  
  dst = vdst;
  src = vsrc;
  while(n-- > 0)
    *dst++ = *src++;
  return vdst;
}
