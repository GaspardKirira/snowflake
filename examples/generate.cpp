#include <snowflake/snowflake.hpp>
#include <iostream>

static void run_example()
{
  snowflake::Generator gen(1); // worker_id = 1

  const auto id = gen.next();

  std::cout << "Generated ID: " << id << "\n";

  std::cout << "Timestamp (ms since epoch): "
            << snowflake::Generator::extract_timestamp_ms_since_epoch(id)
            << "\n";

  std::cout << "Worker ID: "
            << snowflake::Generator::extract_worker_id(id)
            << "\n";

  std::cout << "Sequence: "
            << snowflake::Generator::extract_sequence(id)
            << "\n";
}

int main()
{
  run_example();
  return 0;
}
