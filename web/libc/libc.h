/* The few C library functions dexmite.c needs, for a freestanding WebAssembly build. */
#ifndef DEXMITE_LIBC_H
#define DEXMITE_LIBC_H
#include <stddef.h>
#include <stdint.h>
#include <stdarg.h>
typedef struct {
  int fd;
  long pos;
} FILE;
extern FILE libc_files[3];
#define stdin (&libc_files[0])
#define stdout (&libc_files[1])
#define stderr (&libc_files[2])
#define SEEK_SET 0
#define SEEK_END 2
FILE *fopen(const char *, const char *);
int fclose(FILE *);
int fseek(FILE *, long, int);
long ftell(FILE *);
void rewind(FILE *);
size_t fread(void *, size_t, size_t, FILE *);
int fputs(const char *, FILE *);
int fputc(int, FILE *);
int puts(const char *);
int fflush(FILE *);
int fprintf(FILE *, const char *, ...);
int sprintf(char *, const char *, ...);
int snprintf(char *, size_t, const char *, ...);
int sscanf(const char *, const char *, ...);
void *malloc(size_t);
void *calloc(size_t, size_t);
void *realloc(void *, size_t);
void free(void *);
_Noreturn void exit(int);
int atoi(const char *);
double strtod(const char *, char **);
float strtof(const char *, char **);
void *memcpy(void *, const void *, size_t);
void *memmove(void *, const void *, size_t);
void *memset(void *, int, size_t);
int memcmp(const void *, const void *, size_t);
size_t strlen(const char *);
int strcmp(const char *, const char *);
int strncmp(const char *, const char *, size_t);
char *strcpy(char *, const char *);
char *strchr(const char *, int);
size_t strcspn(const char *, const char *);
/* Built with -fno-builtin, so ask for inlined copies by name. */
#define memcpy(d, s, n) __builtin_memcpy(d, s, n)
#define memset(d, c, n) __builtin_memset(d, c, n)
#define JS(n) __attribute__((import_module("env"), import_name(#n)))
JS(sin) double sin(double);
JS(cos) double cos(double);
JS(tan) double tan(double);
JS(asin) double asin(double);
JS(acos) double acos(double);
JS(atan) double atan(double);
JS(atan2) double atan2(double, double);
JS(exp) double exp(double);
JS(log) double log(double);
JS(log10) double log10(double);
JS(pow) double pow(double, double);
JS(fmod) double fmod(double, double);
static inline float fmodf(float a, float b) { return (float)fmod(a, b); }
static inline double sqrt(double v) { return __builtin_sqrt(v); }
static inline float sqrtf(float v) { return __builtin_sqrtf(v); }
static inline double floor(double v) { return __builtin_floor(v); }
static inline double ceil(double v) { return __builtin_ceil(v); }
static inline double fabs(double v) { return __builtin_fabs(v); }
#define isinf(v) __builtin_isinf(v)
#define signbit(v) __builtin_signbit(v)
struct timespec {
  int64_t tv_sec;
  long tv_nsec;
};
#define CLOCK_MONOTONIC 1
#define CLOCK_REALTIME 0
int clock_gettime(int, struct timespec *);
#endif
