// Sora in TotK: the exe side of Sora's driver DLL (runtime/sora_host_win.c). Windows only for now.
#pragma once

#include <stdint.h>

// The player's position (actor +0x2b4, frame_rate.c player_pos): 1 when read, 0 before the player is in the world.
int frame_step_player_pos(float xyz[3]);

#ifdef _WIN32
// The camera component update (freecam.c freecam_hook, set freecam on): hands each updated component to Sora's side,
// which keeps the pose of the player camera.
void sora_cam_tap(uint64_t cam);
// (s321 e1) before the tap: the driver's camera write (runtime/sora_cam_win.c, sora_cam.h; TOTK_SORA_CAMSET=1)
void sora_cam_apply(uint64_t cam);
int sora_cam_pose(uint64_t cam, double eye[3], double target[3], float *fovy);
// The bridge (sora_host_win.c, exported to the driver DLL) that sora_draw_win.c reads too.
__declspec(dllexport) int sora_totk_link_pos(float xyz[3]);
__declspec(dllexport) int sora_totk_camera(double eye[3], double target[3], float *fovy);
// Each player update (sora_player_hook, game thread, before the driver): the Player actor and the update's time for
// the world API (runtime/sora_world_win.c, sora_world.h).
void sora_world_note_update(uint64_t player_actor);
// (s321 bstance) the Player actor of the last update (0 before the first), for runtime/sora_equip_win.c (game thread)
uint64_t sora_world_player(void);
#endif
