/**
 * @file src/platform/windows/mouse_keys.cpp
 * @brief Report missing pointing devices without taking over the numeric keypad.
 */
#include "mouse_keys_guard.h"
#include "src/logging.h"

#include <mutex>
#include <Windows.h>

namespace platf::cursor {
  namespace {
    /** @brief Read-only pointer observer shared by frame and session callbacks. */
    class service_t {
    public:
      /** @brief Begin pointer observation; preserve the user's Mouse Keys setting. */
      void start() {
        std::lock_guard lock(mutex_);
        streaming_ = true;
        guard_.begin_session();
        report(guard_.ensure(api_));
      }

      /** @brief End pointer observation without restoring or enabling accessibility settings. */
      void stop() {
        std::lock_guard lock(mutex_);
        streaming_ = false;
        guard_.begin_session();
        BOOST_LOG(info) << "[CURSOR_SETTINGS_PRESERVED] Cursor protection left Mouse Keys and numeric-keypad settings unchanged";
      }

      /** @brief Report availability changes during streaming without writing settings. */
      void ensure() {
        std::lock_guard lock(mutex_);
        if (streaming_) {
          report(guard_.ensure(api_));
        }
      }

    private:
      /**
       * @brief Emit one diagnostic per availability transition.
       * @param result Pointer availability transition.
       */
      void report(result_e result) {
        switch (result) {
          case result_e::mouse_missing:
            BOOST_LOG(warning) << "[CURSOR_NO_MOUSE] Windows reports no pointing device; Mouse Keys remains user-controlled to preserve the numeric keypad. Windows may hide the host cursor until a mouse or touchpad is available";
            break;
          case result_e::mouse_available:
            BOOST_LOG(info) << "[CURSOR_MOUSE_AVAILABLE] Windows reports a pointing device; accessibility settings unchanged";
            break;
          default:
            break;
        }
      }

      std::mutex mutex_;  ///< Serializes frame and session callbacks.
      cursor_presence_guard_t guard_;  ///< Read-only availability transition policy.
      cursor_presence_api_t api_ {
        [] {
          return GetSystemMetrics(SM_MOUSEPRESENT) != 0;
        }
      };  ///< No accessibility settings reader or writer.
      bool streaming_ {false};  ///< Frame observations are allowed only during streaming.
    };

    /**
     * @brief Return the process-local read-only pointer observer.
     * @return Observer shared by streaming lifecycle callbacks.
     */
    service_t &service() {
      static service_t instance;
      return instance;
    }
  }  // namespace

  void streaming_started() {
    service().start();
  }

  void streaming_stopped() {
    service().stop();
  }

  void ensure_mouse_cursor() {
    service().ensure();
  }
}  // namespace platf::cursor
