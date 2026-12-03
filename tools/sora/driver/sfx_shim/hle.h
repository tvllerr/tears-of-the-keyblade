// Sora in TotK: stand-in for Sora in BotW's runtime/hle.h while its sora_sfx.c is built into the TotK driver DLL
// (tools/sora/driver/sora_totk_sfx.c). sora_sfx.c only needs LOG from it.
#pragma once
void sora_totk_sfx_log(const char *fmt, ...);
#define LOG(...) sora_totk_sfx_log(__VA_ARGS__)
