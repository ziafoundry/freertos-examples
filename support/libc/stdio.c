/* printf and friends for ZIA Studio programs. Copyright (c) 2026 ZIA TECHNOLOGIES LTD.
 * SPDX-License-Identifier: MIT (see LICENSE). Copied from ZIA Studio's run-time library.
 *
 * Supports %d %i %u %x %X %o %c %s %p %f %F %e %E %g %G %%, the flags - + space 0 #, width and precision
 * (also as *), and the sizes hh h l ll z j t. Floating point values: every digit exact, up to 40 digits after
 * the point (zeros after that; %f of a value from 1.8e19 up: all of its digits), as newlib and glibc print them;
 * halves are rounded to even, as newlib and Keil's library do (2.5 with %.0f is "2").
 * ZIA Studio's library has the scanf family in scanf.c, which these examples do not need. Every function is
 * weak, so a program may bring its own. */
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define WEAK __attribute__((weak))
#define REG(a) (*(volatile uint32_t *)(a))

FILE __stdin = {0}, __stdout = {1}, __stderr = {2};

/* UART0 is on when its clock is on (RCGCUART bit 0) and it is enabled (UARTCTL UARTEN). */
static int uart0_on(void) { return (REG(0x400FE618) & 1u) && (REG(0x4000C030) & 1u); }

WEAK int fputc(int c, FILE *f) {
  (void)f;
  if (uart0_on()) {
    while (REG(0x4000C018) & 0x20u) { /* wait while the transmit FIFO is full */
    }
    REG(0x4000C000) = (uint32_t)(unsigned char)c;
  }
  return (unsigned char)c;
}

/* One character given back with ungetc (scanf reads one character too far). */
static FILE *unget_file;
static int unget_char = EOF;

/* The character given back to f with ungetc, or EOF when there is none. */
static int take_unget(FILE *f) {
  if (unget_char == EOF || unget_file != f) return EOF;
  int c = unget_char;
  unget_char = EOF;
  return c;
}

/* fgetc returns a character given back with ungetc first, as every read of the stream does (C11 7.21.7.10). */
WEAK int fgetc(FILE *f) {
  int c = take_unget(f);
  if (c != EOF) return c;
  if (!uart0_on()) return EOF;
  while (REG(0x4000C018) & 0x10u) { /* wait while the receive FIFO is empty */
  }
  return (int)(REG(0x4000C000) & 0xFFu);
}

WEAK int ungetc(int c, FILE *f) {
  if (c == EOF) return EOF;
  unget_file = f;
  unget_char = (unsigned char)c;
  return unget_char;
}

/* Also used by scanf.c. A program's own fgetc (for another UART) still gets the given back character first. */
int __zia_next_char(FILE *f) {
  int c = take_unget(f);
  return c != EOF ? c : fgetc(f);
}

WEAK int putc(int c, FILE *f) { return fputc(c, f); }
WEAK int getc(FILE *f) { return __zia_next_char(f); }
WEAK int putchar(int c) { return fputc(c, stdout); }
WEAK int getchar(void) { return __zia_next_char(stdin); }
WEAK int fflush(FILE *f) { (void)f; return 0; }

WEAK int fputs(const char *s, FILE *f) {
  while (*s) fputc(*s++, f);
  return 0;
}

WEAK int puts(const char *s) {
  fputs(s, stdout);
  fputc('\n', stdout);
  return 0;
}

WEAK char *fgets(char *buf, int n, FILE *f) {
  int i = 0;
  while (i < n - 1) {
    int c = __zia_next_char(f);
    if (c == EOF) break;
    buf[i++] = (char)c;
    if (c == '\n' || c == '\r') break;
  }
  if (i == 0) return NULL;
  buf[i] = 0;
  return buf;
}

/* ---------------------------------------------------------------- the formatter */

typedef struct {
  char *buf;   /* NULL: send to a FILE */
  size_t size; /* room in buf, including the final 0 */
  size_t len;  /* characters produced so far */
  FILE *file;
} sink_t;

static void emit(sink_t *s, char c) {
  if (s->buf) {
    if (s->len + 1 < s->size) s->buf[s->len] = c;
  } else {
    fputc(c, s->file);
  }
  s->len++;
}

static void emit_n(sink_t *s, char c, int n) {
  while (n-- > 0) emit(s, c);
}

enum { F_LEFT = 1, F_PLUS = 2, F_SPACE = 4, F_ZERO = 8, F_ALT = 16 };

