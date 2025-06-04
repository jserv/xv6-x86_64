#include "types.h"
#include "defs.h" // Should provide everything needed, including x86_specific.h contents for x86


// Fill memory region with a byte value.
void* memset(void *dst, int c, size_t n)
{
  if ((uintp)dst % 4 == 0 && n % 4 == 0) {
    c &= 0xFF;
    stosl(dst, (c << 24) | (c << 16) | (c << 8) | c, n / 4);
  } else {
    stosb(dst, c, n);
  }
  return dst;
}

// Compare two memory regions.
int memcmp(const void *v1, const void *v2, size_t n)
{
  const uchar *s1;
  const uchar *s2;

  s1 = (const uchar*)v1;
  s2 = (const uchar*)v2;
  while (n-- > 0) {
    if (*s1 != *s2)
      return *s1 - *s2;
    s1++;
    s2++;
  }

  return 0;
}

// Copy memory regions, handling overlap safely.
void* memmove(void *dst, const void *src, size_t n)
{
  const char *s;
  char *d;

  s = (const char*)src;
  d = (char*)dst;
  if (s < d && s + n > d) {
    s += n;
    d += n;
    while (n-- > 0)
      *--d = *--s;
  } else {
    while (n-- > 0)
      *d++ = *s++;
  }

  return dst;
}

// Simple wrapper for memmove to satisfy GCC.
void* memcpy(void *dst, const void *src, size_t n)
{
  return memmove(dst, src, n);
}

// Compare strings up to n characters.
int strncmp(const void *v1, const void *v2, size_t n) // Changed parameters to const void*
{
  const unsigned char *p = v1; // Cast to uchar internally
  const unsigned char *q = v2; // Cast to uchar internally

  while (n > 0 && *p && *p == *q)
    n--, p++, q++;
  if (n == 0)
    return 0;
  return (uchar)*p - (uchar)*q;
}

// Copy string t to s with length limit.
char* strncpy(char *s, const char *t, size_t n)
{
  // Applying standard strncpy logic.
  // The original 's' is returned.
  size_t i;
  for(i = 0; i < n && t[i] != '\0'; i++)
    s[i] = t[i];
  for( ; i < n; i++)
    s[i] = '\0';
  return s;
}

// Copy string and always NUL-terminate.
char* safestrcpy(char *s, const char *t, size_t n)
{
  char *os;

  os = s;
  if(n == 0) // Changed to n == 0 for size_t
    return os;
  while (--n > 0 && (*s++ = *t++) != 0) // n is size_t, --n is fine.
    ;
  *s = 0; // Ensures NUL-termination
  return os;
}

// Return length of string.
int strlen(const char *s)
{
  int n;

  for (n = 0; s[n]; n++)
    ;
  return n;
}



