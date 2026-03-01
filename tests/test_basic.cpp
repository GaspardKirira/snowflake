#include <snowflake/snowflake.hpp>

#include <cassert>
#include <iostream>
#include <vector>
#include <algorithm>

static void test_basic_generation()
{
  snowflake::Generator gen(1);

  const auto a = gen.next();
  const auto b = gen.next();
  const auto c = gen.next();

  assert(a < b);
  assert(b < c);

  const auto wa = snowflake::Generator::extract_worker_id(a);
  const auto wb = snowflake::Generator::extract_worker_id(b);
  const auto wc = snowflake::Generator::extract_worker_id(c);

  assert(wa == 1);
  assert(wb == 1);
  assert(wc == 1);
}

static void test_extract_fields()
{
  snowflake::Config cfg{};
  const std::uint64_t ts = 123456789ULL;
  const std::uint32_t worker = 42;
  const std::uint32_t seq = 7;

  const auto id = snowflake::Generator::compose_id(ts, worker, seq, cfg);

  assert(snowflake::Generator::extract_timestamp_ms_since_epoch(id, cfg) == ts);
  assert(snowflake::Generator::extract_worker_id(id, cfg) == worker);
  assert(snowflake::Generator::extract_sequence(id, cfg) == seq);
}

static void test_worker_bounds()
{
  bool threw = false;

  try
  {
    snowflake::Config cfg{};
    (void)snowflake::Generator(cfg.max_worker_id() + 1, cfg);
  }
  catch (const std::exception &)
  {
    threw = true;
  }

  assert(threw);
}

static void test_monotonic_sorting_batch()
{
  snowflake::Generator gen(2);

  std::vector<std::uint64_t> ids;
  ids.reserve(1000);

  for (int i = 0; i < 1000; ++i)
    ids.push_back(gen.next());

  assert(std::is_sorted(ids.begin(), ids.end()));
}

int main()
{
  test_basic_generation();
  test_extract_fields();
  test_worker_bounds();
  test_monotonic_sorting_batch();

  std::cout << "snowflake: all tests passed\n";
  return 0;
}
