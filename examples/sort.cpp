#include <snowflake/snowflake.hpp>
#include <iostream>
#include <vector>
#include <algorithm>

static void run_example()
{
  snowflake::Generator gen(3);

  std::vector<std::uint64_t> ids;

  for (int i = 0; i < 5; ++i)
    ids.push_back(gen.next());

  std::cout << "Generated IDs:\n";
  for (auto id : ids)
    std::cout << id << "\n";

  const bool sorted = std::is_sorted(ids.begin(), ids.end());

  std::cout << "\nLexicographically sorted (numeric order): "
            << (sorted ? "yes" : "no")
            << "\n";
}

int main()
{
  run_example();
  return 0;
}
