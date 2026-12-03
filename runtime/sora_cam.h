// Sora in TotK (s321 e1): the driver's camera write (Legend of Kairi's linkpos_camera_set / _override_state, FPS Mode's
// first person), through upstream's freecam site (freecam.c freecam_hook, main+0x6286d4, set freecam). Windows only.
// TOTK_SORA_CAMSET = 0 (default: every call is ignored, the hook does exactly upstream's work) | 1.
#pragma once

#include <stdint.h>

#ifdef _WIN32
// Driver (game thread): on = 1 sets the camera's eye and target (world metres) and, with fovy > 0, its vertical view angle
// (rad; <= 0 keeps the game's). Renewed every update; 250 ms without a call = off by itself. on = 0: off at once (the
// game's camera at its next update). The view's up is the world's +Y (as the free camera), so a straight down or up view
// is refused. No effect while the free camera (TOTK_FREECAM_PAD / _KEY) is on.
__declspec(dllexport) void sora_totk_camera_set(int on, const double eye[3], const double target[3], float fovy);
// 0 off, 1 set (not written yet), 2 written and taken by the camera update (the game consumed the override)
__declspec(dllexport) int sora_totk_camera_override_state(void);

// freecam_hook, before sora_cam_tap and upstream's own work: writes the override into this component (when on) or puts
// back what it changed (when it went off). Game thread.
void sora_cam_apply(uint64_t cam);
// sora_cam_tap: the override pose this component takes this update (1), else 0 (the component's own pose)
int sora_cam_pose(uint64_t cam, double eye[3], double target[3], float *fovy);
#endif
