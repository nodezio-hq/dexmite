/* Dexmite - a tiny Android app runner, written from scratch.
 * One C file: APK (zip+inflate) reader, DEX loader, Dalvik interpreter,
 * mark-sweep GC, native methods, software renderer, Win32 window. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>
#include <time.h>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#endif
#include "font8x8_basic.h"
#include "boot_dex.h"

typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;
typedef int8_t s8;
typedef int16_t s16;
typedef int32_t s32;
typedef int64_t s64;
#define VERSION "0.1.0"

typedef u32 Ref; /* index into the handle table, 0 = null */

#ifdef _WIN32
static int ui; /* 1 while the app may receive timer and mouse events */
/* paths are UTF-8 inside Dexmite and UTF-16 at the Windows API, so any file name works */
static wchar_t *wide(const char *s) {
  int n = MultiByteToWideChar(CP_UTF8, 0, s, -1, 0, 0);
  wchar_t *w = calloc(n + 1, sizeof *w);
  if (!w) exit(1);
  MultiByteToWideChar(CP_UTF8, 0, s, -1, w, n);
  return w;
}
static char *utf8(const wchar_t *w) {
  int n = WideCharToMultiByte(CP_UTF8, 0, w, -1, 0, 0, 0, 0);
  char *s = calloc(n + 1, 1);
  if (!s) exit(1);
  WideCharToMultiByte(CP_UTF8, 0, w, -1, s, n, 0, 0);
  return s;
}
static FILE *openfile(const char *path, const char *mode) {
  wchar_t *p = wide(path), *m = wide(mode);
  FILE *f = _wfopen(p, m);
  free(p);
  free(m);
  return f;
}
#else
#define openfile fopen
#endif
static int headless; /* 1 for scripted runs: report errors as text, never in a dialog */
static void die(const char *m, const char *a) {
#ifdef _WIN32
  ui = 0; /* the message box pumps messages: keep them out of the dead VM */
  char b[2600];
  snprintf(b, sizeof b, "%s %s", m, a ? a : "");
  if (!headless && !GetConsoleWindow()) MessageBoxW(0, wide(b), L"Dexmite", MB_ICONERROR);
#endif
  fprintf(stderr, "dexmite: %s %s\n", m, a ? a : "");
  exit(1);
}
static void *xalloc(size_t n) {
  void *p = calloc(1, n ? n : 1);
  if (!p) die("out of memory", 0);
  return p;
}

/* ---------- inflate + zip ---------- */
typedef struct {
  const u8 *in;
  u32 n, pos, bit;
  u32 cnt;
  u8 *out;
  u32 on, op;
  int err;
} Inf;
typedef struct {
  u16 count[16], sym[288];
} Huff;
static u32 bits(Inf *s, int n) {
  u32 v = s->bit;
  while ((int)s->cnt < n) {
    if (s->pos >= s->n) {
      s->err = 1;
      return 0;
    }
    v |= (u32)s->in[s->pos++] << s->cnt;
    s->cnt += 8;
  }
  s->bit = v >> n;
  s->cnt -= n;
  return v & ((1u << n) - 1);
}
static void hbuild(Huff *h, const u8 *len, int n) {
  u16 off[16];
  memset(h->count, 0, sizeof h->count);
  for (int i = 0; i < n; i++) h->count[len[i]]++;
  h->count[0] = 0;
  off[1] = 0;
  for (int i = 1; i < 15; i++) off[i + 1] = off[i] + h->count[i];
  for (int i = 0; i < n; i++)
    if (len[i]) h->sym[off[len[i]]++] = i;
}
static int hget(Inf *s, Huff *h) {
  int code = 0, first = 0, idx = 0;
  for (int l = 1; l < 16 && !s->err; l++) {
    code |= bits(s, 1);
    int c = h->count[l];
    if (code - c < first) return h->sym[idx + code - first];
    idx += c;
    first = (first + c) << 1;
    code <<= 1;
  }
  s->err = 1;
  return 0;
}
static int inflate(const u8 *in, u32 n, u8 *out, u32 on) {
  static const u16 lb[] = {3,  4,  5,  6,  7,  8,  9,  10, 11,  13,  15,  17,  19,  23, 27,
                           31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258};
  static const u8 le[] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2,
                          2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
  static const u16 db[] = {1,    2,    3,    4,    5,    7,    9,    13,    17,    25,
                           33,   49,   65,   97,   129,  193,  257,  385,   513,   769,
                           1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577};
  static const u8 ord[] = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};
  Inf s = {in, n, 0, 0, 0, out, on, 0, 0};
  static Huff L, D;
  int last = 0;
  while (!last && !s.err) {
    last = bits(&s, 1);
    int t = bits(&s, 2);
    u8 len[320] = {0};
    if (t == 0) {
      s.bit = s.cnt = 0;
      if (s.pos + 4 > n) return -1;
      u32 k = in[s.pos] | in[s.pos + 1] << 8;
      s.pos += 4;
      if (k > n - s.pos || k > on - s.op) return -1;
      memcpy(out + s.op, in + s.pos, k);
      s.op += k;
      s.pos += k;
      continue;
    }
    if (t == 3) return -1;
    if (t == 1) {
      for (int i = 0; i < 288; i++) len[i] = i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8;
      hbuild(&L, len, 288);
      memset(len, 5, 30);
      hbuild(&D, len, 30);
    } else {
      int nl = bits(&s, 5) + 257, nd = bits(&s, 5) + 1, nc = bits(&s, 4) + 4, i = 0;
      for (int j = 0; j < nc; j++) len[ord[j]] = bits(&s, 3);
      hbuild(&L, len, 19);
      memset(len, 0, sizeof len);
      while (i < nl + nd && !s.err) {
        int c = hget(&s, &L), prev = 0, r;
        if (c < 16) {
          len[i++] = c;
          continue;
        }
        if (c == 16) {
          if (!i) return -1;
          prev = len[i - 1];
          r = 3 + bits(&s, 2);
        } else if (c == 17)
          r = 3 + bits(&s, 3);
        else
          r = 11 + bits(&s, 7);
        if (i + r > nl + nd) return -1;
        while (r--) len[i++] = prev;
      }
      hbuild(&L, len, nl);
      hbuild(&D, len + nl, nd);
    }
    while (!s.err) {
      int c = hget(&s, &L);
      if (c == 256) break;
      if (c < 256) {
        if (s.op >= on) return -1;
        out[s.op++] = c;
        continue;
      }
      if ((c -= 257) > 28) return -1;
      u32 k = lb[c] + bits(&s, le[c]);
      int d = hget(&s, &D);
      if (d > 29) return -1;
      u32 dist = db[d] + bits(&s, d < 2 ? 0 : d / 2 - 1);
      if (dist > s.op || k > on - s.op) return -1;
      while (k--) {
        out[s.op] = out[s.op - dist];
        s.op++;
      }
    }
  }
  return s.err ? -1 : (int)s.op;
}
static u32 rd16(const u8 *p) { return p[0] | p[1] << 8; }
static u32 rd32(const u8 *p) { return p[0] | p[1] << 8 | p[2] << 16 | (u32)p[3] << 24; }
static u8 *readfile(const char *path, u32 *n) {
  FILE *f = openfile(path, "rb");
  if (!f) die("cannot open", path);
  fseek(f, 0, SEEK_END);
  long k = ftell(f);
  rewind(f);
  u8 *b = xalloc(k);
  if (fread(b, 1, k, f) != (size_t)k) die("cannot read", path);
  fclose(f);
  *n = k;
  return b;
}
static u8 *unzip(const u8 *z, u32 n, const char *name, u32 *out) {
  if (n < 22) return 0;
  u32 e = n - 22;
  while (e && rd32(z + e) != 0x06054b50) e--;
  if (rd32(z + e) != 0x06054b50) return 0;
  u32 cnt = rd16(z + e + 10), p = rd32(z + e + 16), nl = strlen(name);
  while (cnt-- && p < n && n - p >= 46 && rd32(z + p) == 0x02014b50) {
    u32 m = rd16(z + p + 10), cs = rd32(z + p + 20), us = rd32(z + p + 24), l = rd16(z + p + 28),
        h = rd32(z + p + 42);
    if (l == nl && l <= n - p - 46 && !memcmp(z + p + 46, name, l) && h < n && n - h >= 30) {
      u32 d = h + 30 + rd16(z + h + 26) + rd16(z + h + 28);
      if (d > n || cs > n - d || us > 256u << 20) return 0;
      u8 *o = xalloc(us);
      if (m == 0 && cs == us)
        memcpy(o, z + d, us);
      else if (m != 8 || inflate(z + d, cs, o, us) != (int)us) {
        free(o);
        return 0;
      }
      *out = us;
      return o;
    }
    p += 46 + l + rd16(z + p + 30) + rd16(z + p + 32);
  }
  return 0;
}

/* ---------- VM structures ---------- */
typedef struct Class Class;
typedef struct Dex Dex;
typedef struct Method Method;
typedef void (*Native)(u32 *a);
struct Method {
  Class *cls;
  const char *name, *sig;
  const u8 *code;
  Native fn;
  u32 flags;
  int vidx;
  u8 nins;
};
typedef struct {
  Class *cls;
  const char *name, *type;
  u32 flags;
  u32 slot;
} Field;
struct Class {
  const char *desc;
  Class *super, *elem, **ifs, *next;
  Dex *dex;
  Method *m;
  Field *f;
  Method **vt;
  u32 *st;
  u32 flags, nm, nf, nvt, nifs, slots;
  Ref mirror;
  u8 state, esz;
  char prim;
};
struct Dex {
  const u8 *b;
  u32 n, ns, nt, np, nf, nm, nc;
  const u8 *s, *t, *p, *f, *m, *c;
  Ref *sc;
  Class **tc;
  Field **fc;
  Method **mc;
  Dex *next;
};
typedef struct {
  Class *cls;
  u32 len;
  u32 mark;
  u32 d[];
} Obj;
#define ACC_STATIC 8
#define ACC_NATIVE 0x100
#define ACC_IFACE 0x200
#define ACC_ABS 0x400

