/* rt.c - the few C library functions the USBi code needs (the build uses no libc). */
#include <stddef.h>
#include <stdint.h>
#pragma clang optimize off          /* keep these plain loops: no loop-to-memcpy rewriting */
void *memcpy(void *d, const void *s, size_t n) { uint8_t *a = d; const uint8_t *b = s; while (n--) *a++ = *b++; return d; }
void *memmove(void *d, const void *s, size_t n) {
  uint8_t *a = d; const uint8_t *b = s;
  if (a < b) { while (n--) *a++ = *b++; } else { a += n; b += n; while (n--) *--a = *--b; }
  return d;
}
void *memset(void *d, int c, size_t n) { uint8_t *a = d; while (n--) *a++ = (uint8_t)c; return d; }
int memcmp(const void *x, const void *y, size_t n) {
  const uint8_t *a = x, *b = y;
  while (n--) { if (*a != *b) return *a - *b; a++; b++; }
  return 0;
}
void __libc_init_array(void) { }
