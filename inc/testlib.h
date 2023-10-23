#include "memlib.h"
#include "mm.h"
#include <assert.h>
#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define MAXLINE 1024 /* max string size */
/*
 * Alignment requirement in bytes (either 4 or 8)
 */
#define ALIGNMENT 8

/* Summarizes the important stats for some malloc function on some trace */
typedef struct
{
  /* set in read_trace */
  char filename[MAXLINE];
  double ops; /* number of ops (malloc/free/realloc) in the trace */
  int valid;  /* was the trace processed correctly by the allocator? */
} stats_t;

typedef struct range_t
{
  char *lo;             /* low payload address */
  char *hi;             /* high payload address */
  struct range_t *next; /* next list element */
  int index;            /* same index as free; for debugging */
} range_t;

/* Characterizes a single trace operation (allocator request) */
typedef struct
{
  enum
  {
    ALLOC,
    FREE,
    REALLOC
  } type;      /* type of request */
  int index;   /* index for free() to use later */
  size_t size; /* byte size of alloc/realloc request */
} traceop_t;

/* Holds the information for one trace file*/
typedef struct
{
  char filename[MAXLINE];
  int ignore_ranges;    /* don't check ranges (i.e. this is too big) */
  int num_ids;          /* number of alloc/realloc ids */
  int num_ops;          /* number of distinct requests */
  int weight;           /* weight for this trace (unused) */
  traceop_t *ops;       /* array of requests */
  char **blocks;        /* array of ptrs returned by malloc/realloc... */
  size_t *block_sizes;  /* ... and a corresponding array of payload sizes */
  int *block_rand_base; /* index into random_data, if debug is on */
} trace_t;

void malloc_error (const trace_t *trace, int opnum, const char *fmt, ...)
    __attribute__ ((format (printf, 3, 4)));
void unix_error (const char *fmt, ...)
    __attribute__ ((format (printf, 1, 2), noreturn));
void app_error (const char *fmt, ...)
    __attribute__ ((format (printf, 1, 2), noreturn));
int eval_mm_valid (trace_t *trace, range_t **ranges);
int run_tests (const char *tracedir, char *tracefile, stats_t *mm_stats,
               range_t *ranges);
void change_debug_mode (int i);