static Dex *dexes;
static Class *classes[1024]; /* hash by descriptor */
static Class *cObject, *cString, *cClass, *cThrowable;
static u64 ret;
static Ref exc;
static char trace[2048];
#define STACK (256 * 1024)
#ifndef MAXDEPTH
#define MAXDEPTH 3000 /* nested Java calls before StackOverflowError */
#endif
static u32 *stk, *sp;
static int depth;

static u32 hash(const char *s) {
  u32 h = 5381;
  while (*s) h = h * 33 ^ (u8)*s++;
  return h;
}
static const char *intern(const char *s) {
  static const char **tab;
  static u32 cap, cnt;
  if (cnt * 2 >= cap) {
    u32 oc = cap;
    const char **o = tab;
    cap = cap ? cap * 2 : 1024;
    tab = xalloc(cap * sizeof *tab);
    for (u32 i = 0; i < oc; i++)
      if (o[i]) {
        u32 h = hash(o[i]);
        while (tab[h & (cap - 1)]) h++;
        tab[h & (cap - 1)] = o[i];
      }
    free(o);
  }
  u32 h = hash(s);
  for (; tab[h & (cap - 1)]; h++)
    if (!strcmp(tab[h & (cap - 1)], s)) return tab[h & (cap - 1)];
  char *c = xalloc(strlen(s) + 1);
  strcpy(c, s);
  cnt++;
  return tab[h & (cap - 1)] = c;
}

/* ---------- heap ---------- */
static Obj **tab;
static u32 ntab = 1, captab, freeh;
static size_t used, limit = 1 << 20, live;
static u32 *freelist, capfree;
static Ref roots[8];
static int gcs;
#define O(r) (tab[r])
static Ref alloc(Class *c, u32 len) {
  size_t sz = sizeof(Obj) + (c->elem ? (size_t)len * c->elem->esz : c->slots * 4u);
  Obj *o = calloc(1, sz);
  if (!o) die("out of memory", 0);
  o->cls = c;
  o->len = len;
  used += sz;
  Ref r;
  if (freeh)
    r = freelist[--freeh];
  else {
    if (ntab >= captab) {
      captab = captab ? captab * 2 : 1024;
      tab = realloc(tab, captab * sizeof *tab);
      if (!tab) die("out of memory", 0);
      tab[0] = 0;
    }
    r = ntab++;
  }
  tab[r] = o;
  return r;
}
static u32 *work;
static u32 nwork;
static void mark(Ref r) {
  if (r && r < ntab && tab[r] && !tab[r]->mark) {
    tab[r]->mark = 1;
    work[nwork++] = r;
  }
}
static void gc(void) {
  gcs++;
  work = xalloc(ntab * 4u);
  nwork = 0;
  for (u32 *p = stk; p < sp; p++) mark(*p);
  for (int i = 0; i < 8; i++) mark(roots[i]);
  mark(exc);
  for (Dex *d = dexes; d; d = d->next)
    for (u32 i = 0; i < d->ns; i++) mark(d->sc[i]);
  for (int i = 0; i < 1024; i++)
    for (Class *c = classes[i]; c; c = c->next) {
      mark(c->mirror);
      if (c->st)
        for (u32 k = 0; k < c->nf; k++)
          if (c->f[k].flags & ACC_STATIC && (c->f[k].type[0] == 'L' || c->f[k].type[0] == '['))
            mark(c->st[c->f[k].slot]);
    }
  while (nwork) {
    Obj *o = tab[work[--nwork]];
    u32 n = o->cls->elem ? (o->cls->elem->prim ? 0 : o->len) : o->cls->slots;
    for (u32 i = 0; i < n; i++) mark(o->d[i]);
  }
  free(work);
  if (capfree < ntab) {
    capfree = captab;
    freelist = realloc(freelist, capfree * 4u);
    if (!freelist) die("out of memory", 0);
  }
  freeh = 0;
  used = 0;
  for (u32 i = 1; i < ntab; i++) {
    Obj *o = tab[i];
    if (o && !o->mark) {
      free(o);
      tab[i] = o = 0;
    }
    if (!o)
      freelist[freeh++] = i;
    else {
      o->mark = 0;
      used += sizeof(Obj) + (o->cls->elem ? (size_t)o->len * o->cls->elem->esz : o->cls->slots * 4u);
    }
  }
  live = used;
  limit = live * 2 > (1 << 20) ? live * 2 : 1 << 20;
}
static void safepoint(void) {
  if (used > limit) gc();
}

