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

TEST (unittest, alloc_1)
{
  unsigned int s = 64;
  mem_init ();
  int ret = mm_init ();
  char *heap_lisp = free_list + FREELIST_SIZE * DSIZE + 2 * WSIZE;
  char *free_list_end = free_list + FREELIST_SIZE * DSIZE;
  ASSERT_EQ (ret, 0);
  char *a = (char *)mm_malloc (s);
  ASSERT_EQ (ALIGN (a), (size_t)a) << "Check alignment";
  ASSERT_EQ (GET_ALLOC (a - WSIZE), 1) << "Check alloc bit";
  ASSERT_EQ (GET_PREV_ALLOC (a - WSIZE), 0x2) << "Check prev bit";
  ASSERT_EQ (GET_SIZE (a - WSIZE), ALIGN (s + WSIZE)) << "Check size";
  char *b = NEXT_BLKP (a);
  ASSERT_LT (b - a, CHUNKSIZE) << "Check split policy";
  ASSERT_EQ (GET_ALLOC (HDRP (b)), 0) << "Check alloc bit after split";
  ASSERT_EQ (GET_PREV_ALLOC (HDRP (b)), 2) << "Check prev bit after split";
  ASSERT_EQ (GET_SIZE (HDRP (b)), GET_SIZE (FTRP (b)))
      << "Check size after split";
  ASSERT_EQ (GET_ALLOC (HDRP (b)), GET_ALLOC (FTRP (b)))
      << "Check FOOTER after split";
  ASSERT_EQ (GET_ALLOC (FTRP (b) + WSIZE), 1) << "Check EPILOGUE HEADER 1";
  ASSERT_EQ (GET_PREV_ALLOC (FTRP (b) + WSIZE), 0) << "Check EPILOGUE HEADER 2";
  ASSERT_EQ (NEXT_FREE_BLOCK (free_list_end - 2 * DSIZE), b)
      << "Check freelist 1";
  ASSERT_EQ (NEXT_FREE_BLOCK (free_list_end - DSIZE), nullptr)
      << "Check freelist 2";

  mem_deinit ();
}

TEST (unittest, alloc_1_large)
{
  unsigned int s = 4090;
  mem_init ();
  int ret = mm_init ();
  char *heap_lisp = free_list + FREELIST_SIZE * DSIZE + 2 * WSIZE;
  char *epilogue = free_list + FREELIST_SIZE * DSIZE + CHUNKSIZE + WSIZE;
  char *free_list_end = free_list + FREELIST_SIZE * DSIZE;
  ASSERT_EQ (ret, 0);
  char *a = (char *)mm_malloc (s);
  ASSERT_EQ (GET_PREV_ALLOC(HDRP(NEXT_BLKP(a))), 2) << "Check prev alloc bit when no split 1";
  ASSERT_EQ (GET_PREV_ALLOC(epilogue), 2) << "Check prev alloc bit when no split 2";
  mem_deinit ();
}

TEST (unittest, alloc_3)
{
  unsigned int s1 = 64;
  unsigned int s2 = 128;
  unsigned int s3 = 256;
  mem_init ();
  int ret = mm_init ();
  char *heap_lisp = free_list + FREELIST_SIZE * DSIZE + 2 * WSIZE;
  char *free_list_end = free_list + FREELIST_SIZE * DSIZE;
  ASSERT_EQ (ret, 0);
  char *a = (char *)mm_malloc (s1);
  ASSERT_EQ (GET_ALLOC (HDRP (a)), 1) << "Check alloc bit";
  ASSERT_EQ (NEXT_FREE_BLOCK (free_list_end - DSIZE), nullptr)
      << "Check freelist implementation";
  ASSERT_EQ (NEXT_FREE_BLOCK (free_list_end - 2 * DSIZE), NEXT_BLKP (a))
      << "Check freelist implementation";
  char *b = (char *)mm_malloc (s2);
  ASSERT_EQ (NEXT_FREE_BLOCK (free_list_end - 2 * DSIZE), NEXT_BLKP (b))
      << "Check freelist implementation";
  ASSERT_EQ (NEXT_BLKP (a), b) << "Check place policy";
  ASSERT_EQ (GET_ALLOC (HDRP (b)), 1) << "Check alloc bit";
  ASSERT_EQ (GET_PREV_ALLOC (HDRP (b)), 2) << "Check prev bit";
  ASSERT_EQ (GET_PREV_ALLOC (HDRP (NEXT_BLKP (b))), 2)
      << "Check HEADER of next block";
  ASSERT_EQ (GET_ALLOC (HDRP (NEXT_BLKP (b))), 0)
      << "Check alloc bit of next block";
  char *c = (char *)mm_malloc (s3);
  ASSERT_EQ (NEXT_FREE_BLOCK (free_list_end - 2 * DSIZE), NEXT_BLKP (c))
      << "Check freelist implementation";
  ASSERT_EQ (GET_ALLOC (HDRP (c)), 1) << "Check alloc bit";
  ASSERT_EQ (GET_PREV_ALLOC (HDRP (c)), 2) << "Check prev bit";
  ASSERT_EQ (GET_PREV_ALLOC (HDRP (NEXT_BLKP (c))), 2)
      << "Check prev bit of next block";
  ASSERT_EQ (GET_ALLOC (HDRP (NEXT_BLKP (c))), 0)
      << "Check alloc bit of next block";
  mem_deinit ();
}

int
main (int argc, char **argv)
{
  ::testing::InitGoogleTest (&argc, argv);
  return RUN_ALL_TESTS ();
}