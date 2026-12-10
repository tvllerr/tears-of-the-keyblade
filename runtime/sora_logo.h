// Sora in TotK (Tears of the Keyblade), s324 logo: the title screen's "Tears of the Keyblade" logo.
//
// Legend of Kairi (sw-a41 runtime/services/fs.c logo_tex_patch) swaps BotW's title logo at load: the setup bakes the new
// texture's swizzled bytes from the player's own files (sorabuild logo_build.py: BotW's own words and letters, the Kingdom
// Key from their KINGDOM HEARTS) into a file, and the exe copies them over the logo texture in the unpacked layout archive
// (SAVAGEWIND_LOGO_TEX). Tears does the same: the setup's logo step (tools/sora/installer/logo.py +
// tools/sora/kh2bake/logo_tears.py) bakes SORA_LOGO_FILE (TotK's western logo texture redrawn: "THE LEGEND OF ZELDA / TEARS
// OF THE KEYBLADE", the Kingdom Key in the Master Sword's place), and runtime/sora_logo.c copies it over the texture
// SORA_LOGO_TEX at start in the two layout archives that have it, UI/LayoutArchive/Common (the copy the title screen
// draws: a Title archive with the new logo alone changed nothing, measured s324) and Title, as the game would read them
// (the port's romfs-patches* folders replace Common in several versions: prompts, HUD shapes; a player's mod may too),
// and runtime/romfs.c serves the result from <profile>/sora-logo/ like its other generated files (camera_overlay). The
// layout archives are not unpacked by the host's zstd decoder (runtime/ov_zstd.c sees neither, measured s324), so the
// patch cannot be made at load as Legend of Kairi's is. Only a texture of exactly SORA_LOGO_W x SORA_LOGO_H, format SORA_LOGO_FMT, SORA_LOGO_SIZE bytes is
// touched: anything else (another game version, a mod's logo) keeps its own.
// Switch read at start: TOTK_SORA_LOGO=1 on, 0 off, unset = SORA_LOGO_DEFAULT. TOTK_SORA_LOGO_TEX=<file> in place of
// <folder of romfs-index.bin>/SORA_LOGO_FILE. Off, the file missing or the wrong size: exactly TotK's logo (logged).
// (s324 loadlogo) The loading screen's logo too, as Legend of Kairi swaps BotW's (sw-a41 fs.c logo_tex_patch, Logo2D_00^d,
// s135): blyt/LoadingFade_00 draws the western logo from SORA_LOGO_LOAD_MASK_TEX (its gauge fill) over
// SORA_LOGO_LOAD_OUTLINE_TEX (the logo in black over a white glow), both on the title logo's texel grid, in the same two
// archives. The setup bakes both (tools/sora/kh2bake/logo_load.py, from the new title logo); the sub-switch
// TOTK_SORA_LOGO_LOAD (1 on, 0 off, unset = SORA_LOGO_LOAD_DEFAULT; only while TOTK_SORA_LOGO is on) copies them. Off, or
// either file missing or the wrong size: the loading screen keeps TotK's logo (logged), the title logo is as before.
// Pure (no Win32, no game): host test tools/sora/hosttest/sora_logo_test.c.
#pragma once

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#ifndef SORA_LOGO_DEFAULT
#define SORA_LOGO_DEFAULT 1   // (s324) ON: live title-screen check PASS 2026-12-07 (S324_HELPER_LOGO.md; verified = default ON)
#endif

#define SORA_LOGO_FILE "sora-data/logo/tears_title_logo.bin"   // = tools/sora/installer/logo.py OUT
#define SORA_LOGO_TEX "Logo_EN_S_Full_00^w"                    // TotK 1.4.3: the western title logo (Title_00)
#define SORA_LOGO_W 330u
#define SORA_LOGO_H 297u
#define SORA_LOGO_FMT 0x2D06u                                  // ASTC 4x4 sRGB
#define SORA_LOGO_SIZE 172032u                                 // its swizzled bytes (block height 8)

#ifndef SORA_LOGO_LOAD_DEFAULT
#define SORA_LOGO_LOAD_DEFAULT 1   // (s324 loadlogo) ON: live loading-screen check PASS 2026-12-07 (S324_HELPER_LOADLOGO.md)
#endif
#define SORA_LOGO_LOAD_MASK_FILE "sora-data/logo/tears_load_mask.bin"         // = tools/sora/installer/logo.py LOAD_OUT
#define SORA_LOGO_LOAD_MASK_TEX "Logo_EN_S_00^s"                              // TotK 1.4.3: the loading logo's mask
#define SORA_LOGO_LOAD_MASK_FMT 0x1D01u                                       // BC4
#define SORA_LOGO_LOAD_MASK_SIZE 90112u                                       // its swizzled bytes (block height 8)
#define SORA_LOGO_LOAD_OUTLINE_FILE "sora-data/logo/tears_load_outline.bin"
#define SORA_LOGO_LOAD_OUTLINE_TEX "Logo_EN_S_Outline^w"                      // the loading logo's outline + glow
#define SORA_LOGO_LOAD_OUTLINE_SIZE 172032u                                   // ASTC 4x4 sRGB (SORA_LOGO_FMT), block height 8