/* ---------- dex loading ---------- */
static u32 uleb(const u8 **p) {
  u32 r = 0;
  int s = 0;
  u8 b;
  do {
    b = *(*p)++;
    r |= (u32)(b & 127) << s;
    s += 7;
  } while (b & 128);
  return r;
}
static s32 sleb(const u8 **p) {
  u32 r = 0;
  int s = 0;
  u8 b;
  do {
    b = *(*p)++;
    r |= (u32)(b & 127) << s;
    s += 7;
  } while (b & 128);
  if (s < 32 && (b & 64)) r |= ~0u << s;
  return r;
}
static const char *dstr(Dex *d, u32 i) {
  const u8 *p = d->b + rd32(d->s + i * 4);
  uleb(&p);
  return (const char *)p;
}
static const char *dtype(Dex *d, u32 i) { return dstr(d, rd32(d->t + i * 4)); }
static Dex *loaddex(const u8 *b, u32 n) {
  if (n < 112 || memcmp(b, "dex\n03", 6) || rd32(b + 40) != 0x12345678) die("not a DEX file", 0);
  if (rd32(b + 32) > n) die("the DEX file is cut short", 0);
  Dex *d = xalloc(sizeof *d);
  d->b = b;
  d->n = n;
  d->ns = rd32(b + 56);
  d->s = b + rd32(b + 60);
  d->nt = rd32(b + 64);
  d->t = b + rd32(b + 68);
  d->np = rd32(b + 72);
  d->p = b + rd32(b + 76);
  d->nf = rd32(b + 80);
  d->f = b + rd32(b + 84);
  d->nm = rd32(b + 88);
  d->m = b + rd32(b + 92);
  d->nc = rd32(b + 96);
  d->c = b + rd32(b + 100);
  d->sc = xalloc(d->ns * 4);
  d->tc = xalloc(d->nt * sizeof(void *));
  d->fc = xalloc(d->nf * sizeof(void *));
  d->mc = xalloc(d->nm * sizeof(void *));
  Dex **t = &dexes;
  while (*t) t = &(*t)->next;
  return *t = d;
}
static const char *dsig(Dex *d, u32 pi) {
  char b[4096] = "(";
  const u8 *p = d->p + pi * 12;
  u32 off = rd32(p + 8);
  size_t k = 1;
  if (off) {
    u32 n = rd32(d->b + off);
    for (u32 i = 0; i < n; i++) {
      const char *t = dtype(d, rd16(d->b + off + 4 + i * 2));
      size_t l = strlen(t);
      if (k + l > 3500) die("signature too long", 0);
      memcpy(b + k, t, l);
      k += l;
    }
  }
  b[k++] = ')';
  snprintf(b + k, sizeof b - k, "%s", dtype(d, rd32(p + 4)));
  return intern(b);
}
static int sigwords(const char *s) {
  int n = 0;
  for (s++; *s != ')'; s++) {
    n += *s == 'J' || *s == 'D' ? 2 : 1;
    while (*s == '[') {
      s++;
      if (*s != '[' && *s != 'L') goto next;
    }
    if (*s == 'L')
      while (*s != ';') s++;
  next:;
  }
  return n;
}
static Native findnative(const char *cls, const char *name);
static Class *newclass(const char *desc) {
  Class *c = xalloc(sizeof *c);
  c->desc = intern(desc);
  u32 h = hash(desc) & 1023;
  c->next = classes[h];
  classes[h] = c;
  c->esz = 4;
  return c;
}
static Ref dexstring(Dex *d, u32 i);
static Class *findclass(const char *desc) {
  u32 h = hash(desc) & 1023;
  for (Class *c = classes[h]; c; c = c->next)
    if (!strcmp(c->desc, desc)) return c;
  if (desc[0] == '[') {
    Class *e = findclass(desc + 1);
    if (!e) return 0;
    Class *c = newclass(desc);
    c->elem = e;
    c->super = cObject;
    c->vt = cObject->vt;
    c->nvt = cObject->nvt;
    c->state = 2;
    return c;
  }
  if (desc[0] != 'L') {
    Class *c = newclass(desc);
    c->prim = desc[0];
    c->state = 2;
    c->esz = strchr("ZB", desc[0]) ? 1 : strchr("CS", desc[0]) ? 2 : strchr("JD", desc[0]) ? 8 : 4;
    return c;
  }
  for (Dex *d = dexes; d; d = d->next)
    for (u32 i = 0; i < d->nc; i++) {
      const u8 *cd = d->c + i * 32;
      if (strcmp(dtype(d, rd32(cd)), desc)) continue;
      Class *sup = 0;
      u32 si = rd32(cd + 8);
      if (si != ~0u && !(sup = findclass(dtype(d, si)))) {
        fprintf(stderr, "dexmite: missing class %s (needed by %s)\n", dtype(d, si), desc);
        return 0;
      }
      Class *c = newclass(desc);
      c->dex = d;
      c->super = sup;
      c->flags = rd32(cd + 4);
      u32 io = rd32(cd + 12);
      if (io) {
        u32 n = rd32(d->b + io);
        c->ifs = xalloc(n * sizeof(void *));
        for (u32 k = 0; k < n; k++) {
          Class *f = findclass(dtype(d, rd16(d->b + io + 4 + k * 2)));
          if (f) c->ifs[c->nifs++] = f;
        }
      }
      if (sup) {
        c->slots = sup->slots;
        c->nvt = sup->nvt;
      }
      u32 off = rd32(cd + 24), nst = 0, ns = 0, ni = 0, nd = 0, nv = 0;
      const u8 *p = d->b + off;
      if (off) {
        ns = uleb(&p);
        ni = uleb(&p);
        nd = uleb(&p);
        nv = uleb(&p);
      }
      c->nf = ns + ni;
      c->f = xalloc(c->nf * sizeof(Field));
      c->nm = nd + nv;
      c->m = xalloc(c->nm * sizeof(Method));
      for (u32 k = 0, idx = 0; k < c->nf; k++) {
        if (k == ns) idx = 0;
        idx += uleb(&p);
        Field *f = &c->f[k];
        f->flags = uleb(&p) & 0xffff;
        f->cls = c;
        f->name = intern(dstr(d, rd32(d->f + idx * 8 + 4)));
        f->type = intern(dtype(d, rd16(d->f + idx * 8 + 2)));
        u32 w = f->type[0] == 'J' || f->type[0] == 'D' ? 2 : 1;
        if (k < ns) {
          f->flags |= ACC_STATIC;
          f->slot = nst;
          nst += w;
        } else {
          f->slot = c->slots;
          c->slots += w;
        }
      }
      c->st = xalloc(nst * 4u);
      c->vt = xalloc((c->nvt + nv) * sizeof(void *));
      if (sup) memcpy(c->vt, sup->vt, sup->nvt * sizeof(void *));
      for (u32 k = 0, idx = 0; k < c->nm; k++) {
        if (k == nd) idx = 0;
        idx += uleb(&p);
        Method *m = &c->m[k];
        m->flags = uleb(&p);
        u32 co = uleb(&p);
        m->cls = c;
        m->name = intern(dstr(d, rd32(d->m + idx * 8 + 4)));
        m->sig = dsig(d, rd16(d->m + idx * 8 + 2));
        m->code = co ? d->b + co : 0;
        m->vidx = -1;
        m->nins = sigwords(m->sig) + !(m->flags & ACC_STATIC);
        if (m->flags & ACC_NATIVE) m->fn = findnative(desc, m->name);
        if (k >= nd) {
          u32 v = c->flags & ACC_IFACE ? c->nvt : 0;
          for (; v < c->nvt; v++)
            if (c->vt[v]->name == m->name && c->vt[v]->sig == m->sig) break;
          c->vt[v] = m;
          m->vidx = v;
          if (v == c->nvt) c->nvt++;
        }
      }
      u32 so = rd32(cd + 28);
      if (so) {
        p = d->b + so;
        u32 n = uleb(&p);
        for (u32 k = 0; k < n && k < ns; k++) {
          u8 h2 = *p++;
          int t = h2 & 31, a = h2 >> 5;
          u64 v = 0;
          u32 *s = &c->st[c->f[k].slot];
          if (t == 0x1f) {
            *s = a;
            continue;
          }
          if (t == 0x1e) continue;
          if (t > 0x1b) die("unsupported static value", desc);
          for (int j = 0; j <= a; j++) v |= (u64)*p++ << 8 * j;
          int sh = 64 - 8 * (a + 1);
          if (t == 0x17)
            *s = dexstring(d, v);
          else if (t == 0x10)
            *s = (u32)(v << (24 - 8 * a));
          else if (t == 0x11) {
            v <<= sh;
            memcpy(s, &v, 8);
          } else if (t == 6) {
            v = (u64)((s64)(v << sh) >> sh);
            memcpy(s, &v, 8);
          } else if (t == 3)
            *s = v;
          else if (t <= 4)
            *s = (u32)((s64)(v << sh) >> sh);
        }
      }
      return c;
    }
  return 0;
}
static int isa(Class *c, Class *t) {
  if (c == t || t == cObject) return !c->prim || c == t;
  if (c->elem) return t->elem && isa(c->elem, t->elem);
  for (; c; c = c->super) {
    if (c == t) return 1;
    for (u32 i = 0; i < c->nifs; i++)
      if (isa(c->ifs[i], t)) return 1;
  }
  return 0;
}
static Method *findm(Class *c, const char *name, const char *sig) {
  for (Class *k = c; k; k = k->super)
    for (u32 i = 0; i < k->nm; i++)
      if (k->m[i].name == name && k->m[i].sig == sig) return &k->m[i];
  for (Class *k = c; k; k = k->super)
    for (u32 i = 0; i < k->nifs; i++) {
      Method *m = findm(k->ifs[i], name, sig);
      if (m && !(m->flags & ACC_ABS && k->nifs > i + 1)) return m;
    }
  return 0;
}
static Method *finddefault(Class *c, const char *name, const char *sig) {
  for (; c; c = c->super)
    for (u32 i = 0; i < c->nifs; i++) {
      Class *f = c->ifs[i];
      for (u32 k = 0; k < f->nm; k++)
        if (f->m[k].name == name && f->m[k].sig == sig && !(f->m[k].flags & ACC_ABS)) return &f->m[k];
      Method *m = finddefault(f, name, sig);
      if (m) return m;
    }
  return 0;
}
static Method *dispatch(Class *c, Method *m) {
  if (!(m->cls->flags & ACC_IFACE)) return m->vidx < 0 ? m : c->vt[m->vidx];
  static struct {
    Class *c;
    Method *k, *v;
  } cache[256];
  u32 h = ((uintptr_t)c >> 4 ^ (uintptr_t)m >> 3) & 255;
  if (cache[h].c == c && cache[h].k == m) return cache[h].v;
  Method *r = 0;
  for (int i = c->nvt; i-- && !r;)
    if (c->vt[i]->name == m->name && c->vt[i]->sig == m->sig && !(c->vt[i]->flags & ACC_ABS)) r = c->vt[i];
  if (!r) r = finddefault(c, m->name, m->sig);
  if (!r) r = m;
  cache[h].c = c;
  cache[h].k = m;
  return cache[h].v = r;
}

/* ---------- strings, exceptions ---------- */
#define CHARS(s) ((u16 *)O(O(s)->d[0])->d)
#define SLEN(s) (O(O(s)->d[0])->len)
static Ref newstr(const char *s) { /* (modified) UTF-8 -> String */
  u32 n = strlen(s), k = 0;
  u16 *t = xalloc(n * 2 + 2);
  for (const u8 *p = (const u8 *)s; *p;) {
    u32 c = *p++;
    if (c >= 0xf0 && p[0] && p[1] && p[2]) {
      c = (c & 7) << 18 | (p[0] & 63) << 12 | (p[1] & 63) << 6 | (p[2] & 63);
      p += 3;
      c -= 0x10000;
      t[k++] = 0xd800 | c >> 10;
      c = 0xdc00 | (c & 1023);
    } else if (c >= 0xe0 && p[0] && p[1]) {
      c = (c & 15) << 12 | (p[0] & 63) << 6 | (p[1] & 63);
      p += 2;
    } else if (c >= 0xc0 && p[0])
      c = (c & 31) << 6 | (*p++ & 63);
    t[k++] = c;
  }
  Ref a = alloc(findclass("[C"), k);
  memcpy(O(a)->d, t, k * 2);
  free(t);
  Ref r = alloc(cString, 0);
  O(r)->d[0] = a;
  return r;
}
static Ref dexstring(Dex *d, u32 i) { return d->sc[i] ? d->sc[i] : (d->sc[i] = newstr(dstr(d, i))); }
static char *cstr(Ref s) { /* caller frees */
  if (!s) {
    char *z = xalloc(5);
    return strcpy(z, "null");
  }
  u32 n = SLEN(s);
  u16 *c = CHARS(s);
  char *b = xalloc(n * 3 + 1), *o = b;
  for (u32 i = 0; i < n; i++) {
    u32 x = c[i];
    if (x >> 10 == 0x36 && i + 1 < n) {
      x = 0x10000 + ((x & 1023) << 10) + (c[++i] & 1023);
      *o++ = 0xf0 | x >> 18;
      *o++ = 0x80 | (x >> 12 & 63);
      *o++ = 0x80 | (x >> 6 & 63);
      *o++ = 0x80 | (x & 63);
    } else if (x < 128)
      *o++ = x;
    else if (x < 2048) {
      *o++ = 0xc0 | x >> 6;
      *o++ = 0x80 | (x & 63);
    } else {
      *o++ = 0xe0 | x >> 12;
      *o++ = 0x80 | (x >> 6 & 63);
      *o++ = 0x80 | (x & 63);
    }
  }
  return b;
}
static u32 msgslot;
static void throwx(const char *cls, const char *msg) {
  char d[128];
  snprintf(d, sizeof d, "Ljava/lang/%s;", cls);
  Class *c = findclass(d);
  if (!c) die("missing exception class", cls);
  exc = alloc(c, 0);
  trace[0] = 0;
  if (msg) {
    Ref m = newstr(msg);
    O(exc)->d[msgslot] = m;
  }
}
static Class *need(const char *desc) {
  Class *c = findclass(desc);
  if (!c) throwx("NoClassDefFoundError", desc);
  return c;
}

