/**
 * @file src/platform/windows/mouse_keys_guard.h
 * @brief Read-only pointer availability policy; accessibility settings remain user-owned.
 */
#pragma once

#include <functional>
#include <optional>

namespace platf::cursor {
  /** @brief Pointer query only; deliberately exposes no Mouse Keys settings writer. */
  struct cursor_presence_api_t {
    std::function<bool()> mouse_present;  ///< Query Windows pointer availability.
  };

  /** @brief Pointer availability transitions for bounded diagnostics. */
  enum class result_e {
    unchanged,  ///< Availability has not changed during this stream.
    mouse_available,  ///< Windows reports a pointing device.
    mouse_missing,  ///< Windows reports no pointing device; settings stay untouched.
  };

  /** @brief Observe pointer availability without changing Mouse Keys or Num Lock. */
  class cursor_presence_guard_t {
  public:
    /** @brief Begin a stream with a fresh diagnostic observation. */
    void begin_session() {
      previous_.reset();
    }

    /**
     * @brief Report availability transitions without attempting a cursor workaround.
     * @param api Read-only Windows pointer query.
     * @return A new availability transition, or unchanged.
     */
    result_e ensure(const cursor_presence_api_t &api) {
      const bool present = api.mouse_present();
      if (previous_ && *previous_ == present) {
        return result_e::unchanged;
      }
      previous_ = present;
      return present ? result_e::mouse_available : result_e::mouse_missing;
    }

  private:
    std::optional<bool> previous_;  ///< Last availability observation in this stream.
  };

  /** @brief Observe pointer availability at stream startup without writing accessibility settings. */
  void streaming_started();
  /** @brief End observation while preserving all user cursor and keypad settings. */
  void streaming_stopped();
  /** @brief Observe pointer hotplug during a stream; never enable Mouse Keys. */
  void ensure_mouse_cursor();
}  // namespace platf::cursor