// The textures this file can replace (the same 330 x 297 grid): the title logo, the loading logo's mask and outline.
typedef struct { const char *tex, *file; uint32_t w, h, fmt, size; } sora_logo_part;
enum { SORA_LOGO_TITLE, SORA_LOGO_LOAD_MASK, SORA_LOGO_LOAD_OUTLINE, SORA_LOGO_PARTS };
static const sora_logo_part sora_logo_parts[SORA_LOGO_PARTS] = {
    {SORA_LOGO_TEX, SORA_LOGO_FILE, SORA_LOGO_W, SORA_LOGO_H, SORA_LOGO_FMT, SORA_LOGO_SIZE},
    {SORA_LOGO_LOAD_MASK_TEX, SORA_LOGO_LOAD_MASK_FILE, SORA_LOGO_W, SORA_LOGO_H, SORA_LOGO_LOAD_MASK_FMT, SORA_LOGO_LOAD_MASK_SIZE},
    {SORA_LOGO_LOAD_OUTLINE_TEX, SORA_LOGO_LOAD_OUTLINE_FILE, SORA_LOGO_W, SORA_LOGO_H, SORA_LOGO_FMT, SORA_LOGO_LOAD_OUTLINE_SIZE},
};

// A switch's setting: "0" = off, any other non-empty value = on, unset or "" = dflt.
static inline int sora_logo_switch(const char *setting, int dflt) {
    if (!setting || !setting[0]) return dflt;
    return !(setting[0] == '0' && setting[1] == 0);
}

// 1 when the logo is wanted: TOTK_SORA_LOGO "0" = off, any other non-empty value = on, unset or "" = the compiled default.
static inline int sora_logo_want(const char *setting) { return sora_logo_switch(setting, SORA_LOGO_DEFAULT); }

// (s324 loadlogo) 1 when the loading screen's logo is wanted too: TOTK_SORA_LOGO_LOAD, same rule, SORA_LOGO_LOAD_DEFAULT.
static inline int sora_logo_load_want(const char *setting) { return sora_logo_switch(setting, SORA_LOGO_LOAD_DEFAULT); }

static inline uint16_t sora_logo_u16(const uint8_t *p) { return (uint16_t)(p[0] | p[1] << 8); }
static inline uint32_t sora_logo_u32(const uint8_t *p) { return (uint32_t)sora_logo_u16(p) | (uint32_t)sora_logo_u16(p + 2) << 16; }
static inline uint64_t sora_logo_u64(const uint8_t *p) { return (uint64_t)sora_logo_u32(p) | (uint64_t)sora_logo_u32(p + 4) << 32; }

// The member `name` of a little-endian SARC (TotK's): its bytes [*start, *end) in arc. 1 found, 0 not.
static inline int sora_logo_sarc_find(const uint8_t *arc, size_t n, const char *name, size_t *start, size_t *end) {
    if (n < 0x20 || memcmp(arc, "SARC", 4) || sora_logo_u16(arc + 6) != 0xFEFF) return 0;
    size_t hl = sora_logo_u16(arc + 4), data = sora_logo_u32(arc + 0xC);
    if (hl + 12 > n || memcmp(arc + hl, "SFAT", 4)) return 0;
    size_t count = sora_logo_u16(arc + hl + 6), nodes = hl + 12;
    if (nodes + count * 16 + 8 > n) return 0;
    size_t names = nodes + count * 16 + 8, len = strlen(name);
    if (memcmp(arc + nodes + count * 16, "SFNT", 4)) return 0;
    for (size_t i = 0; i < count; i++) {
        const uint8_t *e = arc + nodes + i * 16;
        uint32_t attr = sora_logo_u32(e + 4);
        if (!(attr >> 24)) continue;   // no name
        size_t o = names + (size_t)(attr & 0xFFFFFF) * 4;
        if (o + len + 1 > n || memcmp(arc + o, name, len + 1)) continue;
        size_t s = data + sora_logo_u32(e + 8), t = data + sora_logo_u32(e + 12);
        if (s > t || t > n) return 0;
        *start = s, *end = t;
        return 1;
    }
    return 0;
}

