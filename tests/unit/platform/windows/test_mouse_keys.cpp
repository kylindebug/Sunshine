/**
 * @file tests/unit/platform/windows/test_mouse_keys.cpp
 * @brief Regressions for cursor observation that preserves user-owned accessibility settings.
 */
#ifdef _WIN32
  #include "src/platform/windows/mouse_keys_guard.h"

  #include <gtest/gtest.h>
  #include <Windows.h>

namespace {
  using namespace platf::cursor;

  TEST(CursorPresence, MissingMouseNeverRequiresSettingsAccess) {
    cursor_presence_guard_t guard;
    const cursor_presence_api_t api {[] {
      return false;
    }};
    guard.begin_session();
    EXPECT_EQ(guard.ensure(api), result_e::mouse_missing);
    for (int frame = 0; frame < 100; ++frame) {
      EXPECT_EQ(guard.ensure(api), result_e::unchanged);
    }
  }

  TEST(CursorPresence, AvailableMouseDoesNotRepeatDiagnostics) {
    cursor_presence_guard_t guard;
    const cursor_presence_api_t api {[] {
      return true;
    }};
    EXPECT_EQ(guard.ensure(api), result_e::mouse_available);
    EXPECT_EQ(guard.ensure(api), result_e::unchanged);
  }

  TEST(CursorPresence, HotUnplugAndReplugOnlyReportTransitions) {
    cursor_presence_guard_t guard;
    bool present = true;
    const cursor_presence_api_t api {[&] {
      return present;
    }};
    EXPECT_EQ(guard.ensure(api), result_e::mouse_available);
    present = false;
    EXPECT_EQ(guard.ensure(api), result_e::mouse_missing);
    EXPECT_EQ(guard.ensure(api), result_e::unchanged);
    present = true;
    EXPECT_EQ(guard.ensure(api), result_e::mouse_available);
  }

  TEST(CursorPresence, HeadlessReconnectsRemainReadOnly) {
    cursor_presence_guard_t guard;
    const cursor_presence_api_t api {[] {
      return false;
    }};
    for (int session = 0; session < 10; ++session) {
      guard.begin_session();
      EXPECT_EQ(guard.ensure(api), result_e::mouse_missing);
      EXPECT_EQ(guard.ensure(api), result_e::unchanged);
    }
  }

  #ifdef SUNSHINE_TESTS
  TEST(CursorSettings, RealServicePreservesMouseKeysAcrossReconnects) {
    MOUSEKEYS before {};
    before.cbSize = sizeof(before);
    ASSERT_TRUE(SystemParametersInfoW(SPI_GETMOUSEKEYS, 0, &before, 0));
    for (int session = 0; session < 4; ++session) {
      streaming_started();
      for (int frame = 0; frame < 10; ++frame) {
        ensure_mouse_cursor();
      }
      streaming_stopped();
      MOUSEKEYS after {};
      after.cbSize = sizeof(after);
      ASSERT_TRUE(SystemParametersInfoW(SPI_GETMOUSEKEYS, 0, &after, 0));
      EXPECT_EQ(after.dwFlags, before.dwFlags);
      EXPECT_EQ(after.iMaxSpeed, before.iMaxSpeed);
      EXPECT_EQ(after.iTimeToMaxSpeed, before.iTimeToMaxSpeed);
      EXPECT_EQ(after.iCtrlSpeed, before.iCtrlSpeed);
      EXPECT_EQ(after.dwReserved1, before.dwReserved1);
      EXPECT_EQ(after.dwReserved2, before.dwReserved2);
    }
  }
  #endif
}  // namespace
#endif