/* A part of a field: `n` characters of `p`, or `n` zeros when p is NULL. */
typedef struct {
  const char *p;
  int n;
} part_t;

static void emit_parts(sink_t *s, const char *prefix, const part_t *parts, int count, int width, int flags) {
  int plen = (int)strlen(prefix);
  int padding = width - plen;
  for (int i = 0; i < count; i++) padding -= parts[i].n;
  if (!(flags & F_LEFT) && !(flags & F_ZERO)) emit_n(s, ' ', padding);
  while (*prefix) emit(s, *prefix++);
  if (!(flags & F_LEFT) && (flags & F_ZERO)) emit_n(s, '0', padding);
  for (int i = 0; i < count; i++) {
    if (parts[i].p) {
      for (int k = 0; k < parts[i].n; k++) emit(s, parts[i].p[k]);
    } else {
      emit_n(s, '0', parts[i].n);
    }
  }
  if (flags & F_LEFT) emit_n(s, ' ', padding);
}

static void emit_field(sink_t *s, const char *prefix, const char *body, int len, int width, int flags) {
  part_t part = {body, len};
  emit_parts(s, prefix, &part, 1, width, flags);
}

static void emit_unsigned(sink_t *s, unsigned long long v, int base, int upper, int width, int prec, int flags,
                          const char *sign) {
  char tmp[24];
  int n = 0;
  const char *digits = upper ? "0123456789ABCDEF" : "0123456789abcdef";
  while (v) {
    tmp[n++] = digits[v % (unsigned)base];
    v /= (unsigned)base;
  }
  char body[64]; /* at most 40 leading zeros and 20 digits */
  int len = 0;
  int zeros = prec > n ? prec - n : 0;
  if (prec < 0 && n == 0) zeros = 1;
  if (base == 8 && (flags & F_ALT) && zeros == 0) zeros = 1;
  while (zeros-- > 0 && len < 40) body[len++] = '0';
  while (n) body[len++] = tmp[--n];
  if (prec >= 0) flags &= ~F_ZERO;
  emit_field(s, sign, body, len, width, flags);
}

/* Digits after the point that are worked out; %f, %e and %g write zeros after them. */
#define FIXED_DIGITS 40
/* %f of a value from here up: emit_big_fixed (too large for the digits buffer of exact_scaled). */
#define BIG 1.8e19
/* Words of 9 decimal digits for exact_scaled: v times 10^p needs at most 43 (a denormal with %.40e). */
#define BIG_WORDS 48
#define WORD 1000000000u

/* Writes round(v * 10^p) for 0 <= v < infinity, as decimal digits with no leading zeros ("0" for 0), into
 * out; a half goes to the even number. Returns the number of digits, or 0 when the value does not fit.
 * Exact: v is mantissa x 2^exp, and the whole sum is done in words of 9 decimal digits, so every digit is
 * the right one (C11 7.21.6.1p13), not only the first 17 (R3-RECHECK-34). Never inlined, so its 290 bytes are
 * on the stack only while a float is printed (a whole printf of a float takes about 750 bytes of stack, so
 * ZIA's FreeRTOSConfig.h gives a task at least 1 KB). */
