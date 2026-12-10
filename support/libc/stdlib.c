/* stdlib.h functions for ZIA Studio programs. Copyright (c) 2026 ZIA TECHNOLOGIES LTD.
 * SPDX-License-Identifier: MIT (see LICENSE). Copied from ZIA Studio's run-time library.
 * Every function is weak, so a program may bring its own. */
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <limits.h>

#define WEAK __attribute__((weak))

__attribute__((weak)) int errno;

WEAK int abs(int x) { return x < 0 ? -x : x; }
WEAK long labs(long x) { return x < 0 ? -x : x; }
WEAK long long llabs(long long x) { return x < 0 ? -x : x; }
WEAK div_t div(int n, int d) { div_t r = {n / d, n % d}; return r; }
WEAK ldiv_t ldiv(long n, long d) { ldiv_t r = {n / d, n % d}; return r; }
WEAK lldiv_t lldiv(long long n, long long d) { lldiv_t r = {n / d, n % d}; return r; }

static int is_space(int c) { return c == ' ' || (c >= '\t' && c <= '\r'); }

static int digit_value(int c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'z') return c - 'a' + 10;
  if (c >= 'A' && c <= 'Z') return c - 'A' + 10;
  return 99;
}

/* Shared by the strto* functions: reads an unsigned number, sets *neg for a leading minus and *over when it
 * does not fit in unsigned long long. */
static unsigned long long read_number(const char *s, char **end, int base, int *neg, int *any, int *over) {
  const char *p = s;
  unsigned long long v = 0;
  *neg = 0;
  *any = 0;
  *over = 0;
  while (is_space((unsigned char)*p)) p++;
  if (*p == '+' || *p == '-') *neg = *p++ == '-';
  if ((base == 0 || base == 16) && p[0] == '0' && (p[1] == 'x' || p[1] == 'X') && digit_value((unsigned char)p[2]) < 16) {
    p += 2;
    base = 16;
  } else if (base == 0 && p[0] == '0' && (p[1] == 'b' || p[1] == 'B') && digit_value((unsigned char)p[2]) < 2) {
    p += 2;
    base = 2;
  } else if (base == 0) {
    base = p[0] == '0' ? 8 : 10;
  }
  for (;; p++) {
    int d = digit_value((unsigned char)*p);
    if (d >= base) break;
    if (v > (ULLONG_MAX - (unsigned)d) / (unsigned)base) *over = 1;
    else v = v * (unsigned)base + (unsigned)d;
    *any = 1;
  }
  if (end) *end = (char *)(*any ? p : s);
  return v;
}

/* A signed result from -max-1 to max; outside that the nearest end and errno = ERANGE (C standard 7.22.1.4). */
static long long signed_result(unsigned long long v, int neg, int over, unsigned long long max) {
  if (!neg && (over || v > max)) {
    errno = ERANGE;
    return (long long)max;
  }
  if (neg && (over || v > max + 1)) {
    errno = ERANGE;
    return -(long long)max - 1;
  }
  return neg ? (long long)(0 - v) : (long long)v;
}

/* An unsigned result up to max; more is max and errno = ERANGE. A minus turns the value around, as in C. */
static unsigned long long unsigned_result(unsigned long long v, int neg, int over, unsigned long long max) {
  if (over || v > max) {
    errno = ERANGE;
    return max;
  }
  return neg ? (0 - v) & max : v;
}

WEAK long long strtoll(const char *s, char **end, int base) {
  int neg, any, over;
  unsigned long long v = read_number(s, end, base, &neg, &any, &over);
  return signed_result(v, neg, over, LLONG_MAX);
}
WEAK unsigned long long strtoull(const char *s, char **end, int base) {
  int neg, any, over;
  unsigned long long v = read_number(s, end, base, &neg, &any, &over);
  return unsigned_result(v, neg, over, ULLONG_MAX);
}
WEAK long strtol(const char *s, char **end, int base) {
  int neg, any, over;
  unsigned long long v = read_number(s, end, base, &neg, &any, &over);
  return (long)signed_result(v, neg, over, LONG_MAX);
}
WEAK unsigned long strtoul(const char *s, char **end, int base) {
  int neg, any, over;
  unsigned long long v = read_number(s, end, base, &neg, &any, &over);
  return (unsigned long)unsigned_result(v, neg, over, ULONG_MAX);
}
WEAK int atoi(const char *s) { return (int)strtol(s, NULL, 10); }
WEAK long atol(const char *s) { return strtol(s, NULL, 10); }
WEAK long long atoll(const char *s) { return strtoll(s, NULL, 10); }

/* The digits are read as a whole number (the first 19 count) and a power of ten, so "0.1e309" is 1e308, not
 * 0.1 times infinity. Too large: HUGE_VAL and errno = ERANGE. */
