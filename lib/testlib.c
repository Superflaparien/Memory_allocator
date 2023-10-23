#include "testlib.h"

#define LINENUM(i) (i + 5) /* cnvt trace request nums to linenums (origin 1)  \
                            */

/* Returns true if p is ALIGNMENT-byte aligned */
#define IS_ALIGNED(p) ((((unsigned long)(p)) % ALIGNMENT) == 0)

/********************
 * For debugging.  If debug-mode is on, then we have each block start
 * at a "random" place (a hash of the index), and copy random data
 * into it.  With DBG_CHEAP, we check that the data survived when we
 * realloc and when we free.  With DBG_EXPENSIVE, we check every block
 * every operation.
 * randint_t should be a byte, in case students return unaligned memory.
 *******************/
#define RANDOM_DATA_LEN (1 << 16)
typedef unsigned char randint_t;
static const char randint_t_name[] = "byte";
static randint_t random_data[RANDOM_DATA_LEN];

/********************
 * Global variables
 *******************/
static int errors = 0; /* number of errs found when running student malloc */
static enum { DBG_NONE, DBG_CHEAP, DBG_EXPENSIVE } debug_mode = DBG_CHEAP;

void
change_debug_mode (int i)
{
  assert (i == DBG_NONE || i == DBG_CHEAP || i == DBG_EXPENSIVE);
  debug_mode = i;
}

/*
 * app_error - Report an arbitrary application error
 */
void
app_error (const char *fmt, ...)
{
  va_list ap;
  va_start (ap, fmt);
  vprintf (fmt, ap);
  va_end (ap);
  exit (1);
}
/*
 * unix_error - Report the error and its errno.
 */
void
unix_error (const char *fmt, ...)
{
  va_list ap;
  va_start (ap, fmt);
  vprintf (fmt, ap);
  printf (": %s\n", strerror (errno));
  va_end (ap);
  exit (1);
}

/*
 * malloc_error - Report an error returned by the mm_malloc package
 */
void
malloc_error (const trace_t *trace, int opnum, const char *fmt, ...)
{
  va_list ap;
  va_start (ap, fmt);

  errors++;

  printf ("ERROR [line %d]: ", LINENUM (opnum));
  vprintf (fmt, ap);
  putchar ('\n');

  va_end (ap);
}

/**********************************************
 * The following routines manipulate tracefiles
 *********************************************/

/*
 * read_trace - read a trace file and store it in memory
 */