__attribute__((noinline)) static int exact_scaled(double v, int p, char *out, int room) {
  uint64_t bits;
  memcpy(&bits, &v, sizeof bits);
  int be = (int)((bits >> 52) & 0x7FF);
  uint64_t mant = bits & ((1ull << 52) - 1);
  int exp = be ? be - 1075 : -1074;
  if (be) mant |= 1ull << 52;
  if (mant == 0) {
    out[0] = '0';
    return 1;
  }
  uint32_t w[BIG_WORDS];
  int n = 0;
  while (mant) {
    w[n++] = (uint32_t)(mant % WORD);
    mant /= WORD;
  }
  /* times 2^exp */
  for (int e = exp; e > 0;) {
    int k = e > 32 ? 32 : e;
    uint64_t carry = 0;
    for (int i = 0; i < n; i++) {
      uint64_t x = ((uint64_t)w[i] << k) + carry; /* a word is below 2^30: x stays below 2^63 */
      w[i] = (uint32_t)(x % WORD);
      carry = x / WORD;
    }
    while (carry) {
      if (n == BIG_WORDS) return 0;
      w[n++] = (uint32_t)(carry % WORD);
      carry /= WORD;
    }
    e -= k;
  }
  /* times 10^p: whole words, then the rest */
  if (p > 0) {
    int q = p / 9, t = p % 9;
    if (n + q + 1 > BIG_WORDS) return 0;
    memmove(w + q, w, (size_t)n * sizeof w[0]);
    memset(w, 0, (size_t)q * sizeof w[0]);
    n += q;
    uint32_t m = 1;
    while (t-- > 0) m *= 10;
    uint64_t carry = 0;
    for (int i = 0; i < n; i++) {
      uint64_t x = (uint64_t)w[i] * m + carry;
      w[i] = (uint32_t)(x % WORD);
      carry = x / WORD;
    }
    if (carry) w[n++] = (uint32_t)carry;
  }
  /* divided by 2^-exp: the bits shifted out decide the rounding (round: the highest of them, rest: any other) */
  int round = 0, rest = 0;
  for (int e = -exp; e > 0;) {
    int k = e > 32 ? 32 : e;
    uint64_t r = 0, mask = (1ull << k) - 1;
    for (int i = n - 1; i >= 0; i--) {
      uint64_t x = r * WORD + w[i]; /* r is below 2^32: x stays below 2^62 */
      w[i] = (uint32_t)(x >> k);
      r = x & mask;
    }
    while (n > 1 && w[n - 1] == 0) n--;
    e -= k;
    if (e == 0) {
      round = (int)((r >> (k - 1)) & 1);
      rest |= (r & (mask >> 1)) != 0;
    } else {
      rest |= r != 0;
    }
  }
  /* cmp: what is cut off against a half (-1 less, 0 a half, 1 more) */
  int cmp = round ? (rest ? 1 : 0) : -1;
  if (p < 0) {
    /* divided by 10^-p = 10^(9q + t): what is cut off is rt x 10^(9q) + the q words dropped, plus the bits */
    int q = -p / 9, t = -p % 9;
    int dropped = 0;    /* any of the dropped words but the highest is not 0 */
    uint32_t top = 0;   /* the highest dropped word */
    int below = round || rest; /* the bits shifted out were not 0 */
    if (q > n) {        /* below 10^(9n), so under half of 10^-p: 0 */
      n = 1;
      w[0] = 0;
      q = t = 0;
      cmp = -1;
    }
    for (int i = 0; i < q; i++) {
      if (i < q - 1) dropped |= w[i] != 0;
      else top = w[i];
    }
    if (q == n) {
      n = 1;
      w[0] = 0;
    } else if (q > 0) {
      memmove(w, w + q, (size_t)(n - q) * sizeof w[0]);
      n -= q;
    }
    if (t > 0) {
      uint32_t m = 1;
      while (t-- > 0) m *= 10;
      uint64_t r = 0;
      for (int i = n - 1; i >= 0; i--) {
        uint64_t x = r * WORD + w[i];
        w[i] = (uint32_t)(x / m);
        r = x % m;
      }
      uint32_t half = m / 2;
      cmp = r > half ? 1 : r < half ? -1 : (top || dropped || below) ? 1 : 0;
    } else if (q > 0) {
      cmp = top > WORD / 2 ? 1 : top < WORD / 2 ? -1 : (dropped || below) ? 1 : 0;
    }
    while (n > 1 && w[n - 1] == 0) n--;
  }
  if (cmp > 0 || (cmp == 0 && (w[0] & 1))) { /* round up (WORD is even: w[0] odd = the number odd) */
    int i = 0;
    while (i < n && ++w[i] == WORD) w[i++] = 0;
    if (i == n) {
      if (n == BIG_WORDS) return 0;
      w[n++] = 1;
    }
  }
  /* to digits */
  char tmp[10];
  int len = 0, k = 0;
  uint32_t x = w[n - 1];
  do {
    tmp[k++] = (char)('0' + x % 10);
    x /= 10;
  } while (x);
  if (k + 9 * (n - 1) > room) return 0;
  while (k) out[len++] = tmp[--k];
  for (int i = n - 2; i >= 0; i--) {
    x = w[i];
    for (int j = 8; j >= 0; j--) {
      out[len + j] = (char)('0' + x % 10);
      x /= 10;
    }
    len += 9;
  }
  return len;
}

static int write_unsigned(char *out, unsigned long long v) {
  char tmp[24];
  int n = 0, len = 0;
  do {
    tmp[n++] = (char)('0' + v % 10);
    v /= 10;
  } while (v);
  while (n) out[len++] = tmp[--n];
  return len;
}

