// A stand-in for Sora's driver DLL (tools/sora/hosttest/sora_host_test.c): -DNO_FRAME builds one without sora_mod_frame.
// Its unload does nothing on purpose (the host must clean up after a driver that leaves things on).
#include <windows.h>

#ifndef NO_FRAME
__declspec(dllexport) void sora_mod_frame(void) {}
#endif
__declspec(dllexport) void sora_mod_unload(void) {}
#ifdef WITH_PRESENT
// (s320) the optional paused tick (runtime/sora_present.h): counts its calls
__declspec(dllexport) int fake_present_calls;
__declspec(dllexport) void sora_mod_present(void) { fake_present_calls++; }
#endif
__declspec(dllexport) int fake_driver_id = FAKE_ID;
