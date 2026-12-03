// Sora in TotK: stand-in for Sora in BotW's runtime/settings.h (sora_sfx.c reads g_settings.volume only).
// tools/sora/driver/sora_totk_sfx.c sets it from TOTK_VOLUME (percent), as runtime/audio_mixer.c host_volume does.
#pragma once
typedef struct { float volume; } Settings;
extern Settings g_settings;