/* %f of a value from BIG up: its exact whole number (a double this large has no fraction), as newlib prints
 * it, then the zeros after the point. 17 rounded digits and zeros gave a number above DBL_MAX for DBL_MAX
 * (R2-RECHECK-27). The value is mantissa x 2^exp, worked out in words of 9 decimal digits. Never inlined: its
 * 470 bytes of buffers would then be on the stack of every printf, too much for a FreeRTOS task's stack. */
__attribute__((noinline)) static void emit_big_fixed(sink_t *s, const char *sign, double v, int prec, int width, int flags) {
  uint64_t bits;
  memcpy(&bits, &v, sizeof bits);
  int exp = (int)((bits >> 52) & 0x7FF) - 1075; /* above 0 here: v >= 1.8e19 > 2^53 */
  uint64_t mant = (bits & ((1ull << 52) - 1)) | (1ull << 52);
  uint32_t word[36]; /* DBL_MAX has 309 digits: 35 words */
  int n = 0;
  while (mant) {
    word[n++] = (uint32_t)(mant % 1000000000u);
    mant /= 1000000000u;
  }
  while (exp > 0) {
    int k = exp > 32 ? 32 : exp;
    uint64_t carry = 0;
    for (int i = 0; i < n; i++) {
      uint64_t x = ((uint64_t)word[i] << k) + carry; /* a word is below 2^30, so x stays below 2^63 */
      word[i] = (uint32_t)(x % 1000000000u);
      carry = x / 1000000000u;
    }
    while (carry) {
      word[n++] = (uint32_t)(carry % 1000000000u);
      carry /= 1000000000u;
    }
    exp -= k;
  }
  char digits[36 * 9];
  int len = write_unsigned(digits, word[n - 1]);
  for (int i = n - 2; i >= 0; i--) {
    uint32_t w = word[i];
    for (int j = 8; j >= 0; j--) {
      digits[len + j] = (char)('0' + w % 10);
      w /= 10;
    }
    len += 9;
  }
  part_t parts[3] = {{digits, len}, {".", 1}, {NULL, prec}};
  emit_parts(s, sign, parts, prec > 0 || (flags & F_ALT) ? 3 : 1, width, flags);
}

/* Writes v (0 <= v < BIG) with `prec` digits after the point (at most 45) into out (room for 72). Returns
 * the length. */
static int format_fixed(char *out, double v, int prec, int alt) {
  int n = exact_scaled(v, prec, out, 66);
  if (n > prec) { /* ddd.ddd */
    int ip = n - prec;
    if (prec == 0 && !alt) return n;
    memmove(out + ip + 1, out + ip, (size_t)prec);
    out[ip] = '.';
    return n + 1;
  }
  /* 0.00ddd (prec >= 1 here, as n >= 1) */
  memmove(out + 2 + (prec - n), out, (size_t)n);
  out[0] = '0';
  out[1] = '.';
  memset(out + 2, '0', (size_t)(prec - n));
  return prec + 2;
}

/* Writes v (finite, >= 0) as d.ddde+xx with `prec` digits after the point (at most FIXED_DIGITS) into out
 * (room for 72), and its exponent into *exp10. Returns the length. */
static int format_exp(char *out, double v, int prec, int upper, int alt, int *exp10) {
  int e = 0, n = prec + 1;
  if (v == 0) {
    memset(out, '0', (size_t)n);
  } else {
    /* a first guess of the exponent; the digits say whether it was one too small or too large */
    double t = v;
    while (t >= 10) t /= 10, e++;
    while (t < 1) t *= 10, e--;
    for (int tries = 0; tries < 4; tries++) {
      n = exact_scaled(v, prec - e, out, 66);
      if (n == prec + 1) break;
      e += n - (prec + 1);
    }
  }
  int len = 1;
  if (prec > 0 || alt) {
    memmove(out + 2, out + 1, (size_t)prec);
    out[1] = '.';
    len = prec + 2;
  }
  *exp10 = e;
  out[len++] = upper ? 'E' : 'e';
  out[len++] = e < 0 ? '-' : '+';
  if (e < 0) e = -e;
  if (e >= 100) out[len++] = (char)('0' + e / 100);
  out[len++] = (char)('0' + (e / 10) % 10);
  out[len++] = (char)('0' + e % 10);
  return len;
}

