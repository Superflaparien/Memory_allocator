#include <future>
#include <gtest/gtest.h>
#include <string>
extern "C"
{
#include "mm.h"
#include "testlib.h"
}
std::string single;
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
  status = future.wait_for (std::chrono::seconds (20));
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
static void
usage (void)
{
  fprintf (stderr, "Usage: test-single-1 [-D] [-f <file>]\n");
  fprintf (stderr, "Options\n");
  fprintf (stderr, "\t-D         Debug mode. Will call your mm_checkheap() on "
                   "each malloc or free opreation\n");
  fprintf (stderr, "\t-f <file>  Use <file> as the trace file.\n");
}
TEST (tracetest, single)
{
  ASSERT_EQ (time_wrapper (single), 1);
}

int
main (int argc, char **argv)
{
  char c;
  while ((c = getopt (argc, argv, "f:D")) != EOF)
    {
      switch (c)
        {
        case 'f': /* Use one specific trace file only (relative to curr dir) */
          single = strdup (optarg);
          break;
        case 'D':
          change_debug_mode (2);
          break;
        default:
          usage ();
          exit (1);
        }
    }
  if (single.empty ())
    {
      usage ();
      exit (1);
    }
  ::testing::InitGoogleTest (&argc, argv);
  return RUN_ALL_TESTS ();
}
