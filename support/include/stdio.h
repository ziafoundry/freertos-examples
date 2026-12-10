/* stdio.h for ZIA Studio programs. Copyright (c) 2026 ZIA TECHNOLOGIES LTD.
 * SPDX-License-Identifier: MIT (see LICENSE). Copied from ZIA Studio's run-time library.
 *
 * printf, puts and putchar write each character with fputc. The built-in fputc sends it to UART0 when the
 * program has turned UART0 on (as on the LaunchPad's USB serial port) and drops it otherwise. Write your own
 * fputc to send text somewhere else, the same way as in Keil:
 *     int fputc(int c, FILE *f) { ... send c ...; return c; }
 * getchar, scanf and fscanf read with fgetc, which waits for a byte on UART0. sscanf reads a string, for
 * example a command line read with fgets. */
#ifndef ZIA_STDIO_H
#define ZIA_STDIO_H
#include <stddef.h>
#include <stdarg.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct __FILE { int handle; } FILE;
extern FILE __stdin, __stdout, __stderr;
#define stdin (&__stdin)
#define stdout (&__stdout)
#define stderr (&__stderr)
#define EOF (-1)
#define BUFSIZ 64
int fputc(int c, FILE *f);
int fgetc(FILE *f);
int putc(int c, FILE *f);
int getc(FILE *f);
int putchar(int c);
int getchar(void);
int fputs(const char *s, FILE *f);
int puts(const char *s);
char *fgets(char *buf, int n, FILE *f);
int fflush(FILE *f);
int printf(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
int fprintf(FILE *f, const char *fmt, ...) __attribute__((format(printf, 2, 3)));
int sprintf(char *buf, const char *fmt, ...) __attribute__((format(printf, 2, 3)));
int snprintf(char *buf, size_t n, const char *fmt, ...) __attribute__((format(printf, 3, 4)));
int vprintf(const char *fmt, va_list ap);
int vfprintf(FILE *f, const char *fmt, va_list ap);
int vsprintf(char *buf, const char *fmt, va_list ap);
int vsnprintf(char *buf, size_t n, const char *fmt, va_list ap);
int ungetc(int c, FILE *f);
int sscanf(const char *str, const char *fmt, ...) __attribute__((format(scanf, 2, 3)));
int scanf(const char *fmt, ...) __attribute__((format(scanf, 1, 2)));
int fscanf(FILE *f, const char *fmt, ...) __attribute__((format(scanf, 2, 3)));
int vsscanf(const char *str, const char *fmt, va_list ap);
int vscanf(const char *fmt, va_list ap);
int vfscanf(FILE *f, const char *fmt, va_list ap);
#ifdef __cplusplus
}
#endif
#endif
