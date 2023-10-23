#include "test-utils.h"
#include <gtest/gtest.h>
extern "C"
{
#include "mm.h"
#include "testlib.h"
}
extern char *free_list; /* begin of free list header */
static inline int
help_func (size_t size)
{
  if (size >= CHUNKSIZE)
    return 8;
  int x = 0;
  size >>= 4;
  for (; size > 1; size >>= 1, ++x)
    ;
  return x;
}

TEST (unittest, free_1)
{
  unsigned int s = 64;
  mem_init ();
  int ret = mm_init ();
  char *heap_lisp = free_list + FREELIST_SIZE * DSIZE + 2 * WSIZE;
  char *free_list_end = free_list + FREELIST_SIZE * DSIZE;
  ASSERT_EQ (ret, 0);
  unsigned int free_s = GET_SIZE (HDRP (heap_lisp));
  char *a = (char *)mm_malloc (s);
  ASSERT_EQ (ALIGN (a), (size_t)a) << "Check alignment";
  ASSERT_EQ (NEXT_FREE_BLOCK (free_list_end - 2 * DSIZE), NEXT_BLKP (a))
      << "Check free list";
  ASSERT_EQ (NEXT_FREE_BLOCK (free_list_end - DSIZE), nullptr)
      << "Check free list";
  mm_free (a);
  ASSERT_EQ (GET_ALLOC (HDRP (a)), 0) << "Check alloc bit";
  ASSERT_EQ (GET_PREV_ALLOC (HDRP (a)), 2) << "Check prev bit";
  ASSERT_EQ (GET_SIZE (HDRP (a)), free_s) << "Check size after coalescing";
  ASSERT_EQ (GET_ALLOC (HDRP (NEXT_BLKP (a))), 1)
      << "Check allc bit of EPILOGUE";
  ASSERT_EQ (GET_PREV_ALLOC (HDRP (NEXT_BLKP (a))), 0)
      << "Check prev bit of EPILOGUE";
  ASSERT_EQ (NEXT_FREE_BLOCK (free_list_end - 2 * DSIZE), nullptr)
      << "Check free list after free";
  ASSERT_EQ (NEXT_FREE_BLOCK (free_list_end - DSIZE), heap_lisp)
      << "Check free list after free";
  mem_deinit ();
}

TEST (unittest, extend_1)
{
  unsigned int s = 64 + (1 << 12);
  mem_init ();
  int ret = mm_init ();
  char *heap_lisp = free_list + FREELIST_SIZE * DSIZE + 2 * WSIZE;
  char *free_list_end = free_list + FREELIST_SIZE * DSIZE;
  char *a = (char *)mm_malloc (s);
  unsigned int free_s = GET_SIZE (HDRP (NEXT_BLKP (a)));
  int i = help_func (free_s);
  mm_free (a);
  ASSERT_GT (GET (a - WSIZE), CHUNKSIZE) << "Check size field in the HEADER";
  ASSERT_GT (GET (FTRP (a)), CHUNKSIZE) << "Check size field in the FOOTER";
  ASSERT_EQ (GET_ALLOC (HDRP (a)), 0) << "Check alloc bit in the HEADER";
  ASSERT_EQ (GET_PREV_ALLOC (HDRP (a)), 2) << "Check prev bit in the HEADER";
  ASSERT_EQ (GET_ALLOC (FTRP (a)), 0) << "Check alloc bit in the FOOTER";
  ASSERT_EQ (NEXT_FREE_BLOCK (free_list_end - DSIZE), heap_lisp)
      << "Check free list";
  mem_deinit ();
}

/* This is used to test coalescing */
TEST (unittest, free_3)
{
  unsigned int s1 = 64;
  unsigned int s2 = 128;
  unsigned int s3 = 256;
  mem_init ();
  int ret = mm_init ();
  char *heap_lisp = free_list + FREELIST_SIZE * DSIZE + 2 * WSIZE;
  char *free_list_end = free_list + FREELIST_SIZE * DSIZE;
  unsigned int free_s = GET_SIZE (HDRP (heap_lisp));
  ASSERT_EQ (ret, 0);
  char *a = (char *)mm_malloc (s1);
  unsigned int act_s1 = GET_SIZE (HDRP (a));
  char *b = (char *)mm_malloc (s2);
  unsigned int act_s2 = GET_SIZE (HDRP (b));
  char *c = (char *)mm_malloc (s3);
  mm_free (b);
  /* Case 1 */
  int i2 = help_func (act_s2);
  ASSERT_EQ (NEXT_FREE_BLOCK (free_list + i2 * DSIZE), b)
      << "Test free list in Coalescing case 1";
  ASSERT_EQ (GET_SIZE (HDRP (b)), act_s2);
  ASSERT_EQ (GET_ALLOC (HDRP (b)), 0);
  ASSERT_EQ (GET_PREV_ALLOC (HDRP (b)), 2);
  ASSERT_EQ (GET_SIZE (FTRP (b)), act_s2);
  ASSERT_EQ (GET_ALLOC (FTRP (b)), 0);
  ASSERT_EQ (GET_PREV_ALLOC (HDRP (c)), 0);

  mm_free (a);
  /* Case 2*/
  ASSERT_EQ (GET_SIZE (HDRP (a)), act_s1 + act_s2);
  ASSERT_EQ (GET_ALLOC (HDRP (a)), 0);
  ASSERT_EQ (GET_PREV_ALLOC (HDRP (a)), 2);
  int i1 = help_func (act_s1 + act_s2);
  ASSERT_EQ (NEXT_FREE_BLOCK (free_list + i1 * DSIZE), a)
      << "Test free list in Coalescing case 2";
  ASSERT_NE (NEXT_FREE_BLOCK (free_list + i2 * DSIZE), b)
      << "Test free list in Coalescing case 2";
  mm_free (c);
  /* Case 3*/
  ASSERT_EQ (NEXT_FREE_BLOCK (heap_lisp), nullptr)
      << "Test free list in Coalescing case 3";
  ASSERT_EQ (GET_SIZE (HDRP (heap_lisp)), free_s);
  ASSERT_EQ (GET_PREV_ALLOC (HDRP (heap_lisp)), 2);
  ASSERT_EQ (NEXT_FREE_BLOCK (free_list_end - DSIZE), heap_lisp)
      << "Test free list in Coalescing case 3";
  mem_deinit ();
}

int
main (int argc, char **argv)
{
  ::testing::InitGoogleTest (&argc, argv);
  return RUN_ALL_TESTS ();
}