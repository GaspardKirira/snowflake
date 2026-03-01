#include <snowflake/snowflake.hpp>
#include <iostream>

static void run_example()
{
  snowflake::Generator workerA(1);
  snowflake::Generator workerB(2);

  const auto idA = workerA.next();
  const auto idB = workerB.next();

  std::cout << "Worker 1 ID: " << idA << "\n";
  std::cout << "Worker 2 ID: " << idB << "\n";

  std::cout << "Extracted worker from ID A: "
            << snowflake::Generator::extract_worker_id(idA)
            << "\n";

  std::cout << "Extracted worker from ID B: "
            << snowflake::Generator::extract_worker_id(idB)
            << "\n";
}

int main()
{
  run_example();
  return 0;
}