// The data offset of texture `name` in a BNTX (from its start), checked to be w x h, format fmt, size bytes, inside b.
// -1 no such texture, -2 the texture is there but not as expected (another version or a mod's: left alone).
static inline long long sora_logo_bntx_find(const uint8_t *b, size_t n, const char *name, uint32_t w, uint32_t h, uint32_t fmt,
                                            uint32_t size) {
    if (n < 0x30 || memcmp(b, "BNTX", 4)) return -1;
    uint32_t count = sora_logo_u32(b + 0x24);
    uint64_t table = sora_logo_u64(b + 0x28);
    size_t len = strlen(name);
    if (count > 65536 || table > n || (uint64_t)count * 8 > n - table) return -1;
    for (uint32_t i = 0; i < count; i++) {
        uint64_t p = sora_logo_u64(b + table + 8ull * i);
        if (p > n || n - p < 0x78 || memcmp(b + p, "BRTI", 4)) continue;
        uint64_t np = sora_logo_u64(b + p + 0x60);
        if (np > n || n - np < len + 2 || sora_logo_u16(b + np) != len || memcmp(b + np + 2, name, len)) continue;
        uint64_t mp = sora_logo_u64(b + p + 0x70);
        if (sora_logo_u32(b + p + 0x1C) != fmt || sora_logo_u32(b + p + 0x24) != w || sora_logo_u32(b + p + 0x28) != h ||
            sora_logo_u32(b + p + 0x50) != size || mp > n || n - mp < 8)
            return -2;
        uint64_t off = sora_logo_u64(b + mp);
        if (off > n || n - off < size) return -2;
        return (long long)off;
    }
    return -1;
}

// Where part (sora_logo_parts[part])'s texture data starts in an unpacked layout archive (from the archive's start, > 0),
// 0 no such texture here (or no such part), -1 there but not as expected.
static inline long long sora_logo_part_at(const uint8_t *arc, size_t n, int part) {
    if (part < 0 || part >= SORA_LOGO_PARTS) return 0;
    const sora_logo_part *p = &sora_logo_parts[part];
    size_t s, e;
    if (!sora_logo_sarc_find(arc, n, "timg/__Combined.bntx", &s, &e)) return 0;
    long long off = sora_logo_bntx_find(arc + s, e - s, p->tex, p->w, p->h, p->fmt, p->size);
    if (off == -1) return 0;
    if (off < 0) return -1;
    return (long long)s + off;
}

// One part (sora_logo_parts[part]) into an unpacked layout archive: tex (its size bytes) over its texture of
// timg/__Combined.bntx. 1 patched, 0 no such texture here, -1 there but not as expected (left alone).
static inline int sora_logo_patch_part(uint8_t *arc, size_t n, int part, const uint8_t *tex) {
    long long at = sora_logo_part_at(arc, n, part);
    if (at <= 0) return (int)at;
    memcpy(arc + (size_t)at, tex, sora_logo_parts[part].size);
    return 1;
}

// (s324 loadlogo) The loading screen's two parts together: both patched (1), or neither (0 / -1 as for the first that is not
// there as expected), so a layout archive never gets a new mask with TotK's outline or the other way round.
static inline int sora_logo_patch_load(uint8_t *arc, size_t n, const uint8_t *mask, const uint8_t *outline) {
    long long m = sora_logo_part_at(arc, n, SORA_LOGO_LOAD_MASK), o = sora_logo_part_at(arc, n, SORA_LOGO_LOAD_OUTLINE);
    if (m <= 0 || o <= 0) return (int)(m <= 0 ? m : o);
    memcpy(arc + (size_t)m, mask, SORA_LOGO_LOAD_MASK_SIZE);
    memcpy(arc + (size_t)o, outline, SORA_LOGO_LOAD_OUTLINE_SIZE);
    return 1;
}

// The title logo into an unpacked layout archive: tex (SORA_LOGO_SIZE bytes) over SORA_LOGO_TEX of timg/__Combined.bntx.
// 1 patched, 0 no such texture here, -1 there but not as expected (left alone).
static inline int sora_logo_patch(uint8_t *arc, size_t n, const uint8_t *tex) {
    return sora_logo_patch_part(arc, n, SORA_LOGO_TITLE, tex);
}

// The host side (runtime/sora_logo.c), called by runtime/romfs.c sora_logo_overlay at start: sora_logo_init (the switches,
// the files, a log line each; 1 when the logo is on and any of its files read), then sora_logo_build for each layout archive (in: its
// packed bytes as served, zsdic: Pack/ZsDic.pack.zs as served; *out malloc'd: the archive with the logo, packed with the
// same dictionary; 1 made, 0 not: logged). Not in the host test.
int sora_logo_init(const char *index_dir);
int sora_logo_build(const char *rel, const void *in, size_t n, const void *zsdic, size_t zsdic_n, void **out, size_t *out_n);
