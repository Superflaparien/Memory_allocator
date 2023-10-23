#include <future>
#include <gtest/gtest.h>
#include <string>
extern "C"
{
#include "mm.h"
#include "testlib.h"
}
int
run_test (std::string filename)
{
  size_t num_tracefiles = 1;
  stats_t *mm_stats;
  range_t *ranges = NULL;
  mm_stats = (stats_t *)calloc (num_tracefiles, sizeof (stats_t));
  if (mm_stats == NULL)
    unix_error ("mm_stats calloc in main failed");

  return run_tests ("traces/", const_cast<char *> (filename.c_str ()),
                    mm_stats, ranges);
}
int
time_wrapper (std::string filename)
{
  std::future<int> future = std::async (
      std::launch::async, [&] () { return run_test (filename); });
  std::future_status status;
  status = future.wait_for (std::chrono::seconds (10));
  if (status == std::future_status::timeout)
    {
      return 0;
    }
  else if (status == std::future_status::ready)
    {
      return future.get ();
    }
  return 0;
}

TEST (tracetest, malloc)
{
  std::string s = "malloc.rep";
  ASSERT_EXIT ((time_wrapper (s), exit (0)), ::testing::ExitedWithCode (0),
               ".*");
  ASSERT_EQ (time_wrapper (s), 1);
}
TEST (tracetest, malloc_free)
{
  std::string s = "malloc-free.rep";
  ASSERT_EXIT ((time_wrapper (s), exit (0)), ::testing::ExitedWithCode (0),
               ".*");
  ASSERT_EQ (time_wrapper (s), 1);
}
TEST (tracetest, short1)
{
  std::string s = "short1.rep";
  ASSERT_EXIT ((time_wrapper (s), exit (0)), ::testing::ExitedWithCode (0),
               ".*");
  ASSERT_EQ (time_wrapper (s), 1);
}
TEST (tracetest, short2)
{
  std::string s = "short2.rep";
  ASSERT_EXIT ((time_wrapper (s), exit (0)), ::testing::ExitedWithCode (0),
               ".*");
  ASSERT_EQ (time_wrapper (s), 1);
}
TEST (tracetest, rm)
{
  std::string s = "rm.rep";
  ASSERT_EXIT ((time_wrapper (s), exit (0)), ::testing::ExitedWithCode (0),
               ".*");
  ASSERT_EQ (time_wrapper (s), 1);
}

int
main (int argc, char **argv)
{
  ::testing::InitGoogleTest (&argc, argv);
  return RUN_ALL_TESTS ();
}