/* Never inlined: the buffers are on the stack only while a float is printed, not in every printf. */
__attribute__((noinline)) static void emit_float(sink_t *s, double v, char conv, int width, int prec, int flags) {
  char body[72];
  const char *sign = "";
  int upper = conv == 'F' || conv == 'E' || conv == 'G';
  if (v < 0 || (v == 0 && __builtin_signbit(v))) {
    sign = "-";
    v = -v;
  } else if (flags & F_PLUS) {
    sign = "+";
  } else if (flags & F_SPACE) {
    sign = " ";
  }
  if (__builtin_isnan(v) || __builtin_isinf(v)) {
    const char *t = __builtin_isnan(v) ? (upper ? "NAN" : "nan") : (upper ? "INF" : "inf");
    emit_field(s, sign, t, 3, width, flags & ~F_ZERO);
    return;
  }
  if (prec < 0) prec = 6;
  int len, x = 0, zeros = 0; /* zeros: after the digits worked out, before any exponent */
  if (conv == 'f' || conv == 'F') {
    if (v >= BIG) {
      emit_big_fixed(s, sign, v, prec, width, flags);
      return;
    }
    if (prec > FIXED_DIGITS) zeros = prec - FIXED_DIGITS, prec = FIXED_DIGITS;
    len = format_fixed(body, v, prec, flags & F_ALT);
  } else if (conv == 'e' || conv == 'E') {
    if (prec > FIXED_DIGITS) zeros = prec - FIXED_DIGITS, prec = FIXED_DIGITS;
    len = format_exp(body, v, prec, upper, flags & F_ALT, &x);
  } else { /* g: C11 7.21.6.1p8, with X the exponent that style e gives (after its rounding) */
    if (prec == 0) prec = 1;
    /* the digits are worked out to at most 41 significant ones, but the style is chosen with the precision
     * asked for (%.50g of 1e42 is a whole number of 43 digits, Codex) */
    int pc = prec > FIXED_DIGITS + 1 ? FIXED_DIGITS + 1 : prec;
    len = format_exp(body, v, pc - 1, upper, flags & F_ALT, &x);
    zeros = prec - pc;
    if (prec > x && x >= -4) {
      int f = prec - 1 - x; /* digits after the point */
      if (v >= BIG) {       /* a whole number: all of its digits, then zeros only with # */
        emit_big_fixed(s, sign, v, (flags & F_ALT) ? f : 0, width, flags);
        return;
      }
      int fc = f > FIXED_DIGITS + 4 ? FIXED_DIGITS + 4 : f;
      zeros = f - fc;
      len = format_fixed(body, v, fc, flags & F_ALT);
    }
    if (!(flags & F_ALT)) zeros = 0;
  }
  int end = len; /* where the exponent starts */
  for (int i = 0; i < len; i++) {
    if (body[i] == 'e' || body[i] == 'E') {
      end = i;
      break;
    }
  }
  if ((conv == 'g' || conv == 'G') && !(flags & F_ALT)) { /* drop trailing zeros after the point */
    int dot = -1;
    for (int i = 0; i < end; i++) {
      if (body[i] == '.') dot = i;
    }
    if (dot >= 0) {
      int k = end;
      while (k > dot + 1 && body[k - 1] == '0') k--;
      if (k == dot + 1) k = dot;
      memmove(body + k, body + end, (size_t)(len - end));
      len -= end - k;
      end = k;
    }
  }
  part_t parts[3] = {{body, end}, {NULL, zeros}, {body + end, len - end}};
  emit_parts(s, sign, parts, 3, width, flags);
}

