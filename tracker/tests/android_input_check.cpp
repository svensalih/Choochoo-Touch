// Linux host check of Android arming policy with simulated SDL devices.
#include "audio_input_manager.h"
#include "corelib_audio.h"
#include <cassert>
#include <cstdio>

static const char* names[] = {"Mic", "USB"};
static int opened = -1;
static bool reject = false;
int audioInputDeviceCount() { return 2; }
int audioInputDeviceName(int i, char* out, int size) {
  if (i < 0 || i >= 2 || !names[i]) return 1;
  std::snprintf(out, size, "%s", names[i]);
  return 0;
}
int audioInputSetup(AudioCaptureCallback*, int, int frames, int channels, int index) {
  assert(opened == -1 && frames == 512 && channels == 2);
  if (reject) return 1;
  opened = index;
  return 0;
}
void audioInputCleanup() { opened = -1; }

int main() {
  auto& mgr = audioInputManager;
  mgr.enumerate();
  names[1] = nullptr;
  assert(mgr.arm(1) == -1 && opened == -1);
  names[1] = "Mic";
  assert(mgr.arm(1) == -1 && opened == -1);
  names[1] = "USB";
  reject = true;
  assert(mgr.arm(1) == -1 && mgr.armedCount() == 0);
  reject = false;
  assert(mgr.arm(1) == 0 && opened == 1);
  assert(mgr.arm(1) == 0);
  assert(mgr.arm(0) == -1 && opened == 1 && mgr.armedCount() == 1);
  mgr.disarmAll();
  assert(mgr.arm(0) == 0 && opened == 0);
  mgr.disarmAll();
  assert(opened == -1);
  std::puts("Android input policy passed (mock devices)");
}