static void run(Method *m, u32 *args);
static int init(Class *c) { /* returns 0 if an exception is pending */
  if (c->state) return 1;
  c->state = 1;
  if (c->super && !init(c->super)) return 0;
  for (u32 i = 0; i < c->nm; i++)
    if (!strcmp(c->m[i].name, "<clinit>")) {
      run(&c->m[i], sp);
      if (exc) return 0;
    }
  c->state = 2;
  return 1;
}
static Class *rtype(Dex *d, u32 i) { return d->tc[i] ? d->tc[i] : (d->tc[i] = need(dtype(d, i))); }
static Field *rfield(Dex *d, u32 i, int st) {
  if (d->fc[i]) return d->fc[i];
  const u8 *p = d->f + i * 8;
  Class *c = rtype(d, rd16(p));
  if (!c) return 0;
  const char *n = intern(dstr(d, rd32(p + 4))), *t = intern(dtype(d, rd16(p + 2)));
  Class *q[64];
  int h = 0, e = 0;
  for (Class *k = c; k && e < 60; k = k->super) q[e++] = k;
  for (; h < e; h++) {
    for (u32 j = 0; j < q[h]->nf; j++)
      if (q[h]->f[j].name == n && q[h]->f[j].type == t && !(q[h]->f[j].flags & ACC_STATIC) == !st)
        return d->fc[i] = &q[h]->f[j];
    for (u32 j = 0; j < q[h]->nifs && e < 64; j++) q[e++] = q[h]->ifs[j];
  }
  char b[256];
  snprintf(b, sizeof b, "%s.%s", c->desc, n);
  throwx("NoSuchFieldError", b);
  return 0;
}
static Method *rmethod(Dex *d, u32 i) {
  if (d->mc[i]) return d->mc[i];
  const u8 *p = d->m + i * 8;
  Class *c = rtype(d, rd16(p));
  if (!c) return 0;
  const char *n = intern(dstr(d, rd32(p + 4))), *s = dsig(d, rd16(p + 2));
  Method *m = findm(c, n, s);
  if (!m && c->flags & ACC_IFACE) m = findm(cObject, n, s);
  if (!m) {
    char b[512];
    snprintf(b, sizeof b, "%s.%s%s", c->desc, n, s);
    throwx("NoSuchMethodError", b);
    return 0;
  }
  return d->mc[i] = m;
}

/* ---------- interpreter ---------- */
static s64 GW(const u32 *r) {
  s64 v;
  memcpy(&v, r, 8);
  return v;
}
static void SW(u32 *r, s64 v) { memcpy(r, &v, 8); }
static double GD(const u32 *r) {
  double v;
  memcpy(&v, r, 8);
  return v;
}
static void SD(u32 *r, double v) { memcpy(r, &v, 8); }
static float GF(const u32 *r) {
  float v;
  memcpy(&v, r, 4);
  return v;
}
static void SF(u32 *r, float v) { memcpy(r, &v, 4); }
static s32 d2i(double v) {
  return v != v ? 0 : v >= 2147483647.0 ? INT32_MAX : v <= -2147483648.0 ? INT32_MIN : (s32)v;
}
static s64 d2l(double v) {
  return v != v                        ? 0
         : v >= 9223372036854775807.0  ? INT64_MAX
         : v <= -9223372036854775808.0 ? INT64_MIN
                                       : (s64)v;
}
static s32 iop(int op, s32 a, s32 b) {
  switch (op) {
  case 0: return a + b;
  case 1: return a - b;
  case 2: return a * b;
  case 3:
  case 4:
    if (!b) {
      throwx("ArithmeticException", "divide by zero");
      return 0;
    }
    if (b == -1) return op == 3 ? -a : 0;
    return op == 3 ? a / b : a % b;
  case 5: return a & b;
  case 6: return a | b;
  case 7: return a ^ b;
  case 8: return a << (b & 31);
  case 9: return a >> (b & 31);
  default: return (u32)a >> (b & 31);
  }
}
static s64 lop(int op, s64 a, s64 b) {
  switch (op) {
  case 0: return a + b;
  case 1: return a - b;
  case 2: return a * b;
  case 3:
  case 4:
    if (!b) {
      throwx("ArithmeticException", "divide by zero");
      return 0;
    }
    if (b == -1) return op == 3 ? -a : 0;
    return op == 3 ? a / b : a % b;
  case 5: return a & b;
  case 6: return a | b;
  case 7: return a ^ b;
  case 8: return a << (b & 63);
  case 9: return a >> (b & 63);
  default: return (u64)a >> (b & 63);
  }
}
static double dop(int op, double a, double b) {
  return op == 0 ? a + b : op == 1 ? a - b : op == 2 ? a * b : op == 3 ? a / b : fmod(a, b);
}
static float fop(int op, float a, float b) {
  return op == 0 ? a + b : op == 1 ? a - b : op == 2 ? a * b : op == 3 ? a / b : fmodf(a, b);
}
static void binop(int op, u32 *d, const u32 *a, const u32 *b) { /* op = opcode - 0x90 */
  if (op < 11) {
    s32 v = iop(op, *a, *b);
    if (!exc) *d = v;
  } else if (op < 22) {
    s64 v = lop(op - 11, GW(a), op >= 19 ? (s32)*b : GW(b));
    if (!exc) SW(d, v);
  } else if (op < 27)
    SF(d, fop(op - 22, GF(a), GF(b)));
  else
    SD(d, dop(op - 27, GD(a), GD(b)));
}
static int cond(int op, s32 a, s32 b) {
  return op == 0 ? a == b : op == 1 ? a != b : op == 2 ? a < b : op == 3 ? a >= b : op == 4 ? a > b : a <= b;
}
static Obj *arr(Ref a, u32 i) {
  if (!a) {
    throwx("NullPointerException", "null array");
    return 0;
  }
  if (i >= O(a)->len) {
    char b[64];
    snprintf(b, sizeof b, "length=%u; index=%d", O(a)->len, (s32)i);
    throwx("ArrayIndexOutOfBoundsException", b);
    return 0;
  }
  return O(a);
}