static trace_t *
read_trace (stats_t *stats, const char *tracedir, const char *filename)
{
  FILE *tracefile;
  trace_t *trace;
  char type[MAXLINE];
  int index, size;
  int max_index = 0;
  int op_index;

  // printf ("Reading tracefile: %s\n", filename);

  /* Allocate the trace record */
  if ((trace = (trace_t *)malloc (sizeof (trace_t))) == NULL)
    unix_error ("malloc 1 failed in read_trace");

  /* Read the trace file header */
  strcpy (trace->filename, tracedir);
  strcat (trace->filename, filename);
  if ((tracefile = fopen (trace->filename, "r")) == NULL)
    {
      unix_error ("Could not open %s in read_trace", trace->filename);
    }
  (void)!fscanf (tracefile, "%d", &trace->weight);
  (void)!fscanf (tracefile, "%d", &trace->num_ids);
  (void)!fscanf (tracefile, "%d", &trace->num_ops);
  (void)!fscanf (tracefile, "%d", &trace->ignore_ranges);

  if (trace->weight < 0 || trace->weight > 3)
    {
      app_error ("%s: weight can only be in {0, 1, 2 3}", trace->filename);
    }
  if (trace->ignore_ranges != 0 && trace->ignore_ranges != 1)
    {
      app_error ("%s: ignore-ranges can only be zero or one", trace->filename);
    }

  /* We'll store each request line in the trace in this array */
  if ((trace->ops = (traceop_t *)malloc (trace->num_ops * sizeof (traceop_t)))
      == NULL)
    unix_error ("malloc 2 failed in read_trace");

  /* We'll keep an array of pointers to the allocated blocks here... */
  if ((trace->blocks = (char **)calloc (trace->num_ids, sizeof (char *)))
      == NULL)
    unix_error ("malloc 3 failed in read_trace");

  /* ... along with the corresponding byte sizes of each block */
  if ((trace->block_sizes = (size_t *)calloc (trace->num_ids, sizeof (size_t)))
      == NULL)
    unix_error ("malloc 4 failed in read_trace");

  /* and, if we're debugging, the offset into the random data */
  if ((trace->block_rand_base
       = calloc (trace->num_ids, sizeof (*trace->block_rand_base)))
      == NULL)
    unix_error ("malloc 5 failed in read_trace");

  /* read every request line in the trace file */
  index = 0;
  op_index = 0;
  while (fscanf (tracefile, "%s", type) != EOF)
    {
      switch (type[0])
        {
        case 'a':
          (void)!fscanf (tracefile, "%u %u", &index, &size);
          trace->ops[op_index].type = ALLOC;
          trace->ops[op_index].index = index;
          trace->ops[op_index].size = size;
          max_index = (index > max_index) ? index : max_index;
          break;
        case 'r':
          (void)!fscanf (tracefile, "%u %u", &index, &size);
          trace->ops[op_index].type = REALLOC;
          trace->ops[op_index].index = index;
          trace->ops[op_index].size = size;
          max_index = (index > max_index) ? index : max_index;
          break;
        case 'f':
          (void)!fscanf (tracefile, "%ud", &index);
          trace->ops[op_index].type = FREE;
          trace->ops[op_index].index = index;
          break;
        default:
          app_error ("Bogus type character (%c) in tracefile %s\n", type[0],
                     trace->filename);
        }
      op_index++;
      if (op_index == trace->num_ops)
        break;
    }
  fclose (tracefile);
  assert (max_index == trace->num_ids - 1);
  assert (trace->num_ops == op_index);

  /* fill in the stats */
  strcpy (stats->filename, trace->filename);
  stats->ops = trace->num_ops;

  return trace;
}

/*
 * reinit_trace - get the trace ready for another run.
 */
static void
reinit_trace (trace_t *trace)
{
  memset (trace->blocks, 0, trace->num_ids * sizeof (*trace->blocks));
  memset (trace->block_sizes, 0,
          trace->num_ids * sizeof (*trace->block_sizes));
  /* block_rand_base is unused if size is zero */
}

/*
 * free_trace - Free the trace record and the four arrays it points
 *              to, all of which were allocated in read_trace().
 */
static void
free_trace (trace_t *trace)
{
  free (trace->ops); /* free the three arrays... */
  free (trace->blocks);
  free (trace->block_sizes);
  free (trace->block_rand_base);
  free (trace); /* and the trace record itself... */
}

/*****************************************************************
 * The following routines manipulate the range list, which keeps
 * track of the extent of every allocated block payload. We use the
 * range list to detect any overlapping allocated blocks.
 ****************************************************************/

/*
 * add_range - As directed by request opnum in trace tracenum,
 *     we've just called the student's mm_malloc to allocate a block of
 *     size bytes at addr lo. After checking the block for correctness,
 *     we create a range struct for this block and add it to the range list.
 */
