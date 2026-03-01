# snowflake

Twitter Snowflake-style 64-bit sortable ID generator for modern C++.

`snowflake` provides deterministic 64-bit ID generation based on the classic Snowflake layout:

- 41-bit timestamp (milliseconds since custom epoch)
- 10-bit worker ID
- 12-bit sequence number

Header-only. Zero external dependencies.

## Download

https://vixcpp.com/registry/pkg/gaspardkirira/snowflake

## Why snowflake?

Distributed systems need unique identifiers:

- Database primary keys
- Event streams
- Message queues
- Logs and tracing
- Multi-node services
- Microservice architectures

Auto-increment IDs do not scale across nodes.

UUIDs are:

- Larger (128-bit)
- Not time-ordered
- Less index-friendly
- Harder on storage and caches

Snowflake-style IDs provide:

- Compact 64-bit integers
- Time-based ordering
- Worker-based partitioning
- High throughput per node
- Numeric sorting preserves chronology

This library provides:

- Configurable bit layout
- Custom epoch support
- Worker ID validation
- Sequence overflow handling
- Field extraction utilities

No external coordination system.
No database dependency.
No hidden global state.

Just explicit 64-bit ID primitives.

## Installation

### Using Vix Registry

```bash
vix add gaspardkirira/snowflake
vix deps
```

### Manual

```bash
git clone https://github.com/GaspardKirira/snowflake.git
```

Add the `include/` directory to your project.

## Dependency

Requires C++17 or newer.

No external dependencies.

## Quick Examples

### Generate ID

```cpp
#include <snowflake/snowflake.hpp>
#include <iostream>

int main()
{
    snowflake::Generator gen(1); // worker_id = 1

    std::uint64_t id = gen.next();

    std::cout << id << "\n";
}
```

### Extract Fields

```cpp
#include <snowflake/snowflake.hpp>
#include <iostream>

int main()
{
    snowflake::Generator gen(3);
    auto id = gen.next();

    std::cout << "Timestamp: "
              << snowflake::Generator::extract_timestamp_ms_since_epoch(id)
              << "\n";

    std::cout << "Worker: "
              << snowflake::Generator::extract_worker_id(id)
              << "\n";

    std::cout << "Sequence: "
              << snowflake::Generator::extract_sequence(id)
              << "\n";
}
```

### Multiple Workers

```cpp
#include <snowflake/snowflake.hpp>
#include <iostream>

int main()
{
    snowflake::Generator workerA(1);
    snowflake::Generator workerB(2);

    auto idA = workerA.next();
    auto idB = workerB.next();

    std::cout << idA << "\n";
    std::cout << idB << "\n";
}
```

IDs remain sortable by numeric comparison.

## API Overview

```cpp
snowflake::Config

snowflake::Generator(worker_id)
snowflake::Generator::next()

snowflake::Generator::compose_id(timestamp, worker, sequence)
snowflake::Generator::extract_timestamp_ms_since_epoch(id)
snowflake::Generator::extract_worker_id(id)
snowflake::Generator::extract_sequence(id)
```

## Bit Layout (Default)

| 41 bits timestamp | 10 bits worker | 12 bits sequence |

- Timestamp precision: milliseconds
- Worker range: 0 to 1023
- Sequence range: 0 to 4095 per millisecond per worker

## Complexity

All operations are constant time.

| Operation        | Time Complexity |
|-----------------|-----------------|
| Generate ID      | O(1)            |
| Field extraction | O(1)            |

## Semantics

- IDs increase over time.
- Numeric sorting preserves chronological order.
- Sequence resets each new millisecond.
- If sequence overflows within the same millisecond, generator waits for next millisecond.
- If system clock moves backwards, generation throws.

## Design Principles

- Deterministic behavior
- Explicit worker configuration
- Configurable epoch
- Minimal abstraction
- Header-only simplicity
- No runtime allocation

This library provides primitives only.

If you need:

- Centralized worker ID allocation
- Cross-datacenter coordination
- Distributed epoch management
- Cluster-safe clock control

Build them on top of this layer.

## Tests

```bash
vix build
vix tests
```

Tests verify:

- Monotonic ID generation
- Worker ID bounds
- Field extraction correctness
- Numeric sorting guarantees
- Batch generation ordering

## License

MIT License\
Copyright (c) Gaspard Kirira