static void run(Method *m, u32 *args) {
  if (m->fn) {
    u32 *s = sp;
    if (sp < args + m->nins) sp = args + m->nins;
    m->fn(args);
    sp = s;
    return;
  }
  if (!m->code) {
    char b[400];
    snprintf(b, sizeof b, "%s.%s%s", m->cls->desc, m->name, m->sig);
    throwx(m->flags & ACC_NATIVE ? "UnsatisfiedLinkError" : "AbstractMethodError", b);
    return;
  }
  const u8 *code = m->code;
  u32 nr = rd16(code), nin = rd16(code + 2);
  if (depth > MAXDEPTH || args + nr + 300 > stk + STACK) {
    throwx("StackOverflowError", 0);
    return;
  }
  u32 *save = sp, *R = args;
  const u16 *I = (const u16 *)(code + 16);
  u32 pc = 0;
  Dex *D = m->cls->dex;
  memmove(R + nr - nin, args, nin * 4u);
  memset(R, 0, (nr - nin) * 4u);
  sp = R + nr;
  depth++;
  for (;;) {
    u32 i = I[pc];
    int op = i & 255;
    u32 A = i >> 8, a = A & 15, b = i >> 12;
#define N1 I[pc + 1]
#define N2 I[pc + 2]
#define N32 (I[pc + 1] | (u32)I[pc + 2] << 16)
#define THROWN                                                                                               \
  {                                                                                                          \
    if (exc) goto thrown;                                                                                    \
  }
#define NPE(r)                                                                                               \
  if (!(r)) {                                                                                                \
    throwx("NullPointerException", 0);                                                                       \
    goto thrown;                                                                                             \
  }
    switch (op) {
    case 0x00: pc++; break;
    case 0x01:
    case 0x07:
      R[a] = R[b];
      pc++;
      break;
    case 0x02:
    case 0x08:
      R[A] = R[N1];
      pc += 2;
      break;
    case 0x03:
    case 0x09:
      R[N1] = R[N2];
      pc += 3;
      break;
    case 0x04:
      SW(R + a, GW(R + b));
      pc++;
      break;
    case 0x05:
      SW(R + A, GW(R + N1));
      pc += 2;
      break;
    case 0x06:
      SW(R + N1, GW(R + N2));
      pc += 3;
      break;
    case 0x0a:
    case 0x0c:
      R[A] = (u32)ret;
      pc++;
      break;
    case 0x0b:
      SW(R + A, ret);
      pc++;
      break;
    case 0x0d:
      R[A] = exc;
      exc = 0;
      pc++;
      break;
    case 0x0e: goto done;
    case 0x0f:
    case 0x11: ret = R[A]; goto done;
    case 0x10: ret = GW(R + A); goto done;
    case 0x12:
      R[a] = (s32)(s16)i >> 12;
      pc++;
      break;
    case 0x13:
      R[A] = (s16)N1;
      pc += 2;
      break;
    case 0x14:
      R[A] = N32;
      pc += 3;
      break;
    case 0x15:
      R[A] = (u32)N1 << 16;
      pc += 2;
      break;
    case 0x16:
      SW(R + A, (s16)N1);
      pc += 2;
      break;
    case 0x17:
      SW(R + A, (s32)N32);
      pc += 3;
      break;
    case 0x18: {
      s64 v;
      memcpy(&v, I + pc + 1, 8);
      SW(R + A, v);
      pc += 5;
      break;
    }
    case 0x19:
      SW(R + A, (u64)N1 << 48);
      pc += 2;
      break;
    case 0x1a:
      R[A] = dexstring(D, N1);
      pc += 2;
      break;
    case 0x1b:
      R[A] = dexstring(D, N32);
      pc += 3;
      break;
    case 0x1c: {
      Class *c = rtype(D, N1);
      if (!c) goto thrown;
      if (!c->mirror) {
        c->mirror = alloc(cClass, 0);
        memcpy(O(c->mirror)->d, &c, sizeof c);
      }
      R[A] = c->mirror;
      pc += 2;
      break;
    }
    case 0x1d:
    case 0x1e:
      NPE(R[A]);
      pc++;
      break;
    case 0x1f: {
      Class *c = rtype(D, N1);
      if (!c) goto thrown;
      if (R[A] && !isa(O(R[A])->cls, c)) {
        char t[300];
        snprintf(t, sizeof t, "%s cannot be cast to %s", O(R[A])->cls->desc, c->desc);
        throwx("ClassCastException", t);
        goto thrown;
      }
      pc += 2;
      break;
    }
    case 0x20: {
      Class *c = rtype(D, N1);
      if (!c) goto thrown;
      R[a] = R[b] && isa(O(R[b])->cls, c);
      pc += 2;
      break;
    }
    case 0x21:
      NPE(R[b]);
      R[a] = O(R[b])->len;
      pc++;
      break;
    case 0x22: {
      Class *c = rtype(D, N1);
      if (!c || !init(c)) goto thrown;
      if (c->flags & (ACC_ABS | ACC_IFACE)) {
        throwx("InstantiationError", c->desc);
        goto thrown;
      }
      safepoint();
      R[A] = alloc(c, 0);
      pc += 2;
      break;
    }
    case 0x23: {
      Class *c = rtype(D, N1);
      if (!c) goto thrown;
      if ((s32)R[b] < 0) {
        throwx("NegativeArraySizeException", 0);
        goto thrown;
      }
      safepoint();
      R[a] = alloc(c, R[b]);
      pc += 2;
      break;
    }
    case 0x24:
    case 0x25: {
      Class *c = rtype(D, N1);
      if (!c) goto thrown;
      safepoint();
      u32 n = op == 0x24 ? b : A;
      Ref r = alloc(c, n);
      for (u32 k = 0; k < n; k++) O(r)->d[k] = R[op == 0x25 ? N2 + k : k == 4 ? a : (u32)(N2 >> 4 * k & 15)];
      ret = r;
      pc += 3;
      break;
    }
    case 0x26: {
      const u16 *t = I + pc + (s32)N32;
      NPE(R[A]);
      u32 n = t[2] | (u32)t[3] << 16;
      if (n > O(R[A])->len) {
        throwx("ArrayIndexOutOfBoundsException", 0);
        goto thrown;
      }
      memcpy(O(R[A])->d, t + 4, (size_t)n * t[1]);
      pc += 3;
      break;
    }
    case 0x27:
      NPE(R[A]);
      exc = R[A];
      trace[0] = 0;
      goto thrown;
    case 0x28: pc += (s8)A; break;
    case 0x29: pc += (s16)N1; break;
    case 0x2a: pc += N32; break;
    case 0x2b: {
      const u16 *t = I + pc + (s32)N32;
      u32 k = R[A] - (t[2] | (u32)t[3] << 16);
      pc += k < t[1] ? t[4 + 2 * k] | (u32)t[5 + 2 * k] << 16 : 3;
      break;
    }
    case 0x2c: {
      const u16 *t = I + pc + (s32)N32;
      int n = t[1], lo = 0, hi = n - 1;
      u32 off = 3;
      while (lo <= hi) {
        int k = (lo + hi) / 2;
        s32 v = t[2 + 2 * k] | (u32)t[3 + 2 * k] << 16;
        if (v == (s32)R[A]) {
          off = t[2 + 2 * n + 2 * k] | (u32)t[3 + 2 * n + 2 * k] << 16;
          break;
        }
        if (v < (s32)R[A])
          lo = k + 1;
        else
          hi = k - 1;
      }
      pc += off;
      break;
    }
    case 0x2d:
    case 0x2e: {
      float x = GF(R + (N1 & 255)), y = GF(R + (N1 >> 8));
      R[A] = x > y ? 1 : x == y ? 0 : x < y ? -1 : op == 0x2d ? -1 : 1;
      pc += 2;
      break;
    }
    case 0x2f:
    case 0x30: {
      double x = GD(R + (N1 & 255)), y = GD(R + (N1 >> 8));
      R[A] = x > y ? 1 : x == y ? 0 : x < y ? -1 : op == 0x2f ? -1 : 1;
      pc += 2;
      break;
    }
    case 0x31: {
      s64 x = GW(R + (N1 & 255)), y = GW(R + (N1 >> 8));
      R[A] = x > y ? 1 : x == y ? 0 : -1;
      pc += 2;
      break;
    }
    case 0x32:
    case 0x33:
    case 0x34:
    case 0x35:
    case 0x36:
    case 0x37: pc += cond(op - 0x32, R[a], R[b]) ? (s16)N1 : 2; break;
    case 0x38:
    case 0x39:
    case 0x3a:
    case 0x3b:
    case 0x3c:
    case 0x3d: pc += cond(op - 0x38, R[A], 0) ? (s16)N1 : 2; break;
    case 0x44:
    case 0x45:
    case 0x46:
    case 0x47:
    case 0x48:
    case 0x49:
    case 0x4a: {
      u32 x = R[N1 >> 8];
      Obj *o = arr(R[N1 & 255], x);
      if (!o) goto thrown;
      switch (op) {
      case 0x45: SW(R + A, GW(o->d + 2 * x)); break;
      case 0x47:
      case 0x48: R[A] = ((s8 *)o->d)[x]; break;
      case 0x49: R[A] = ((u16 *)o->d)[x]; break;
      case 0x4a: R[A] = ((s16 *)o->d)[x]; break;
      default: R[A] = o->d[x];
      }
      pc += 2;
      break;
    }
    case 0x4b:
    case 0x4c:
    case 0x4d:
    case 0x4e:
    case 0x4f:
    case 0x50:
    case 0x51: {
      u32 x = R[N1 >> 8];
      Obj *o = arr(R[N1 & 255], x);
      if (!o) goto thrown;
      if (op == 0x4d && R[A] && !isa(O(R[A])->cls, o->cls->elem)) {
        throwx("ArrayStoreException", O(R[A])->cls->desc);
        goto thrown;
      }
      switch (op) {
      case 0x4c: SW(o->d + 2 * x, GW(R + A)); break;
      case 0x4e:
      case 0x4f: ((u8 *)o->d)[x] = R[A]; break;
      case 0x50:
      case 0x51: ((u16 *)o->d)[x] = R[A]; break;
      default: o->d[x] = R[A];
      }
      pc += 2;
      break;
    }
    case 0x52:
    case 0x53:
    case 0x54:
    case 0x55:
    case 0x56:
    case 0x57:
    case 0x58: {
      Field *f = rfield(D, N1, 0);
      if (!f) goto thrown;
      NPE(R[b]);
      u32 *s = O(R[b])->d + f->slot;
      if (op == 0x53)
        SW(R + a, GW(s));
      else
        R[a] = *s;
      pc += 2;
      break;
    }
    case 0x59:
    case 0x5a:
    case 0x5b:
    case 0x5c:
    case 0x5d:
    case 0x5e:
    case 0x5f: {
      Field *f = rfield(D, N1, 0);
      if (!f) goto thrown;
      NPE(R[b]);
      u32 *s = O(R[b])->d + f->slot;
      if (op == 0x5a)
        SW(s, GW(R + a));
      else
        *s = R[a];
      pc += 2;
      break;
    }
    case 0x60:
    case 0x61:
    case 0x62:
    case 0x63:
    case 0x64:
    case 0x65:
    case 0x66: {
      Field *f = rfield(D, N1, 1);
      if (!f || !init(f->cls)) goto thrown;
      u32 *s = f->cls->st + f->slot;
      if (op == 0x61)
        SW(R + A, GW(s));
      else
        R[A] = *s;
      pc += 2;
      break;
    }
    case 0x67:
    case 0x68:
    case 0x69:
    case 0x6a:
    case 0x6b:
    case 0x6c:
    case 0x6d: {
      Field *f = rfield(D, N1, 1);
      if (!f || !init(f->cls)) goto thrown;
      u32 *s = f->cls->st + f->slot;
      if (op == 0x68)
        SW(s, GW(R + A));
      else
        *s = R[A];
      pc += 2;
      break;
    }
    case 0x6e:
    case 0x6f:
    case 0x70:
    case 0x71:
    case 0x72:
    case 0x74:
    case 0x75:
    case 0x76:
    case 0x77:
    case 0x78: {
      Method *t = rmethod(D, N1);
      if (!t) goto thrown;
      u32 *out = sp, w = N2, n;
      int kind = op;
      if ((op == 0x71 || op == 0x77) && t->cls->state != 2 && !init(t->cls))
        goto thrown; /* before the arguments: <clinit> uses the same stack */
      if (op < 0x74) {
        n = b;
        for (u32 k = 0; k < n; k++) out[k] = R[k == 4 ? a : w >> 4 * k & 15];
      } else {
        n = A;
        memcpy(out, R + w, n * 4u);
        kind -= 6;
      }
      if (kind != 0x71) {
        if (!out[0]) {
          char z[300];
          snprintf(z, sizeof z, "%s.%s on null", t->cls->desc, t->name);
          throwx("NullPointerException", z);
          goto thrown;
        }
        if (kind == 0x6e || kind == 0x72)
          t = dispatch(O(out[0])->cls, t);
        else if (kind == 0x6f && !(t->cls->flags & ACC_IFACE))
          t = dispatch(m->cls->super, t);
      }
      run(t, out);
      THROWN;
      pc += 3;
      break;
    }
    case 0x7b:
      R[a] = -R[b];
      pc++;
      break;
    case 0x7c:
      R[a] = ~R[b];
      pc++;
      break;
    case 0x7d:
      SW(R + a, -GW(R + b));
      pc++;
      break;
    case 0x7e:
      SW(R + a, ~GW(R + b));
      pc++;
      break;
    case 0x7f:
      SF(R + a, -GF(R + b));
      pc++;
      break;
    case 0x80:
      SD(R + a, -GD(R + b));
      pc++;
      break;
    case 0x81:
      SW(R + a, (s32)R[b]);
      pc++;
      break;
    case 0x82:
      SF(R + a, (float)(s32)R[b]);
      pc++;
      break;
    case 0x83:
      SD(R + a, (s32)R[b]);
      pc++;
      break;
    case 0x84:
      R[a] = (u32)GW(R + b);
      pc++;
      break;
    case 0x85:
      SF(R + a, (float)GW(R + b));
      pc++;
      break;
    case 0x86:
      SD(R + a, (double)GW(R + b));
      pc++;
      break;
    case 0x87:
      R[a] = d2i(GF(R + b));
      pc++;
      break;
    case 0x88:
      SW(R + a, d2l(GF(R + b)));
      pc++;
      break;
    case 0x89:
      SD(R + a, GF(R + b));
      pc++;
      break;
    case 0x8a:
      R[a] = d2i(GD(R + b));
      pc++;
      break;
    case 0x8b:
      SW(R + a, d2l(GD(R + b)));
      pc++;
      break;
    case 0x8c:
      SF(R + a, (float)GD(R + b));
      pc++;
      break;
    case 0x8d:
      R[a] = (s8)R[b];
      pc++;
      break;
    case 0x8e:
      R[a] = (u16)R[b];
      pc++;
      break;
    case 0x8f:
      R[a] = (s16)R[b];
      pc++;
      break;
    default:
      if (op >= 0x90 && op <= 0xaf) {
        binop(op - 0x90, R + A, R + (N1 & 255), R + (N1 >> 8));
        THROWN;
        pc += 2;
      } else if (op >= 0xb0 && op <= 0xcf) {
        binop(op - 0xb0, R + a, R + a, R + b);
        THROWN;
        pc++;
      } else if (op >= 0xd0 && op <= 0xe2) {
        int l16 = op < 0xd8, k = op - (l16 ? 0xd0 : 0xd8);
        u32 d = l16 ? a : A;
        s32 x = R[l16 ? b : N1 & 255], y = l16 ? (s16)N1 : (s8)(N1 >> 8);
        s32 v = k == 1 ? y - x : iop(k, x, y);
        THROWN;
        R[d] = v;
        pc += 2;
      } else {
        char t[80];
        snprintf(t, sizeof t, "opcode 0x%02x is not implemented", op);
        throwx("VerifyError", t);
        goto thrown;
      }
    }
    continue;
  thrown:;
    {
      u32 nt = rd16(code + 6), len = rd32(code + 12);
      const u8 *t = code + 16 + ((len + 1) & ~1u) * 2, *hl = t + nt * 8;
      int hit = 0;
      sp = R + nr;
      for (u32 k = 0; k < nt && !hit; k++, t += 8) {
        u32 s = rd32(t);
        if (pc < s || pc >= s + rd16(t + 4)) continue;
        const u8 *h = hl + rd16(t + 6);
        s32 n = sleb(&h), all = n <= 0;
        if (n < 0) n = -n;
        while (n-- && !hit) {
          u32 ty = uleb(&h), ad = uleb(&h);
          Class *c = D->tc[ty] ? D->tc[ty] : findclass(dtype(D, ty));
          if (c && isa(O(exc)->cls, c)) {
            pc = ad;
            hit = 1;
          }
        }
        if (!hit && all) {
          pc = uleb(&h);
          hit = 1;
        }
        break;
      }
      if (hit) {
        if ((I[pc] & 255) != 0x0d) exc = 0;
        continue;
      }
      size_t k = strlen(trace);
      if (k < sizeof trace - 200)
        snprintf(trace + k, sizeof trace - k, "    at %.90s.%.60s\n", m->cls->desc, m->name);
      break;
    }
  }
done:
  sp = save;
  depth--;
}
static Method *getm(Class *c, const char *n, const char *s) {
  Method *m = c ? findm(c, intern(n), intern(s)) : 0;
  return m;
}
static void check(void) { /* report an uncaught exception and exit */
  if (!exc) return;
  Ref e = exc;
  exc = 0;
  roots[7] = e;
  char tr[sizeof trace];
  strcpy(tr, trace);
  Method *ts = dispatch(O(e)->cls, getm(cObject, "toString", "()Ljava/lang/String;"));
  sp[0] = e;
  run(ts, sp);
  char *s = exc ? cstr(0) : cstr((Ref)ret), *b = xalloc(strlen(s) + sizeof tr + 40);
  fflush(stdout);
  sprintf(b, "App crashed: %s\n%s", s, tr);
  die(b, 0);
}
static void callstatic(const char *cls, const char *n, const char *s, int na, u32 *a) {
  Class *c = findclass(cls);
  Method *m = getm(c, n, s);
  if (!m) die("missing boot method", n);
  init(c);
  check();
  for (int i = 0; i < na; i++) sp[i] = a[i];
  run(m, sp);
  check();
}