static int
add_range (range_t **ranges, char *lo, int size, const trace_t *trace,
           int opnum, int index)
{
  char *hi = lo + size - 1;
  range_t *p;

  assert (size > 0);

  /* Payload addresses must be ALIGNMENT-byte aligned */
  if (!IS_ALIGNED (lo))
    {
      malloc_error (trace, opnum,
                    "Payload address (%p) not aligned to %d bytes", lo,
                    ALIGNMENT);
      return 0;
    }

  /* The payload must lie within the extent of the heap */
  if ((lo < (char *)mem_heap_lo ()) || (lo > (char *)mem_heap_hi ())
      || (hi < (char *)mem_heap_lo ()) || (hi > (char *)mem_heap_hi ()))
    {
      malloc_error (trace, opnum, "Payload (%p:%p) lies outside heap (%p:%p)",
                    lo, hi, mem_heap_lo (), mem_heap_hi ());
      return 0;
    }

  /* If we can't afford the linear-time loop, we check less thoroughly and
     just assume the overlap will be caught by writing random bits. */
  if (trace->ignore_ranges || debug_mode == DBG_NONE)
    return 1;

  /* The payload must not overlap any other payloads */
  for (p = *ranges; p != NULL; p = p->next)
    {
      if ((lo >= p->lo && lo <= p->hi) || (hi >= p->lo && hi <= p->hi))
        {
          malloc_error (trace, opnum,
                        "Payload (%p:%p) overlaps another payload (%p:%p)\n",
                        lo, hi, p->lo, p->hi);
          return 0;
        }
    }

  /*
   * Everything looks OK, so remember the extent of this block
   * by creating a range struct and adding it the range list.
   */
  if ((p = (range_t *)malloc (sizeof (range_t))) == NULL)
    unix_error ("malloc error in add_range");
  p->next = *ranges;
  p->lo = lo;
  p->hi = hi;
  p->index = index;
  *ranges = p;

  return 1;
}

/*
 * remove_range - Free the range record of block whose payload starts at lo
 */
static void
remove_range (range_t **ranges, char *lo)
{
  range_t *p;
  range_t **prevpp = ranges;

  for (p = *ranges; p != NULL; p = p->next)
    {
      if (p->lo == lo)
        {
          *prevpp = p->next;
          free (p);
          break;
        }
      prevpp = &(p->next);
    }
}

/*
 * clear_ranges - free all of the range records for a trace
 */
static void
clear_ranges (range_t **ranges)
{
  range_t *p;
  range_t *pnext;

  for (p = *ranges; p != NULL; p = pnext)
    {
      pnext = p->next;
      free (p);
    }
  *ranges = NULL;
}

/**********************************************
 * The following routines handle the random data used for
 * checking memory access.
 *********************************************/

static void
init_random_data (void)
{
  int len;

  if (debug_mode == DBG_NONE)
    return;

  for (len = 0; len < RANDOM_DATA_LEN; ++len)
    {
      random_data[len] = random ();
    }
}

static void
randomize_block (trace_t *traces, int index)
{
  size_t size;
  size_t i;
  randint_t *block;
  int base;

  if (debug_mode == DBG_NONE)
    return;

  traces->block_rand_base[index] = random ();

  block = (randint_t *)traces->blocks[index];
  size = traces->block_sizes[index] / sizeof (*block);
  base = traces->block_rand_base[index];

  for (i = 0; i < size; i++)
    {
      block[i] = random_data[(base + i) % RANDOM_DATA_LEN];
    }
}

static void
check_index (const trace_t *trace, int opnum, int index)
{
  size_t size;
  size_t i;
  randint_t *block;
  int base;
  int ngarbled = 0;
  int firstgarbled = -1;

  if (index < 0)
    return; /* we're doing free(NULL) */
  if (debug_mode == DBG_NONE)
    return;

  block = (randint_t *)trace->blocks[index];
  size = trace->block_sizes[index] / sizeof (*block);
  base = trace->block_rand_base[index];

  for (i = 0; i < size; i++)
    {
      if (block[i] != random_data[(base + i) % RANDOM_DATA_LEN])
        {
          if (firstgarbled == -1)
            firstgarbled = i;
          ngarbled++;
        }
    }
  if (ngarbled != 0)
    {
      malloc_error (trace, opnum,
                    "block %d has %d garbled %s%s, "
                    "starting at byte %zu",
                    index, ngarbled, randint_t_name, ngarbled > 1 ? "s" : "",
                    sizeof (randint_t) * firstgarbled);
    }
}

/*
 * eval_mm_valid - Check the mm malloc package for correctness
 */
