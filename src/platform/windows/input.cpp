/**
 * @file src/platform/windows/input.cpp
 * @brief Desktop input on Windows without virtual gamepad drivers.
 */
#include "src/config.h"
#include "src/platform/common.h"
#include "src/platform/virtualhid_input.h"

#include <Windows.h>

namespace platf {
  /** @brief Shared keyboard and mouse devices; no controller backend is created. */
  struct input_raw_t {
    virtualhid::input_context_t virtualhid;  ///< Desktop virtual input context.
  };

  input_t input() {
    return input_t {new input_raw_t {}};
  }

  virtualhid::input_context_t &virtualhid::get_input_context(input_t &input) {
    return input->virtualhid;
  }

  std::optional<util::point_t> get_mouse_loc(input_t & /*input*/) {
    POINT point;
    if (!GetCursorPos(&point)) {
      return std::nullopt;
    }
    return util::point_t {static_cast<double>(point.x), static_cast<double>(point.y)};
  }

  /** @brief Per-client touch and pen devices used by remote desktops. */
  struct client_input_raw_t: public client_input_t {
    /**
     * @brief Create touch and pen devices without allocating a controller.
     * @param input Shared desktop input context.
     */
    explicit client_input_raw_t(input_t &input):
        virtualhid {input->virtualhid} {}

    virtualhid::client_context_t virtualhid;  ///< Per-client touch and pen state.
  };

  std::unique_ptr<client_input_t> allocate_client_input_context(input_t &input) {
    return std::make_unique<client_input_raw_t>(input);
  }

  virtualhid::client_context_t &virtualhid::get_client_context(client_input_t *input) {
    return static_cast<client_input_raw_t *>(input)->virtualhid;
  }

  int alloc_gamepad(input_t &, const gamepad_id_t &, const gamepad_arrival_t &, feedback_queue_t) {
    return -1;
  }

  int rebind_gamepad(input_t &, const gamepad_id_t &, feedback_queue_t) {
    return -1;
  }

  void free_gamepad(input_t &, int) {}

  /**
   * @brief Ignore controller state packets in the remote-desktop fork.
   * @param input Unused desktop input context.
   * @param nr Unused controller slot.
   * @param gamepad_state Unused controller state.
   */
  void gamepad_update(input_t &input, int nr, const gamepad_state_t &gamepad_state) {
    static_cast<void>(input);
    static_cast<void>(nr);
    static_cast<void>(gamepad_state);
  }

  void gamepad_touch(input_t &, const gamepad_touch_t &) {}

  void gamepad_motion(input_t &, const gamepad_motion_t &) {}

  void gamepad_battery(input_t &, const gamepad_battery_t &) {}

  void freeInput(input_raw_t *input) {
    std::default_delete<input_raw_t> {}(input);
  }

  std::vector<supported_gamepad_t> &supported_gamepads(input_t *) {
    static std::vector<supported_gamepad_t> none;
    return none;
  }

  /**
   * @brief Advertise desktop touch and pen support without controller extensions.
   * @return Desktop input capability flags.
   */
  platform_caps::caps_t get_capabilities() {
    if (config::input.native_pen_touch) {
      const auto runtime = virtualhid::create_runtime();
      if (runtime) {
        const auto &caps = runtime->capabilities();
        if (caps.supports_touchscreen || caps.supports_pen_tablet) {
          return platform_caps::pen_touch;
        }
      }
    }
    return 0;
  }
}  // namespace platf
