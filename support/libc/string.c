/* string.h functions for ZIA Studio programs. Copyright (c) 2026 ZIA TECHNOLOGIES LTD.
 * SPDX-License-Identifier: MIT (see LICENSE). Copied from ZIA Studio's run-time library.
 * Every function is weak: a program may define its own strlen or memcpy and that one is used. */
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>

#define WEAK __attribute__((weak))

WEAK void *memcpy(void *dst, const void *src, size_t n) {
  unsigned char *d = dst;
  const unsigned char *s = src;
  if ((((uintptr_t)d | (uintptr_t)s) & 3u) == 0) {
    while (n >= 4) {
      *(uint32_t *)(void *)d = *(const uint32_t *)(const void *)s;
      d += 4;
      s += 4;
      n -= 4;
    }
  }
  while (n--) *d++ = *s++;
  return dst;
}

WEAK void *memmove(void *dst, const void *src, size_t n) {
  unsigned char *d = dst;
  const unsigned char *s = src;
  if (d == s || n == 0) return dst;
  if (d < s || d >= s + n) return memcpy(dst, src, n);
  d += n;
  s += n;
  while (n--) *--d = *--s;
  return dst;
}

WEAK void *memset(void *dst, int c, size_t n) {
  unsigned char *d = dst;
  unsigned char b = (unsigned char)c;
  if (((uintptr_t)d & 3u) == 0) {
    uint32_t w = b * 0x01010101u;
    while (n >= 4) {
      *(uint32_t *)(void *)d = w;
      d += 4;
      n -= 4;
    }
  }
  while (n--) *d++ = b;
  return dst;
}

WEAK int memcmp(const void *a, const void *b, size_t n) {
  const unsigned char *x = a, *y = b;
  for (; n; n--, x++, y++)
    if (*x != *y) return *x - *y;
  return 0;
}

WEAK void *memchr(const void *s, int c, size_t n) {
  const unsigned char *p = s;
  for (; n; n--, p++)
    if (*p == (unsigned char)c) return (void *)p;
  return NULL;
}

WEAK size_t strlen(const char *s) {
  const char *p = s;
  while (*p) p++;
  return (size_t)(p - s);
}

WEAK size_t strnlen(const char *s, size_t max) {
  size_t n = 0;
  while (n < max && s[n]) n++;
  return n;
}

WEAK char *strcpy(char *dst, const char *src) {
  char *d = dst;
  while ((*d++ = *src++)) {
  }
  return dst;
}

WEAK char *strncpy(char *dst, const char *src, size_t n) {
  size_t i = 0;
  for (; i < n && src[i]; i++) dst[i] = src[i];
  for (; i < n; i++) dst[i] = 0;
  return dst;
}

WEAK char *strcat(char *dst, const char *src) {
  strcpy(dst + strlen(dst), src);
  return dst;
}

WEAK char *strncat(char *dst, const char *src, size_t n) {
  char *d = dst + strlen(dst);
  while (n-- && *src) *d++ = *src++;
  *d = 0;
  return dst;
}

WEAK int strcmp(const char *a, const char *b) {
  while (*a && *a == *b) a++, b++;
  return (unsigned char)*a - (unsigned char)*b;
}

WEAK int strncmp(const char *a, const char *b, size_t n) {
  for (; n; n--, a++, b++) {
    if (*a != *b || !*a) return (unsigned char)*a - (unsigned char)*b;
  }
  return 0;
}

static int lower(int c) { return c >= 'A' && c <= 'Z' ? c + 32 : c; }

WEAK int strcasecmp(const char *a, const char *b) {
  while (*a && lower((unsigned char)*a) == lower((unsigned char)*b)) a++, b++;
  return lower((unsigned char)*a) - lower((unsigned char)*b);
}

WEAK int strncasecmp(const char *a, const char *b, size_t n) {
  for (; n; n--, a++, b++) {
    int x = lower((unsigned char)*a), y = lower((unsigned char)*b);
    if (x != y || !x) return x - y;
  }
  return 0;
}

WEAK char *strchr(const char *s, int c) {
  for (;; s++) {
    if (*s == (char)c) return (char *)s;
    if (!*s) return NULL;
  }
}

WEAK char *strrchr(const char *s, int c) {
  const char *found = NULL;
  for (;; s++) {
    if (*s == (char)c) found = s;
    if (!*s) return (char *)found;
  }
}

WEAK char *strstr(const char *h, const char *n) {
  size_t len = strlen(n);
  if (!len) return (char *)h;
  for (; *h; h++)
    if (*h == *n && !strncmp(h, n, len)) return (char *)h;
  return NULL;
}

WEAK size_t strspn(const char *s, const char *accept) {
  size_t n = 0;
  while (s[n] && strchr(accept, s[n])) n++;
  return n;
}

WEAK size_t strcspn(const char *s, const char *reject) {
  size_t n = 0;
  while (s[n] && !strchr(reject, s[n])) n++;
  return n;
}

WEAK char *strpbrk(const char *s, const char *accept) {
  s += strcspn(s, accept);
  return *s ? (char *)s : NULL;
}

WEAK char *strtok_r(char *s, const char *delim, char **save) {
  if (!s) s = *save;
  if (!s) return NULL;
  s += strspn(s, delim);
  if (!*s) {
    *save = NULL;
    return NULL;
  }
  char *end = s + strcspn(s, delim);
  if (*end) {
    *end = 0;
    *save = end + 1;
  } else {
    *save = NULL;
  }
  return s;
}

WEAK char *strtok(char *s, const char *delim) {
  static char *save;
  return strtok_r(s, delim, &save);
}

WEAK char *strdup(const char *s) {
  size_t n = strlen(s) + 1;
  char *p = malloc(n);
  return p ? memcpy(p, s, n) : NULL;
}

WEAK char *strerror(int err) {
  switch (err) {
    case 0: return "no error";
    case 12: return "out of memory";
    case 22: return "invalid argument";
    case 33: return "argument out of domain";
    case 34: return "result out of range";
    default: return "error";
  }
}

/* Names the compiler uses for copies and fills (Arm run-time ABI). */
WEAK void __aeabi_memcpy(void *d, const void *s, size_t n) { memcpy(d, s, n); }
WEAK void __aeabi_memcpy4(void *d, const void *s, size_t n) { memcpy(d, s, n); }
WEAK void __aeabi_memcpy8(void *d, const void *s, size_t n) { memcpy(d, s, n); }
WEAK void __aeabi_memmove(void *d, const void *s, size_t n) { memmove(d, s, n); }
WEAK void __aeabi_memmove4(void *d, const void *s, size_t n) { memmove(d, s, n); }
WEAK void __aeabi_memmove8(void *d, const void *s, size_t n) { memmove(d, s, n); }
WEAK void __aeabi_memset(void *d, size_t n, int c) { memset(d, c, n); }
WEAK void __aeabi_memset4(void *d, size_t n, int c) { memset(d, c, n); }
WEAK void __aeabi_memset8(void *d, size_t n, int c) { memset(d, c, n); }
WEAK void __aeabi_memclr(void *d, size_t n) { memset(d, 0, n); }
WEAK void __aeabi_memclr4(void *d, size_t n) { memset(d, 0, n); }
WEAK void __aeabi_memclr8(void *d, size_t n) { memset(d, 0, n); }