/* ---------- screen ---------- */
#define SCRW 360
#define SCRH 640
static u32 *fb;
static int cl, ct, cr = SCRW, cb = SCRH;
static void px(int x, int y, u32 c, int cov) {
  if (x < cl || y < ct || x >= cr || y >= cb) return;
  int al = (c >> 24) * cov / 255;
  u32 o = fb[y * SCRW + x], r = 0;
  for (int s = 0; s < 24; s += 8) {
    int q = o >> s & 255;
    r |= (u32)(q + ((int)(c >> s & 255) - q) * al / 255) << s;
  }
  fb[y * SCRW + x] = r;
}
static void rrect(int x, int y, int w, int h, float rad, u32 c) {
  if (rad > w / 2.f) rad = w / 2.f;
  if (rad > h / 2.f) rad = h / 2.f;
  for (int j = y < ct ? ct - y : 0; j < h && y + j < cb; j++)
    for (int i = x < cl ? cl - x : 0; i < w && x + i < cr; i++) {
      float dx = i + .5f < rad       ? rad - i - .5f
                 : i + .5f > w - rad ? i + .5f - w + rad
                                     : 0,
            dy = j + .5f < rad       ? rad - j - .5f
                 : j + .5f > h - rad ? j + .5f - h + rad
                                     : 0;
      int cov = 255;
      if (dx > 0 && dy > 0) {
        float k = rad - sqrtf(dx * dx + dy * dy) + .5f;
        cov = k <= 0 ? 0 : k >= 1 ? 255 : (int)(k * 255);
      }
      if (cov) px(x + i, y + j, c, cov);
    }
}
static void glyph(int ch, int x, int y, int s, u32 c) {
  if (ch > 127) ch = '?';
  for (int j = 0; j < 8 * s; j++)
    for (int i = 0; i < 8 * s; i++)
      if (font8x8_basic[ch][j / s] >> (i / s) & 1) px(x + i, y + j, c, 255);
}

