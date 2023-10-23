#include "test-utils.h"
#include <gtest/gtest.h>
extern "C"
{
#include "mm.h"
#include "testlib.h"
}
extern char *free_list; /* begin of free list header */

TEST (unittest, init_freelist)
{
  mem_init ();
  int ret = mm_init ();
  ASSERT_EQ (ret, 0);
  char *heap_lisp = free_list + FREELIST_SIZE * DSIZE + 2 * WSIZE;
  char *free_list_end = free_list + FREELIST_SIZE * DSIZE;
  EXPECT_EQ (NEXT_FREE_BLOCK (free_list), nullptr)
      << "ENTRY 0 should be nullptr";
  EXPECT_EQ (NEXT_FREE_BLOCK (free_list + DSIZE), nullptr)
      << "ENTRY 1 should be nullptr";
  EXPECT_EQ (NEXT_FREE_BLOCK (free_list + 2 * DSIZE), nullptr)
      << "ENTRY 2 should be nullptr";
  EXPECT_EQ (NEXT_FREE_BLOCK (free_list + 3 * DSIZE), nullptr)
      << "ENTRY 3 should be nullptr";
  EXPECT_EQ (NEXT_FREE_BLOCK (free_list + 4 * DSIZE), nullptr)
      << "ENTRY 4 should be nullptr";
  EXPECT_EQ (NEXT_FREE_BLOCK (free_list + 5 * DSIZE), nullptr)
      << "ENTRY 5 should be nullptr";
  EXPECT_EQ (NEXT_FREE_BLOCK (free_list + 6 * DSIZE), nullptr)
      << "ENTRY 6 should be nullptr";
  EXPECT_EQ (NEXT_FREE_BLOCK (free_list + 7 * DSIZE), nullptr)
      << "ENTRY 7 should be nullptr";
  EXPECT_EQ (NEXT_FREE_BLOCK (free_list + 8 * DSIZE), heap_lisp)
      << "ENTRY 8 should not be nullptr";

  mem_deinit ();
}

TEST (unittest, init_chunk)
{
  mem_init ();
  int ret = mm_init ();
  ASSERT_EQ (ret, 0);
  char *heap_lisp = free_list + FREELIST_SIZE * DSIZE + 2 * WSIZE;
  char *free_list_end = free_list + FREELIST_SIZE * DSIZE;
  EXPECT_EQ (GET (HDRP (heap_lisp)), PACK (CHUNKSIZE, 2))
      << "The header of the newly created free block is incorrect";
  EXPECT_EQ (GET (FTRP (heap_lisp)), CHUNKSIZE)
      << "The footer of the newly created free block is incorrect";

  mem_deinit ();
}

int
main (int argc, char **argv)
{
  ::testing::InitGoogleTest (&argc, argv);
  return RUN_ALL_TESTS ();
}