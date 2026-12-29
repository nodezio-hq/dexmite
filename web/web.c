/* Dexmite in the browser: the same dexmite.c, a tiny libc, and a few exports for site/dexmite.js. */
#define main cli_main
#define MAXDEPTH 800 /* browsers give WebAssembly a smaller native stack */
#include "../src/dexmite.c"
#undef main

JS(write) void js_write(int fd, const char *s, int n);
JS(exit) _Noreturn void js_exit(int code);
JS(now) double js_now(int clock);
JS(fmtexp) int js_fmtexp(double v, int prec, char *out);
JS(strtod) double js_strtod(const char *s, int n, int *used);

/* ---------- memory: power-of-two size classes ---------- */
extern u8 __heap_base;
static u32 brk_;
static void *bins[32];
static int cls(size_t n) {
  int k = 4;
  while (((size_t)1 << k) < n + 8) k++;
  return k;
}
void *malloc(size_t n) {
  if (n > 0x40000000u) return 0;
  int k = cls(n);
  u8 *p = bins[k];
  if (p)
    bins[k] = *(void **)(p + 8);
  else {
    if (!brk_) brk_ = ((u32)&__heap_base + 15) & ~15u;
    u32 end = brk_ + (1u << k), have = __builtin_wasm_memory_size(0) * 65536u;
    if (end > have && __builtin_wasm_memory_grow(0, (end - have + 65535) / 65536) == (size_t)-1) return 0;
    p = (u8 *)brk_;
    brk_ = end;
  }
  *(u32 *)p = k;
  return p + 8;
}
void free(void *q) {
  if (q) {
    u8 *p = (u8 *)q - 8;
    int k = *(u32 *)p;
    *(void **)(p + 8) = bins[k];
    bins[k] = p;
  }
}
void *calloc(size_t a, size_t b) {
  void *p = malloc(a * b);
  if (p) memset(p, 0, a * b);
  return p;
}
void *realloc(void *q, size_t n) {
  if (!q) return malloc(n);
  size_t have = ((size_t)1 << *(u32 *)((u8 *)q - 8)) - 8;
  if (n <= have) return q;
  void *p = malloc(n);
  if (p) {
    memcpy(p, q, have);
    free(q);
  }
  return p;
}

/* ---------- strings ---------- */
void *(memcpy)(void *d, const void *s, size_t n) { return __builtin_memcpy(d, s, n); } /* memory.copy */
void *memmove(void *d, const void *s, size_t n) { return __builtin_memmove(d, s, n); }
void *(memset)(void *d, int c, size_t n) { return __builtin_memset(d, c, n); }
int memcmp(const void *a, const void *b, size_t n) {
  const u8 *x = a, *y = b;
  for (; n; n--, x++, y++)
    if (*x != *y) return *x - *y;
  return 0;
}
size_t strlen(const char *s) {
  const char *p = s;
  while (*p) p++;
  return p - s;
}
int strncmp(const char *a, const char *b, size_t n) {
  for (; n; n--, a++, b++) {
    if (*a != *b) return (u8)*a - (u8)*b;
    if (!*a) break;
  }
  return 0;
}
int strcmp(const char *a, const char *b) { return strncmp(a, b, (size_t)-1); }
char *strcpy(char *d, const char *s) {
  memcpy(d, s, strlen(s) + 1);
  return d;
}
char *strchr(const char *s, int c) {
  for (;; s++) {
    if (*s == (char)c) return (char *)s;
    if (!*s) return 0;
  }
}
size_t strcspn(const char *s, const char *r) {
  size_t n = 0;
  while (s[n] && !strchr(r, s[n])) n++;
  return n;
}
int atoi(const char *s) {
  int g = 1, v = 0;
  if (*s == '-') {
    g = -1;
    s++;
  } else if (*s == '+')
    s++;
  while (*s >= '0' && *s <= '9') v = v * 10 + *s++ - '0';
  return g * v;
}
double strtod(const char *s, char **e) {
  int used = 0;
  double v = js_strtod(s, strlen(s), &used);
  if (e) *e = (char *)s + used;
  return v;
}
float strtof(const char *s, char **e) { return (float)strtod(s, e); }

