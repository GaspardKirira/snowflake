/**
 * @file snowflake.hpp
 * @brief Twitter Snowflake-style 64-bit sortable ID generator.
 *
 * Generates 64-bit IDs composed of:
 * - Timestamp (milliseconds since custom epoch)
 * - Worker ID
 * - Sequence (per-millisecond counter)
 *
 * This yields:
 * - Globally unique IDs (given unique worker_id per node)
 * - Lexicographically sortable by numeric order (time order)
 * - High throughput (multiple IDs per millisecond per worker)
 *
 * Default layout (classic-style):
 * - 41 bits: timestamp (ms since epoch)
 * - 10 bits: worker_id
 * - 12 bits: sequence
 *
 * Total: 63 bits used (fits in signed 64-bit), returned as uint64_t.
 *
 * Requirements: C++17+
 * Header-only. Zero external dependencies.
 */

#ifndef SNOWFLAKE_SNOWFLAKE_HPP
#define SNOWFLAKE_SNOWFLAKE_HPP

#include <atomic>
#include <chrono>
#include <cstdint>
#include <stdexcept>
#include <thread>

namespace snowflake
{
  struct Config
  {
    std::uint64_t epoch_ms = 1609459200000ULL; // 2021-01-01T00:00:00Z

    std::uint8_t timestamp_bits = 41;
    std::uint8_t worker_bits = 10;
    std::uint8_t sequence_bits = 12;

    std::uint32_t max_worker_id() const
    {
      return (worker_bits >= 32) ? 0xFFFFFFFFu : ((1u << worker_bits) - 1u);
    }

    std::uint32_t max_sequence() const
    {
      return (sequence_bits >= 32) ? 0xFFFFFFFFu : ((1u << sequence_bits) - 1u);
    }

    std::uint8_t worker_shift() const { return sequence_bits; }
    std::uint8_t time_shift() const { return static_cast<std::uint8_t>(worker_bits + sequence_bits); }

    bool valid_layout() const
    {
      const int total = static_cast<int>(timestamp_bits) + static_cast<int>(worker_bits) + static_cast<int>(sequence_bits);
      return total <= 63 && timestamp_bits > 0 && worker_bits > 0 && sequence_bits > 0;
    }
  };

  namespace detail
  {
    inline std::uint64_t now_ms()
    {
      using namespace std::chrono;
      return static_cast<std::uint64_t>(
          duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count());
    }

    inline void spin_wait_until_next_ms(std::uint64_t last_ms)
    {
      // Busy wait with occasional yield to reduce CPU burn on slower systems.
      // This is the classic Snowflake behavior when sequence overflows.
      for (;;)
      {
        const std::uint64_t n = now_ms();
        if (n > last_ms)
          return;
        std::this_thread::yield();
      }
    }
  } // namespace detail

  class Generator
  {
  public:
    explicit Generator(std::uint32_t worker_id, Config cfg = {})
        : worker_id_(worker_id), cfg_(cfg)
    {
      if (!cfg_.valid_layout())
        throw std::runtime_error("snowflake: invalid bit layout (must fit within 63 bits)");

      if (worker_id_ > cfg_.max_worker_id())
        throw std::runtime_error("snowflake: worker_id out of range");
    }

    std::uint32_t worker_id() const { return worker_id_; }
    const Config &config() const { return cfg_; }

    std::uint64_t next()
    {
      for (;;)
      {
        const std::uint64_t now = detail::now_ms();
        if (now < cfg_.epoch_ms)
          throw std::runtime_error("snowflake: system clock before epoch");

        const std::uint64_t ts = now - cfg_.epoch_ms;

        const std::uint64_t prev = state_.load(std::memory_order_relaxed);
        const std::uint64_t prev_ts = prev >> cfg_.sequence_bits;
        const std::uint64_t prev_seq = prev & cfg_.max_sequence();

        if (ts < prev_ts)
        {
          // Clock moved backwards (NTP, VM, manual change).
          // We refuse to generate to avoid duplicates.
          throw std::runtime_error("snowflake: clock moved backwards");
        }

        std::uint64_t new_ts = ts;
        std::uint64_t new_seq = 0;

        if (ts == prev_ts)
        {
          new_seq = prev_seq + 1;
          if (new_seq > cfg_.max_sequence())
          {
            // Sequence overflow in same millisecond -> wait next millisecond.
            detail::spin_wait_until_next_ms(now);
            continue;
          }
        }

        const std::uint64_t new_state = (new_ts << cfg_.sequence_bits) | new_seq;

        if (state_.compare_exchange_weak(
                const_cast<std::uint64_t &>(prev), new_state,
                std::memory_order_acq_rel, std::memory_order_relaxed))
        {
          return compose_id(new_ts, static_cast<std::uint32_t>(worker_id_), static_cast<std::uint32_t>(new_seq));
        }
      }
    }

    static std::uint64_t compose_id(std::uint64_t timestamp_ms_since_epoch,
                                    std::uint32_t worker_id,
                                    std::uint32_t sequence,
                                    const Config &cfg = {})
    {
      if (!cfg.valid_layout())
        throw std::runtime_error("snowflake: invalid bit layout");

      if (worker_id > cfg.max_worker_id())
        throw std::runtime_error("snowflake: worker_id out of range");

      if (sequence > cfg.max_sequence())
        throw std::runtime_error("snowflake: sequence out of range");

      // Mask timestamp to configured bits.
      const std::uint64_t ts_mask =
          (cfg.timestamp_bits >= 64) ? ~0ULL : ((1ULL << cfg.timestamp_bits) - 1ULL);

      const std::uint64_t ts = (timestamp_ms_since_epoch & ts_mask);

      const std::uint64_t id =
          (ts << cfg.time_shift()) |
          (static_cast<std::uint64_t>(worker_id) << cfg.worker_shift()) |
          static_cast<std::uint64_t>(sequence);

      return id;
    }

    static std::uint64_t extract_timestamp_ms_since_epoch(std::uint64_t id, const Config &cfg = {})
    {
      if (!cfg.valid_layout())
        throw std::runtime_error("snowflake: invalid bit layout");
      return id >> cfg.time_shift();
    }

    static std::uint32_t extract_worker_id(std::uint64_t id, const Config &cfg = {})
    {
      if (!cfg.valid_layout())
        throw std::runtime_error("snowflake: invalid bit layout");

      const std::uint64_t mask = static_cast<std::uint64_t>(cfg.max_worker_id());
      return static_cast<std::uint32_t>((id >> cfg.worker_shift()) & mask);
    }

    static std::uint32_t extract_sequence(std::uint64_t id, const Config &cfg = {})
    {
      if (!cfg.valid_layout())
        throw std::runtime_error("snowflake: invalid bit layout");

      const std::uint64_t mask = static_cast<std::uint64_t>(cfg.max_sequence());
      return static_cast<std::uint32_t>(id & mask);
    }

    std::uint64_t now_ms_since_epoch() const
    {
      const std::uint64_t now = detail::now_ms();
      if (now < cfg_.epoch_ms)
        return 0;
      return now - cfg_.epoch_ms;
    }

  private:
    std::uint32_t worker_id_;
    Config cfg_;

    // Packed state: high bits timestamp(ms since epoch), low bits sequence.
    std::atomic<std::uint64_t> state_{0};
  };

} // namespace snowflake

#endif