static int format(sink_t *s, const char *fmt, va_list ap) {
  for (; *fmt; fmt++) {
    if (*fmt != '%') {
      emit(s, *fmt);
      continue;
    }
    fmt++;
    int flags = 0;
    for (;; fmt++) {
      if (*fmt == '-') flags |= F_LEFT;
      else if (*fmt == '+') flags |= F_PLUS;
      else if (*fmt == ' ') flags |= F_SPACE;
      else if (*fmt == '0') flags |= F_ZERO;
      else if (*fmt == '#') flags |= F_ALT;
      else break;
    }
    int width = 0, prec = -1;
    if (*fmt == '*') {
      width = va_arg(ap, int);
      if (width < 0) {
        flags |= F_LEFT;
        width = -width;
      }
      fmt++;
    } else {
      while (*fmt >= '0' && *fmt <= '9') width = width * 10 + (*fmt++ - '0');
    }
    if (*fmt == '.') {
      fmt++;
      prec = 0;
      if (*fmt == '*') {
        prec = va_arg(ap, int);
        fmt++;
      } else {
        while (*fmt >= '0' && *fmt <= '9') prec = prec * 10 + (*fmt++ - '0');
      }
    }
    int size = 0; /* -2 hh, -1 h, 0 int, 1 long, 2 long long */
    for (;; fmt++) {
      if (*fmt == 'h') size--;
      else if (*fmt == 'l') size++;
      else if (*fmt == 'z' || *fmt == 't' || *fmt == 'L') size = 1;
      else if (*fmt == 'j') size = 2;
      else break;
    }
    char conv = *fmt;
    if (!conv) break;
    switch (conv) {
      case 'd':
      case 'i': {
        long long v = size >= 2 ? va_arg(ap, long long) : size == 1 ? va_arg(ap, long) : va_arg(ap, int);
        if (size == -1) v = (short)v;
        if (size <= -2) v = (signed char)v;
        const char *sign = v < 0 ? "-" : (flags & F_PLUS) ? "+" : (flags & F_SPACE) ? " " : "";
        unsigned long long u = v < 0 ? 0ull - (unsigned long long)v : (unsigned long long)v;
        emit_unsigned(s, u, 10, 0, width, prec, flags, sign);
        break;
      }
      case 'u':
      case 'x':
      case 'X':
      case 'o': {
        unsigned long long v = size >= 2 ? va_arg(ap, unsigned long long)
                               : size == 1 ? va_arg(ap, unsigned long)
                                           : va_arg(ap, unsigned int);
        if (size == -1) v = (unsigned short)v;
        if (size <= -2) v = (unsigned char)v;
        int base = conv == 'u' ? 10 : conv == 'o' ? 8 : 16;
        const char *prefix = (flags & F_ALT) && base == 16 && v ? (conv == 'X' ? "0X" : "0x") : "";
        emit_unsigned(s, v, base, conv == 'X', width, prec, flags, prefix);
        break;
      }
      case 'p': {
        uintptr_t v = (uintptr_t)va_arg(ap, void *);
        emit_unsigned(s, v, 16, 0, width, 8, flags & ~F_ZERO, "0x");
        break;
      }
      case 'c': {
        char c = (char)va_arg(ap, int);
        emit_field(s, "", &c, 1, width, flags & ~F_ZERO);
        break;
      }
      case 's': {
        const char *str = va_arg(ap, const char *);
        if (!str) str = "(null)";
        int len = (int)(prec >= 0 ? strnlen(str, (size_t)prec) : strlen(str));
        emit_field(s, "", str, len, width, flags & ~F_ZERO);
        break;
      }
      case 'f':
      case 'F':
      case 'e':
      case 'E':
      case 'g':
      case 'G':
        emit_float(s, va_arg(ap, double), conv, width, prec, flags);
        break;
      case 'n':
        if (size >= 2) *va_arg(ap, long long *) = (long long)s->len;
        else if (size == 1) *va_arg(ap, long *) = (long)s->len;
        else if (size == -1) *va_arg(ap, short *) = (short)s->len;
        else if (size <= -2) *va_arg(ap, signed char *) = (signed char)s->len;
        else *va_arg(ap, int *) = (int)s->len;
        break;
      case '%':
        emit(s, '%');
        break;
      default:
        emit(s, '%');
        emit(s, conv);
        break;
    }
  }
  return (int)s->len;
}

WEAK int vsnprintf(char *buf, size_t n, const char *fmt, va_list ap) {
  char dummy;
  sink_t s = {n ? buf : &dummy, n ? n : 1, 0, NULL};
  int len = format(&s, fmt, ap);
  s.buf[s.len < s.size ? s.len : s.size - 1] = 0;
  return len;
}

WEAK int vsprintf(char *buf, const char *fmt, va_list ap) { return vsnprintf(buf, (size_t)-1 >> 1, fmt, ap); }

WEAK int vfprintf(FILE *f, const char *fmt, va_list ap) {
  sink_t s = {NULL, 0, 0, f};
  return format(&s, fmt, ap);
}

WEAK int vprintf(const char *fmt, va_list ap) { return vfprintf(stdout, fmt, ap); }

WEAK int printf(const char *fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  int n = vfprintf(stdout, fmt, ap);
  va_end(ap);
  return n;
}

WEAK int fprintf(FILE *f, const char *fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  int n = vfprintf(f, fmt, ap);
  va_end(ap);
  return n;
}

WEAK int sprintf(char *buf, const char *fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  int n = vsprintf(buf, fmt, ap);
  va_end(ap);
  return n;
}

WEAK int snprintf(char *buf, size_t size, const char *fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  int n = vsnprintf(buf, size, fmt, ap);
  va_end(ap);
  return n;
}