/* ---------- native methods ---------- */
static u64 nanos(void) {
#ifdef _WIN32
  LARGE_INTEGER f, c;
  QueryPerformanceFrequency(&f);
  QueryPerformanceCounter(&c);
  return (u64)((double)c.QuadPart / f.QuadPart * 1e9);
#else
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return t.tv_sec * 1000000000ull + t.tv_nsec;
#endif
}
static void retd(double d) { memcpy(&ret, &d, 8); }
static void n_getClass(u32 *a) {
  Class *c = O(a[0])->cls;
  if (!c->mirror) {
    c->mirror = alloc(cClass, 0);
    memcpy(O(c->mirror)->d, &c, sizeof c);
  }
  ret = c->mirror;
}
static void n_hash(u32 *a) { ret = a[0] * 2654435761u >> 4; }
static void n_clone(u32 *a) {
  Class *c = O(a[0])->cls;
  size_t n = c->elem ? (size_t)O(a[0])->len * c->elem->esz : c->slots * 4u;
  Ref r = alloc(c, O(a[0])->len);
  memcpy(O(r)->d, O(a[0])->d, n);
  ret = r;
}
static void n_copy(u32 *a) {
  if (!a[0] || !a[2]) {
    throwx("NullPointerException", 0);
    return;
  }
  Obj *s = O(a[0]), *d = O(a[2]);
  s32 x = a[1], y = a[3], n = a[4];
  if (!s->cls->elem || !d->cls->elem || s->cls->elem->prim != d->cls->elem->prim) {
    throwx("ArrayStoreException", 0);
    return;
  }
  if (x < 0 || y < 0 || n < 0 || (s64)x + n > s->len || (s64)y + n > d->len) {
    throwx("ArrayIndexOutOfBoundsException", "arraycopy");
    return;
  }
  if (!s->cls->elem->prim && !isa(s->cls->elem, d->cls->elem))
    for (s32 k = 0; k < n; k++)
      if (s->d[x + k] && !isa(O(s->d[x + k])->cls, d->cls->elem)) {
        throwx("ArrayStoreException", 0);
        return;
      }
  int z = s->cls->elem->esz;
  memmove((u8 *)d->d + (size_t)y * z, (u8 *)s->d + (size_t)x * z, (size_t)n * z);
}
static void n_millis(u32 *a) {
  (void)a;
#ifdef _WIN32
  FILETIME f;
  GetSystemTimeAsFileTime(&f);
  ret = (((u64)f.dwHighDateTime << 32 | f.dwLowDateTime) - 116444736000000000ull) / 10000;
#else
  struct timespec t;
  clock_gettime(CLOCK_REALTIME, &t);
  ret = t.tv_sec * 1000ull + t.tv_nsec / 1000000;
#endif
}
static void n_nanos(u32 *a) {
  (void)a;
  ret = nanos();
}
static void n_gc(u32 *a) {
  (void)a;
  gc();
}
static void n_exit(u32 *a) {
  fflush(stdout);
  exit(a[0]);
}
static void n_name(u32 *a) {
  Class *c;
  memcpy(&c, O(a[0])->d, sizeof c);
  char b[512];
  snprintf(b, sizeof b, "%s", c->desc);
  if (c->prim) {
    static const char *k = "ZBCSIJFDV",
                      *v[] = {"boolean", "byte", "char", "short", "int", "long", "float", "double", "void"};
    ret = newstr(v[strchr(k, c->prim) - k]);
    return;
  }
  for (char *p = b; *p; p++)
    if (*p == '/') *p = '.';
  if (b[0] == 'L') {
    b[strlen(b) - 1] = 0;
    ret = newstr(b + 1);
  } else
    ret = newstr(b);
}
static Ref mirror(Class *c) {
  if (!c->mirror) {
    c->mirror = alloc(cClass, 0);
    memcpy(O(c->mirror)->d, &c, sizeof c);
  }
  return c->mirror;
}
static void n_comp(u32 *a) {
  Class *c;
  memcpy(&c, O(a[0])->d, sizeof c);
  ret = c->elem ? mirror(c->elem) : 0;
}
static void n_newarr(u32 *a) {
  if (!a[0]) {
    throwx("NullPointerException", 0);
    return;
  }
  if ((s32)a[1] < 0) {
    throwx("NegativeArraySizeException", 0);
    return;
  }
  Class *c;
  memcpy(&c, O(a[0])->d, sizeof c);
  char d[512];
  snprintf(d, sizeof d, "[%s", c->desc);
  safepoint();
  ret = alloc(findclass(d), a[1]);
}
static void n_write(u32 *a) {
  char *s = cstr(a[1]);
  fputs(s, stdout);
  free(s);
}
static void fmtnum(double v, int isf) {
  char b[40], o[60];
  if (v != v) {
    ret = newstr("NaN");
    return;
  }
  if (isinf(v)) {
    ret = newstr(v > 0 ? "Infinity" : "-Infinity");
    return;
  }
  if (v == 0) {
    ret = newstr(signbit(v) ? "-0.0" : "0.0");
    return;
  }
  for (int p = 0; p < 17; p++) {
    snprintf(b, sizeof b, "%.*e", p, fabs(v));
    if (isf ? strtof(b, 0) == (float)fabs(v) : strtod(b, 0) == fabs(v)) break;
  }
  int e = atoi(strchr(b, 'e') + 1), n = 0, k = 0;
  char dg[24];
  for (char *p = b; *p != 'e'; p++)
    if (*p >= '0' && *p <= '9') dg[n++] = *p;
  if (v < 0) o[k++] = '-';
  if (e >= -3 && e < 7) {
    if (e < 0) {
      o[k++] = '0';
      o[k++] = '.';
      for (int i = -1; i > e; i--) o[k++] = '0';
      for (int i = 0; i < n; i++) o[k++] = dg[i];
    } else {
      for (int i = 0; i <= e || i < n; i++) {
        if (i == e + 1) o[k++] = '.';
        o[k++] = i < n ? dg[i] : '0';
      }
      if (n <= e + 1) {
        o[k++] = '.';
        o[k++] = '0';
      }
    }
    o[k] = 0;
  } else {
    o[k++] = dg[0];
    o[k++] = '.';
    if (n == 1) o[k++] = '0';
    for (int i = 1; i < n; i++) o[k++] = dg[i];
    sprintf(o + k, "E%d", e);
  }
  ret = newstr(o);
}
static void n_dstr(u32 *a) { fmtnum(GD(a), 0); }
static void n_fstr(u32 *a) { fmtnum(GF(a), 1); }
static void n_parse(u32 *a) {
  if (!a[0]) {
    throwx("NullPointerException", 0);
    return;
  }
  char *s = cstr(a[0]), *e;
  double d = strtod(s, &e);
  while (*e == ' ') e++;
  if (e == s || *e)
    throwx("NumberFormatException", s);
  else
    retd(d);
  free(s);
}
static void n_bits2(u32 *a) { ret = GW(a); }
static void n_bits1(u32 *a) { ret = a[0]; }
#define M1(n, f)                                                                                             \
  static void n_##n(u32 *a) { retd(f(GD(a))); }
M1(sin, sin)
M1(cos, cos)
M1(tan, tan)
M1(asin, asin) M1(acos, acos) M1(atan, atan) M1(sqrt, sqrt) M1(exp, exp) M1(log, log) M1(log10, log10)
    M1(floor, floor) M1(ceil, ceil) static void n_pow(u32 *a) {
  retd(pow(GD(a), GD(a + 2)));
}
static void n_atan2(u32 *a) { retd(atan2(GD(a), GD(a + 2))); }
static void n_rect(u32 *a) { rrect(a[0], a[1], a[2], a[3], GF(a + 4), a[5]); }
static void n_text(u32 *a) {
  Ref s = a[0];
  u32 n = SLEN(s);
  for (u32 i = 0; i < n; i++) glyph(CHARS(s)[i], a[1] + i * 8 * a[3], a[2], a[3], a[4]);
}
static void n_clip(u32 *a) {
  cl = (s32)a[0] < 0 ? 0 : a[0];
  ct = (s32)a[1] < 0 ? 0 : a[1];
  cr = (s32)a[2] > SCRW ? SCRW : a[2];
  cb = (s32)a[3] > SCRH ? SCRH : a[3];
}

static const struct {
  const char *c, *n;
  Native f;
} natives[] = {
    {"java/lang/Object", "getClass", n_getClass},
    {"java/lang/Object", "hashCode", n_hash},
    {"java/lang/Object", "clone", n_clone},
    {"java/lang/System", "arraycopy", n_copy},
    {"java/lang/System", "currentTimeMillis", n_millis},
    {"java/lang/System", "nanoTime", n_nanos},
    {"java/lang/System", "gc", n_gc},
    {"java/lang/System", "exit", n_exit},
    {"java/lang/System", "identityHashCode", n_hash},
    {"java/lang/Class", "getName", n_name},
    {"java/lang/Class", "getComponentType", n_comp},
    {"java/lang/reflect/Array", "make", n_newarr},
    {"java/io/PrintStream", "write", n_write},
    {"java/lang/Double", "toString", n_dstr},
    {"java/lang/Double", "parseDouble", n_parse},
    {"java/lang/Double", "doubleToLongBits", n_bits2},
    {"java/lang/Double", "longBitsToDouble", n_bits2},
    {"java/lang/Float", "toString", n_fstr},
    {"java/lang/Float", "floatToIntBits", n_bits1},
    {"java/lang/Float", "intBitsToFloat", n_bits1},
#define MT(n) {"java/lang/Math", #n, n_##n}
    MT(sin),
    MT(cos),
    MT(tan),
    MT(asin),
    MT(acos),
    MT(atan),
    MT(atan2),
    MT(sqrt),
    MT(exp),
    MT(log),
    MT(log10),
    MT(pow),
    MT(floor),
    MT(ceil),
    {"dexmite/Host", "rect", n_rect},
    {"dexmite/Host", "text", n_text},
    {"dexmite/Host", "clip", n_clip},
};
static Native findnative(const char *c, const char *n) {
  size_t l = strlen(c) - 2;
  for (size_t i = 0; i < sizeof natives / sizeof *natives; i++)
    if (strlen(natives[i].c) == l && !memcmp(natives[i].c, c + 1, l) && !strcmp(natives[i].n, n))
      return natives[i].f;
  return 0;
}