int
eval_mm_valid (trace_t *trace, range_t **ranges)
{
  int i;
  int index;
  size_t size;
  char *newp;
  char *oldp;
  char *p;

  /* Reset the heap and free any records in the range list */
  mem_reset_brk ();
  clear_ranges (ranges);
  reinit_trace (trace);

  /* Call the mm package's init function */
  if (mm_init () < 0)
    {
      malloc_error (trace, 0, "mm_init failed.");
      return 0;
    }

  /* Interpret each operation in the trace in order */
  for (i = 0; i < trace->num_ops; i++)
    {
      index = trace->ops[i].index;
      size = trace->ops[i].size;
      if (debug_mode == DBG_EXPENSIVE)
        {
          range_t *r;

          /* Let the students check their own heap */
          /* 0 means called from this function eval_mm_valid */
          mm_checkheap (0);

          /* Now check that all our allocated blocks have the right data */
          r = *ranges;
          while (r)
            {
              check_index (trace, i, r->index);
              r = r->next;
            }
        }

      switch (trace->ops[i].type)
        {

        case ALLOC: /* mm_malloc */

          /* Call the student's malloc */
          if ((p = mm_malloc (size)) == NULL)
            {
              malloc_error (trace, i, "mm_malloc failed.");
              return 0;
            }

          /*
           * Test the range of the new block for correctness and add it
           * to the range list if OK. The block must be  be aligned properly,
           * and must not overlap any currently allocated block.
           */
          if (add_range (ranges, p, size, trace, i, index) == 0)
            return 0;

          /* Remember region */
          trace->blocks[index] = p;
          trace->block_sizes[index] = size;

          // printf("alloc size: %lu at %p\n", size, p);

          /* Set to random data, for debugging. */
          randomize_block (trace, index);
          break;

        case REALLOC: /* mm_realloc */
          check_index (trace, i, index);

          /* Call the student's realloc */
          oldp = trace->blocks[index];
          newp = mm_realloc (oldp, size);
          // printf("realloc size: %lu from %p to %p\n", size, oldp, newp);
          if ((newp == NULL) && (size != 0))
            {
              malloc_error (trace, i, "mm_realloc failed.");
              return 0;
            }
          if ((newp != NULL) && (size == 0))
            {
              malloc_error (trace, i,
                            "mm_realloc with size 0 returned "
                            "non-NULL.");
              return 0;
            }

          /* Remove the old region from the range list */
          remove_range (ranges, oldp);

          /* Check new block for correctness and add it to range list */
          if (size > 0)
            {
              if (add_range (ranges, newp, size, trace, i, index) == 0)
                return 0;
            }

          /* Move the region from where it was.
           * Check up to min(size, oldsize) for correct copying. */
          trace->blocks[index] = newp;
          if (size < trace->block_sizes[index])
            {
              trace->block_sizes[index] = size;
            }
          check_index (trace, i, index);
          trace->block_sizes[index] = size;

          /* Set to random data, for debugging. */
          randomize_block (trace, index);
          break;

        case FREE: /* mm_free */
          check_index (trace, i, index);

          /* Remove region from list and call student's free function */
          if (index == -1)
            {
              p = 0;
            }
          else
            {
              p = trace->blocks[index];
              remove_range (ranges, p);
            }
          // printf("free: %p\n", p);
          mm_free (p);
          break;

        default:
          app_error ("Nonexistent request type in eval_mm_valid");
        }
    }

  /* As far as we know, this is a valid malloc package */
  return 1;
}

int
run_tests (const char *tracedir, char *tracefile, stats_t *mm_stats,
           range_t *ranges)
{

  /* initialize simulated memory system in memlib.c *
   * start each trace with a clean system */
  mem_init ();

  trace_t *trace;
  trace = read_trace (mm_stats, tracedir, tracefile);
  // printf ("%s\n", tracefile);
  strcpy (mm_stats->filename, trace->filename);
  mm_stats->ops = trace->num_ops;
  mm_stats->valid = 0;
  // printf ("Checking mm_malloc for correctness, ");
  mm_stats->valid = eval_mm_valid (trace, &ranges);
  free_trace (trace);

  /* clean up memory system */
  mem_deinit ();
  printf ("Valid: %d\n", mm_stats->valid);
  return mm_stats->valid;
}