/* ---------- printf: %s %d %u %x %c, widths, zero padding, %.Ns, %.*e ---------- */
static int vfmt(char *o, size_t cap, const char *f, va_list ap) {
  size_t k = 0;
#define PUT(ch)                                                                                              \
  do {                                                                                                       \
    char h_ = (ch);                                                                                          \
    if (k + 1 < cap) o[k] = h_;                                                                              \
    k++;                                                                                                     \
  } while (0)
  for (; *f; f++) {
    if (*f != '%') {
      PUT(*f);
      continue;
    }
    int zero = 0, w = 0, prec = -1;
    f++;
    if (*f == '0') {
      zero = 1;
      f++;
    }
    while (*f >= '0' && *f <= '9') w = w * 10 + *f++ - '0';
    if (*f == '.') {
      f++;
      prec = 0;
      if (*f == '*') {
        prec = va_arg(ap, int);
        f++;
      } else
        while (*f >= '0' && *f <= '9') prec = prec * 10 + *f++ - '0';
    }
    char t[64];
    const char *s = t;
    int n = 0;
    if (*f == 's') {
      s = va_arg(ap, const char *);
      if (!s) s = "(null)";
      while (s[n] && (prec < 0 || n < prec)) n++;
    } else if (*f == 'c')
      t[n++] = (char)va_arg(ap, int);
    else if (*f == 'e')
      n = js_fmtexp(va_arg(ap, double), prec, t);
    else if (*f == 'd' || *f == 'u' || *f == 'x') {
      u32 v = va_arg(ap, u32), b = *f == 'x' ? 16 : 10;
      int neg = *f == 'd' && (s32)v < 0;
      if (neg) v = -v;
      int i = 64;
      do t[--i] = "0123456789abcdef"[v % b];
      while (v /= b);
      if (neg) t[--i] = '-';
      s = t + i;
      n = 64 - i;
    } else
      t[n++] = *f;
    for (int i = n; i < w; i++) PUT(zero ? '0' : ' ');
    for (int i = 0; i < n; i++) PUT(s[i]);
  }
  if (cap) o[k < cap ? k : cap - 1] = 0;
  return k;
}
int snprintf(char *o, size_t n, const char *f, ...) {
  va_list a;
  va_start(a, f);
  int k = vfmt(o, n, f, a);
  va_end(a);
  return k;
}
int sprintf(char *o, const char *f, ...) {
  va_list a;
  va_start(a, f);
  int k = vfmt(o, 0x7fffffff, f, a);
  va_end(a);
  return k;
}
int fprintf(FILE *h, const char *f, ...) {
  char b[4096];
  va_list a;
  va_start(a, f);
  vfmt(b, sizeof b, f, a);
  va_end(a);
  return fputs(b, h);
}
int sscanf(const char *s, const char *f, ...) {
  (void)s;
  (void)f;
  return 0;
} /* command line only */

/* ---------- files: the page hands over one APK in memory ---------- */
FILE libc_files[3] = {{0, 0}, {1, 0}, {2, 0}};
static u8 *apk;
static long apklen;
FILE *fopen(const char *p, const char *m) {
  (void)p;
  if (*m != 'r' || !apk) return 0;
  libc_files[0].pos = 0;
  return stdin;
}
int fclose(FILE *f) {
  (void)f;
  return 0;
}
int fseek(FILE *f, long o, int w) {
  f->pos = w == SEEK_END ? apklen + o : o;
  return 0;
}
long ftell(FILE *f) { return f->pos; }
void rewind(FILE *f) { f->pos = 0; }
size_t fread(void *d, size_t s, size_t n, FILE *f) {
  long k = s * n, left = apklen - f->pos;
  if (k > left) k = left;
  memcpy(d, apk + f->pos, k);
  f->pos += k;
  return s ? k / s : 0;
}
int fputs(const char *s, FILE *f) {
  js_write(f->fd, s, strlen(s));
  return 0;
}
int fputc(int c, FILE *f) {
  char b = (char)c;
  js_write(f->fd, &b, 1);
  return c;
}
int puts(const char *s) {
  fputs(s, stdout);
  fputc('\n', stdout);
  return 0;
}
int fflush(FILE *f) {
  (void)f;
  return 0;
}
void exit(int c) { js_exit(c); }
int clock_gettime(int c, struct timespec *t) {
  double ms = js_now(c);
  t->tv_sec = (int64_t)(ms / 1000);
  t->tv_nsec = (long)((ms - (double)t->tv_sec * 1000) * 1e6);
  return 0;
}

/* ---------- exports ---------- */
#define EXPORT(n) __attribute__((export_name(#n)))
EXPORT(reserve) u8 *web_reserve(int n) {
  apk = xalloc(n);
  apklen = n;
  return apk;
}
EXPORT(start) int web_start(void) {
  fb = xalloc(SCRW * SCRH * 4);
  vmstart();
  loadapp("the APK");
  int ui = startapp();
  if (ui) tick();
  return ui;
}
EXPORT(tick) int web_tick(void) { return tick(); }
EXPORT(touch) void web_touch(int act, int x, int y) { touch(act, x, y); }
EXPORT(pixels) u32 *web_pixels(void) { return fb; }
EXPORT(heap) u32 web_heap(void) { return used; }
EXPORT(collections) u32 web_gcs(void) { return gcs; }