/* ---------- app lifecycle ---------- */
static Dex *app;
static void vmstart(void) {
  stk = sp = xalloc(STACK * 4);
  loaddex(boot_dex, sizeof boot_dex);
  cObject = findclass("Ljava/lang/Object;");
  cString = findclass("Ljava/lang/String;");
  cClass = findclass("Ljava/lang/Class;");
  cThrowable = findclass("Ljava/lang/Throwable;");
  for (u32 i = 0; i < cThrowable->nf; i++)
    if (!strcmp(cThrowable->f[i].name, "msg")) msgslot = cThrowable->f[i].slot;
}
static void loadapp(const char *path) {
  u32 n;
  u8 *b = readfile(path, &n);
  if (n > 4 && !memcmp(b, "PK", 2)) {
    u32 k;
    char nm[32];
    u8 *d = unzip(b, n, "classes.dex", &k);
    if (!d) die("no classes.dex in", path);
    app = loaddex(d, k);
    for (int i = 2; snprintf(nm, sizeof nm, "classes%d.dex", i), (d = unzip(b, n, nm, &k)); i++)
      loaddex(d, k);
    free(b);
  } else
    app = loaddex(b, n);
}
static int startapp(void) { /* 1 = has a UI */
  Class *act = findclass("Landroid/app/Activity;");
  for (Dex *d = app; d; d = d->next)
    for (u32 i = 0; i < d->nc; i++) {
      const u8 *cd = d->c + i * 32;
      if (rd32(cd + 4) & (ACC_ABS | ACC_IFACE)) continue;
      Class *c = findclass(dtype(d, rd32(cd)));
      if (!c || !isa(c, act)) continue;
      if (!init(c)) check();
      Method *m = getm(c, "<init>", "()V");
      if (!m) continue;
      roots[0] = alloc(c, 0);
      sp[0] = roots[0];
      run(m, sp);
      check();
      callstatic("Ldexmite/Host;", "start", "(Landroid/app/Activity;)V", 1, &roots[0]);
      return 1;
    }
  for (u32 i = 0; i < app->nc; i++) {
    Class *c = findclass(dtype(app, rd32(app->c + i * 32)));
    Method *m = getm(c, "main", "([Ljava/lang/String;)V");
    if (m && m->flags & ACC_STATIC) {
      Ref a = alloc(findclass("[Ljava/lang/String;"), 0);
      roots[0] = a;
      callstatic(c->desc, "main", "([Ljava/lang/String;)V", 1, &a);
      fflush(stdout);
      return 0;
    }
  }
  die("no Activity that Dexmite can start was found", 0);
  return 0;
}
static void touch(int act, int x, int y) {
  u32 a[3] = {act, x, y};
  callstatic("Ldexmite/Host;", "touch", "(III)V", 3, a);
}
static int tick(void) {
  callstatic("Ldexmite/Host;", "tick", "()Z", 0, 0);
  return (int)ret;
}

#ifdef _WIN32
static void home(void) {
  const char *l[] = {"Dexmite", "drag an APK here"};
  rrect(0, 0, SCRW, SCRH, 0, 0xff101418);
  rrect(130, 200, 100, 80, 24, 0xff3ddc84);
  rrect(152, 226, 14, 14, 7, 0xff101418);
  rrect(194, 226, 14, 14, 7, 0xff101418);
  for (int k = 0; k < 2; k++) {
    int s = k ? 2 : 4, w = strlen(l[k]) * 8 * s;
    for (int i = 0; l[k][i]; i++)
      glyph(l[k][i], (SCRW - w) / 2 + i * 8 * s, k ? 370 : 315, s, k ? 0xff9aa4ad : 0xffffffff);
  }
}
static LRESULT CALLBACK wndproc(HWND w, UINT msg, WPARAM wp, LPARAM lp) {
  RECT r;
  switch (msg) {
  case WM_PAINT: {
    PAINTSTRUCT ps;
    HDC dc = BeginPaint(w, &ps);
    GetClientRect(w, &r);
    BITMAPINFO bi = {{sizeof bi.bmiHeader, SCRW, -SCRH, 1, 32, BI_RGB, 0, 0, 0, 0, 0}, {{0, 0, 0, 0}}};
    StretchDIBits(dc, 0, 0, r.right, r.bottom, 0, 0, SCRW, SCRH, fb, &bi, DIB_RGB_COLORS, SRCCOPY);
    EndPaint(w, &ps);
    return 0;
  }
  case WM_ERASEBKGND: return 1;
  case WM_TIMER:
    if (ui && tick()) InvalidateRect(w, 0, 0);
    return 0;
  case WM_LBUTTONDOWN:
  case WM_LBUTTONUP:
  case WM_MOUSEMOVE:
    if (!ui || (msg == WM_MOUSEMOVE && !(wp & MK_LBUTTON))) return 0;
    if (msg == WM_LBUTTONDOWN)
      SetCapture(w);
    else if (msg == WM_LBUTTONUP)
      ReleaseCapture();
    GetClientRect(w, &r);
    if (!r.right || !r.bottom) return 0;
    touch(msg == WM_LBUTTONDOWN ? 0
          : msg == WM_LBUTTONUP ? 1
                                : 2,
          (s16)LOWORD(lp) * SCRW / r.right, (s16)HIWORD(lp) * SCRH / r.bottom);
    if (tick()) InvalidateRect(w, 0, 0);
    return 0;
  case WM_DROPFILES: { /* a fresh process per app keeps every app isolated from the last one */
    static wchar_t f[8192], me[8192], c[2 * 8192 + 8];
    STARTUPINFOW si = {0};
    si.cb = sizeof si;
    PROCESS_INFORMATION pi;
    UINT got = DragQueryFileW((HDROP)wp, 0, f, 8192);
    DragFinish((HDROP)wp);
    if (!got) return 0;
    GetModuleFileNameW(0, me, 8192);
    wcscpy(c, L"\"");
    wcscat(c, me);
    wcscat(c, L"\" \"");
    wcscat(c, f);
    wcscat(c, L"\"");
    if (CreateProcessW(me, c, 0, 0, 0, 0, 0, 0, &si, &pi)) {
      CloseHandle(pi.hThread);
      CloseHandle(pi.hProcess);
      PostQuitMessage(0);
    }
    return 0;
  }
  case WM_DESTROY: PostQuitMessage(0); return 0;
  }
  return DefWindowProcA(w, msg, wp, lp);
}
static void window(void) {
  WNDCLASSA wc = {0};
  wc.lpfnWndProc = wndproc;
  wc.hInstance = GetModuleHandle(0);
  wc.lpszClassName = "Dexmite";
  wc.hCursor = LoadCursor(0, IDC_ARROW);
  RegisterClassA(&wc);
  RECT r = {0, 0, SCRW, SCRH};
  DWORD st = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_THICKFRAME;
  AdjustWindowRect(&r, st, 0);
  HWND w = CreateWindowExA(WS_EX_ACCEPTFILES, "Dexmite", "Dexmite", st, CW_USEDEFAULT, CW_USEDEFAULT,
                           r.right - r.left, r.bottom - r.top, 0, 0, wc.hInstance, 0);
  ShowWindow(w, SW_SHOW);
  SetTimer(w, 1, 16, 0);
  MSG m;
  while (GetMessage(&m, 0, 0, 0) > 0) {
    TranslateMessage(&m);
    DispatchMessage(&m);
  }
}
#endif

static void shot(const char *path) {
  FILE *f = openfile(path, "wb");
  if (!f) die("cannot write", path);
  fprintf(f, "P6\n%d %d\n255\n", SCRW, SCRH);
  for (int i = 0; i < SCRW * SCRH; i++) {
    fputc(fb[i] >> 16 & 255, f);
    fputc(fb[i] >> 8 & 255, f);
    fputc(fb[i] & 255, f);
  }
  fclose(f);
}
int main(int argc, char **argv) {
  const char *path = 0;
  int stats = 0;
#ifdef _WIN32
  if (AttachConsole(ATTACH_PARENT_PROCESS)) {
    if (_fileno(stdout) < 0) freopen("CONOUT$", "w", stdout);
    if (_fileno(stderr) < 0) freopen("CONOUT$", "w", stderr);
  }
  wchar_t **wa =
      CommandLineToArgvW(GetCommandLineW(), &argc); /* the plain argv has already lost non-ANSI letters */
  if (wa) {
    argv = xalloc((argc + 1) * sizeof *argv);
    for (int i = 0; i < argc; i++) argv[i] = utf8(wa[i]);
    LocalFree(wa);
  }
#endif
  for (int i = 1; i < argc; i++) {
    if (!strcmp(argv[i], "--shot") || !strcmp(argv[i], "--tap") || !strcmp(argv[i], "--wait")) {
      headless = 1;
      i++;
    } else if (!strcmp(argv[i], "--stats"))
      stats = 1;
    else
      path = argv[i];
  }
  if (path && !strcmp(path, "--version")) {
    puts("dexmite " VERSION);
    return 0;
  }
  fb = xalloc(SCRW * SCRH * 4);
  int hasui = 0;
  if (path) {
    vmstart();
    loadapp(path);
    hasui = startapp();
    if (hasui) tick();
  }
#ifdef _WIN32
  if (!path || (hasui && !headless)) {
    ui = hasui;
    if (!path) home();
    window();
  }
#else
  if (!path) {
    puts("usage: dexmite app.apk|classes.dex [--tap x,y] [--wait ms] [--shot out.ppm] [--stats]\n       "
         "dexmite --version");
    return 1;
  }
#endif
  if (hasui && headless)
    for (int i = 1; i + 1 < argc; i++) { /* scripted UI, in argument order */
      if (!strcmp(argv[i], "--tap")) {
        const char *comma = strchr(argv[++i], ',');
        if (!comma) die("--tap needs x,y but got", argv[i]);
        int x = atoi(argv[i]), y = atoi(comma + 1);
        touch(0, x, y);
        touch(1, x, y);
        tick();
      } else if (!strcmp(argv[i], "--wait")) {
        u64 e = nanos() + (u64)atoi(argv[++i]) * 1000000;
        while (nanos() < e) tick();
      } else if (!strcmp(argv[i], "--shot"))
        shot(argv[++i]);
    }
  if (stats) {
    fflush(stdout);
    fprintf(stderr, "heap %u KB, %d GCs", (unsigned)(used / 1024), gcs);
#ifdef __linux__
    char l[200];
    FILE *f = fopen("/proc/self/status", "r");
    while (f && fgets(l, sizeof l, f))
      if (!strncmp(l, "VmHWM", 5) || !strncmp(l, "RssAnon", 7)) {
        l[strcspn(l, "\n")] = 0;
        fprintf(stderr, ", %s", l);
      }
#endif
    fputc('\n', stderr);
  }
  return 0;
}
