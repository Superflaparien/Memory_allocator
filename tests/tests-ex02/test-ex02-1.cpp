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

/* This is used to test coalescing */
TEST (unittest, coalesce_1)
{
  unsigned int s1 = 64;
  unsigned int s2 = 128;
  unsigned int s3 = 256;
  mem_init ();
  mm_init ();
  char *heap_lisp = free_list + FREELIST_SIZE * DSIZE + 2 * WSIZE;
  char *free_list_end = free_list + FREELIST_SIZE * DSIZE;

  /* Init */
  void *a = heap_lisp;
  void *b = heap_lisp + s1;
  void *c = heap_lisp + s1 + s2;
  void *d = heap_lisp + s1 + s2 + s3;
  void *e = heap_lisp + CHUNKSIZE;
  PUT (HDRP (a), PACK (s1, 3));
  PUT (HDRP (c), PACK (s3, 1));
  PUT (HDRP (d), PACK ((CHUNKSIZE - s1 - s2 - s3), 3));
  PUT (HDRP (e), PACK (0, 3));
  SET_NEXT_FREE (free_list_end - DSIZE, nullptr);
  PUT (HDRP (b), PACK (s2, 2));
  PUT (FTRP (b), PACK (s2, 0));
  int i = help_func (s2);
  printf("free_list + i * DSIZE = %p\n", (free_list + i * DSIZE));

  /* Test */
  void *ret = coalesce (b);

  ASSERT_EQ ((void *)ret, (void *)b) 
    << "Test return value for case 1";
  ASSERT_EQ (NEXT_FREE_BLOCK (free_list + i * DSIZE), b)
    << "Test entry for case 1";
  ASSERT_EQ (NEXT_FREE_BLOCK (b), nullptr)
    << "Test entry for case 1";

  mem_deinit ();
}

TEST (unittest, coalesce_2)
{
  unsigned int s1 = 64;
  unsigned int s2 = 128;
  unsigned int s3 = 256;
  mem_init ();
  mm_init ();
  char *heap_lisp = free_list + FREELIST_SIZE * DSIZE + 2 * WSIZE;
  char *free_list_end = free_list + FREELIST_SIZE * DSIZE;

  /* Init */
  void *a = heap_lisp;
  void *b = heap_lisp + s1;
  void *c = heap_lisp + s1 + s2;
  void *d = heap_lisp + s1 + s2 + s3;
  void *e = heap_lisp + CHUNKSIZE;
  PUT (HDRP (a), PACK (s1, 3));
  PUT (HDRP (c), PACK (s3, 0));
  PUT (FTRP (c), PACK (s3, 0));
  PUT (HDRP (d), PACK ((CHUNKSIZE - s1 - s2 - s3), 1));
  PUT (HDRP (e), PACK (0, 3));
  SET_NEXT_FREE (free_list_end - DSIZE, nullptr);
  PUT (HDRP (b), PACK (s2, 2));
  PUT (FTRP (b), PACK (s2, 0));
  int i = help_func (s2);
  int j = help_func (s3);
  SET_NEXT_FREE (free_list + j * DSIZE, c);
  SET_NEXT_FREE (c, nullptr);

  /* Test */
  void *ret = coalesce (b);

  ASSERT_EQ ((void *)ret, (void *)b)
    << "Test return value for case 2";
  ASSERT_EQ (GET_SIZE (HDRP (b)), s2 + s3)
    << "Test size for case 2";
  ASSERT_EQ (GET_SIZE (FTRP (b)), s2 + s3)
    << "Test size for case 2";
  ASSERT_EQ (NEXT_FREE_BLOCK (free_list + j * DSIZE), b)
    << "Test entry for case 2";
  ASSERT_EQ (NEXT_FREE_BLOCK (b), nullptr)
    << "Test entry for case 2";
  ASSERT_EQ (NEXT_FREE_BLOCK (free_list + i * DSIZE), nullptr)
    << "Test entry for case 2";

  mem_deinit ();
}

TEST (unittest, coalesce_3)
{
  unsigned int s1 = 64;
  unsigned int s2 = 128;
  unsigned int s3 = 256;
  mem_init ();
  mm_init ();
  char *heap_lisp = free_list + FREELIST_SIZE * DSIZE + 2 * WSIZE;
  char *free_list_end = free_list + FREELIST_SIZE * DSIZE;

  /* Init */
  void *a = heap_lisp;
  void *b = heap_lisp + s1;
  void *c = heap_lisp + s1 + s2;
  void *d = heap_lisp + s1 + s2 + s3;
  void *e = heap_lisp + CHUNKSIZE;
  PUT (HDRP (a), PACK (s1, 2));
  PUT (FTRP (a), PACK (s1, 0));
  PUT (HDRP (c), PACK (s3, 1));
  PUT (HDRP (d), PACK ((CHUNKSIZE - s1 - s2 - s3), 3));
  PUT (HDRP (e), PACK (0, 3));
  SET_NEXT_FREE (free_list_end - DSIZE, nullptr);
  PUT (HDRP (b), PACK (s2, 0));
  PUT (FTRP (b), PACK (s2, 0));
  int i = help_func (s1);
  int j = help_func (s2);
  SET_NEXT_FREE (free_list + i * DSIZE, a);
  SET_NEXT_FREE (a, nullptr);

  /* Test */
  void *ret = coalesce (b);

  ASSERT_EQ ((void *)ret, (void *)a)
    << "Test return value for case 3";
  ASSERT_EQ (GET_SIZE (HDRP (a)), s1 + s2)
    << "Test size for case 3";
  ASSERT_EQ (GET_SIZE (FTRP (a)), s1 + s2)
    << "Test size for case 3";
  ASSERT_EQ (NEXT_FREE_BLOCK (free_list + j * DSIZE), a)
    << "Test entry for case 3";
  ASSERT_EQ (NEXT_FREE_BLOCK (a), nullptr)
    << "Test entry for case 3";
  ASSERT_EQ (NEXT_FREE_BLOCK (free_list + i * DSIZE), nullptr)
    << "Test entry for case 3";

  mem_deinit ();
}

int
main (int argc, char **argv)
{
  ::testing::InitGoogleTest (&argc, argv);
  return RUN_ALL_TESTS ();
}