WEAK double strtod(const char *s, char **end) {
  const char *p = s;
  unsigned long long m = 0;
  int digits = 0, exp10 = 0, neg = 0, any = 0;
  while (is_space((unsigned char)*p)) p++;
  if (*p == '+' || *p == '-') neg = *p++ == '-';
  for (; *p >= '0' && *p <= '9'; p++, any = 1) {
    if (digits < 19) {
      m = m * 10 + (unsigned)(*p - '0');
      if (m) digits++;
    } else {
      exp10++;
    }
  }
  if (*p == '.') {
    for (p++; *p >= '0' && *p <= '9'; p++, any = 1) {
      if (digits < 19) {
        m = m * 10 + (unsigned)(*p - '0');
        if (m) digits++;
        exp10--;
      }
    }
  }
  if (any && (*p == 'e' || *p == 'E')) {
    const char *q = p + 1;
    int eneg = 0, e = 0;
    if (*q == '+' || *q == '-') eneg = *q++ == '-';
    if (*q >= '0' && *q <= '9') {
      for (; *q >= '0' && *q <= '9'; q++) {
        if (e < 100000) e = e * 10 + (*q - '0');
      }
      p = q;
      exp10 += eneg ? -e : e;
    }
  }
  if (end) *end = (char *)(any ? p : s);
  double v = (double)m;
  if (m && exp10 > 0) {
    while (exp10 >= 22 && v < __builtin_huge_val()) {
      v *= 1e22;
      exp10 -= 22;
    }
    while (exp10-- > 0 && v < __builtin_huge_val()) v *= 10;
    if (v == __builtin_huge_val()) {
      errno = ERANGE;
      v = __builtin_huge_val();
    }
  } else if (m && exp10 < 0) {
    while (exp10 <= -22 && v != 0) {
      v /= 1e22;
      exp10 += 22;
    }
    while (exp10++ < 0) v /= 10;
  }
  return neg ? -v : v;
}
WEAK float strtof(const char *s, char **end) { return (float)strtod(s, end); }
WEAK double atof(const char *s) { return strtod(s, NULL); }

/* ---------------------------------------------------------------- heap
 * A simple first-fit allocator over the heap area the linker script reserves (heapBytes in the build
 * settings). Each block starts with its size; free blocks are kept in a list in address order. */
extern char __heap_start[], __heap_end[];

typedef struct block {
  size_t size; /* bytes after this header */
  struct block *next;
} block_t;

static block_t *free_list;
static char *heap_top;

WEAK void *malloc(size_t n) {
  if (n == 0) n = 1;
  if (n > (size_t)(__heap_end - __heap_start)) { /* also stops the rounding below from wrapping */
    errno = ENOMEM;
    return NULL;
  }
  n = (n + 7u) & ~(size_t)7u;
  block_t **prev = &free_list;
  for (block_t *b = free_list; b; prev = &b->next, b = b->next) {
    if (b->size >= n) {
      if (b->size >= n + sizeof(block_t) + 8) {
        block_t *rest = (block_t *)((char *)(b + 1) + n);
        rest->size = b->size - n - sizeof(block_t);
        rest->next = b->next;
        b->size = n;
        *prev = rest;
      } else {
        *prev = b->next;
      }
      return b + 1;
    }
  }
  if (!heap_top) heap_top = __heap_start;
  if ((size_t)(__heap_end - heap_top) < n + sizeof(block_t)) {
    errno = ENOMEM;
    return NULL;
  }
  block_t *b = (block_t *)(void *)heap_top;
  b->size = n;
  heap_top += sizeof(block_t) + n;
  return b + 1;
}

WEAK void free(void *p) {
  if (!p) return;
  block_t *b = (block_t *)p - 1;
  block_t **prev = &free_list;
  while (*prev && *prev < b) prev = &(*prev)->next;
  b->next = *prev;
  *prev = b;
  /* join with the next block when they touch */
  if (b->next && (char *)(b + 1) + b->size == (char *)b->next) {
    b->size += sizeof(block_t) + b->next->size;
    b->next = b->next->next;
  }
  /* and with the previous one */
  if (prev != &free_list) {
    block_t *before = (block_t *)((char *)prev - offsetof(block_t, next));
    if ((char *)(before + 1) + before->size == (char *)b) {
      before->size += sizeof(block_t) + b->size;
      before->next = b->next;
    }
  }
}

WEAK void *calloc(size_t count, size_t n) {
  size_t total = count * n;
  if (n && total / n != count) return NULL;
  void *p = malloc(total);
  return p ? memset(p, 0, total) : NULL;
}

WEAK void *realloc(void *p, size_t n) {
  if (!p) return malloc(n);
  if (!n) {
    free(p);
    return NULL;
  }
  block_t *b = (block_t *)p - 1;
  if (b->size >= n) return p;
  void *q = malloc(n);
  if (q) {
    memcpy(q, p, b->size);
    free(p);
  }
  return q;
}

/* ---------------------------------------------------------------- the rest */

static uint32_t rand_state = 1;
WEAK void srand(unsigned seed) { rand_state = seed ? seed : 1; }
WEAK int rand(void) {
  rand_state = rand_state * 1103515245u + 12345u;
  return (int)((rand_state >> 1) & 0x7FFFFFFF);
}

static void swap_bytes(char *a, char *b, size_t n) {
  while (n--) {
    char t = *a;
    *a++ = *b;
    *b++ = t;
  }
}

WEAK void qsort(void *base, size_t count, size_t size, int (*cmp)(const void *, const void *)) {
  /* insertion sort: small, no recursion, fine for the arrays a microcontroller sorts */
  char *a = base;
  for (size_t i = 1; i < count; i++)
    for (size_t j = i; j > 0 && cmp(a + (j - 1) * size, a + j * size) > 0; j--)
      swap_bytes(a + (j - 1) * size, a + j * size, size);
}

WEAK void *bsearch(const void *key, const void *base, size_t count, size_t size,
                   int (*cmp)(const void *, const void *)) {
  const char *a = base;
  while (count) {
    const char *mid = a + (count / 2) * size;
    int c = cmp(key, mid);
    if (c == 0) return (void *)mid;
    if (c > 0) {
      a = mid + size;
      count -= count / 2 + 1;
    } else {
      count /= 2;
    }
  }
  return NULL;
}

WEAK int atexit(void (*fn)(void)) {
  (void)fn; /* a microcontroller program never ends normally */
  return 0;
}

WEAK void exit(int code) { _exit(code); }
WEAK void abort(void) { _exit(1); }

WEAK void __zia_assert_failed(const char *expr, const char *file, int line) {
  (void)expr;
  (void)file;
  (void)line;
  _exit(1);
}
