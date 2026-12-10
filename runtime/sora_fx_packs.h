// Sora-in-BotW (s328 fxpack, user's pick "per-boss effect packs", recon/s328/S328_HELPER_SLIM.md option 3): the effect
// pack TABLE of the fx player. Pack 0 = fx.bin (as always); packs 1.. = every data/fx/fx_hl_<kind>.bin next to it (one
// Heartless / boss kind's KH2 effects, tools/sorabuild/fx/heartlessfx.py --pack), each in the SAME 'SKFX' v1 format with its
// own textures and its own uint32 offsets (so fx.bin no longer grows per boss and no file meets the 4 GB wall).
// Pure C (no Vulkan, no game): runtime/sora_fx.c (LoK, exe side) and Tears' runtime/sora_fx_win.c include it; host test
// runtime/test/fxpack_test.c.
//
// Global element ids (what sora_fx_id / sora_fx_spawn hand around, the DLL keeps them as ints, co-op sends them as uint16):
//   pack 0 (fx.bin): 0 .. neff-1 exactly as before
//   packs 1..: from FXP_ID0 (0x4000) on, in file-name order, each pack's elements in its own order. fx.bin rows added later do
//   not move them; two games with the same files give the same ids (as fx.bin's ids today).
// Name lookup: the packs FIRST (file-name order), then fx.bin. So an old fx.bin that still holds a kind's hl_* rows (data
// built before the packs) works alone, and a pack (newer, built on its own) wins over such old rows.
// Textures: one global list for the GPU: pack 0's at 0.., each pack's after the previous ones (FxPack.tex0); 0xFFFF = none.
// Pack 0 is taken as sora_fx.c checked it before (unchanged); packs 1.. get the strict check (fxp_parse: every table,
// texture, element frame range and batch vertex range inside the file), so the player never reads outside a pack.
#ifndef SORA_FX_PACKS_H
#define SORA_FX_PACKS_H
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if defined(_WIN32) && !defined(FXP_USE_DIRENT)  // (FXP_USE_DIRENT: the Linux branch on a Windows host, fxpack_test's 2nd build)
#include <windows.h>  // FindFirstFileA (fxp_list)
#else
#include <dirent.h>
#endif

// ------------------------------------------------------------------ the 'SKFX' v1 records (tools/sorabuild/fx/fxbake.py)
typedef struct { uint32_t w, h, off, pad; } FTex;
typedef struct { char name[32]; uint32_t first_frame, frames, loops, pax; int32_t bone; uint32_t fade, max_verts, pad; } FEff;
typedef struct { uint32_t first_batch, n; } FFrame;
typedef struct { uint16_t tex; uint8_t flags, blend, clamp, pad[3]; uint32_t first, n; float upright[9]; } FBatch;
typedef struct { float p[3], off[3], uv[2]; uint16_t age, pad; uint8_t rgba[4]; } FVert;
typedef struct { uint32_t slot, start, end; } FTrail;

#define FXP_MAX 32          // fx.bin + up to 31 kind packs
#define FXP_ID0 0x4000      // first global id of pack 1 (fx.bin has 845 elements in s328)
#define FXP_NAME 64         // a pack's file name (no folder)
#define FXP_PREFIX "fx_hl_" // the files fxp_list takes (a stray fx_*.bin copy of fx.bin must never shadow fx.bin's names)

typedef struct {
    const uint8_t *mem;  // the file (a view or a malloc; the caller owns it)
    size_t n;
    bool mapped;
    char file[FXP_NAME];
    uint32_t ntex, neff, nframes, nbatch, nvert, ntrail, pix_bytes;
    const FTex *tex;
    const FEff *eff;
    const FFrame *frame;
    const FBatch *batch;
    const FVert *vert;
    const FTrail *trail;
    const uint8_t *pix;
    uint32_t id0, tex0;  // first global element id, first global texture index
} FxPack;

typedef struct {
    FxPack pk[FXP_MAX];  // pk[0] = fx.bin
    int n;
    uint32_t ntex_all;   // every pack's textures (the GPU's white goes after them)
    uint32_t next_id;    // the next pack's id0
} FxPacks;

#if defined(__GNUC__) || defined(__clang__)
__attribute__((format(printf, 3, 4)))
#endif
static void fxp_why(char *why, size_t nwhy, const char *fmt, ...) {
    if (!why || !nwhy) return;
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(why, nwhy, fmt, ap);
    va_end(ap);
}

// header + table pointers only (no range checks): what sora_fx.c's pack_load did for fx.bin. false = not 'SKFX' v1.
static bool fxp_header(FxPack *p, const uint8_t *mem, size_t n) {
    if (!mem || n < 64 || memcmp(mem, "SKFX", 4)) return false;
    uint32_t h[16];
    memcpy(h, mem, sizeof h);
    if (h[1] != 1) return false;
    p->mem = mem, p->n = n;
    p->ntex = h[2], p->neff = h[3], p->nframes = h[4], p->nbatch = h[5], p->nvert = h[6], p->ntrail = h[7], p->pix_bytes = h[15];
    p->tex = (const FTex *)(mem + h[8]), p->eff = (const FEff *)(mem + h[9]), p->frame = (const FFrame *)(mem + h[10]);
    p->batch = (const FBatch *)(mem + h[11]), p->vert = (const FVert *)(mem + h[12]), p->trail = (const FTrail *)(mem + h[13]);
    p->pix = mem + h[14];
    return true;
}

// the strict check of a kind pack (packs 1..): -> false + why
static bool fxp_parse(FxPack *p, const uint8_t *mem, size_t n, char *why, size_t nwhy) {
    memset(p, 0, sizeof *p);
    if (!mem || n < 64 || memcmp(mem, "SKFX", 4)) { fxp_why(why, nwhy, "not an SKFX pack (%llu bytes)", (unsigned long long)n); return false; }
    uint32_t h[16];
    memcpy(h, mem, sizeof h);
    if (h[1] != 1) { fxp_why(why, nwhy, "version %u, want 1", h[1]); return false; }
    struct { uint32_t off; uint64_t bytes; uint32_t align; } tab[7] = {
        {h[8], (uint64_t)h[2] * sizeof(FTex), 4}, {h[9], (uint64_t)h[3] * sizeof(FEff), 4}, {h[10], (uint64_t)h[4] * sizeof(FFrame), 4},
        {h[11], (uint64_t)h[5] * sizeof(FBatch), 4}, {h[12], (uint64_t)h[6] * sizeof(FVert), 4}, {h[13], (uint64_t)h[7] * sizeof(FTrail), 4},
        {h[14], h[15], 1}};
    for (int i = 0; i < 7; i++)
        if (tab[i].off < 64 || tab[i].off % tab[i].align || (uint64_t)tab[i].off + tab[i].bytes > n) {
            fxp_why(why, nwhy, "table %d outside the file (offset %u)", i, tab[i].off);
            return false;
        }
    fxp_header(p, mem, n);
    for (uint32_t i = 0; i < p->ntex; i++)
        if (!p->tex[i].w || !p->tex[i].h || p->tex[i].w > 8192 || p->tex[i].h > 8192 ||
            (uint64_t)p->tex[i].off + (uint64_t)p->tex[i].w * p->tex[i].h * 4 > p->pix_bytes) {
            fxp_why(why, nwhy, "texture %u outside the pixels (%u bytes)", i, p->pix_bytes);
            return false;
        }
    for (uint32_t b = 0; b < p->nbatch; b++) {
        const FBatch *bt = &p->batch[b];
        if ((uint64_t)bt->first + bt->n > p->nvert || (bt->tex != 0xFFFF && bt->tex >= p->ntex)) {
            fxp_why(why, nwhy, "batch %u out of range (%u vertices)", b, p->nvert);
            return false;
        }
    }
    for (uint32_t f = 0; f < p->nframes; f++)
        if ((uint64_t)p->frame[f].first_batch + p->frame[f].n > p->nbatch) {
            fxp_why(why, nwhy, "frame %u out of range (%u batches)", f, p->nbatch);
            return false;
        }
    for (uint32_t e = 0; e < p->neff; e++)
        if (!p->eff[e].frames || (uint64_t)p->eff[e].first_frame + p->eff[e].frames > p->nframes) {
            fxp_why(why, nwhy, "element %u frames out of range (%u frames)", e, p->nframes);
            return false;
        }
    return true;
}

// pack 0 = fx.bin (already loaded the old way)
static void fxp_set_base(FxPacks *s, const FxPack *p0) {
    memset(s, 0, sizeof *s);
    s->pk[0] = *p0;
    s->pk[0].id0 = 0, s->pk[0].tex0 = 0;
    s->n = 1, s->ntex_all = p0->ntex, s->next_id = FXP_ID0;
}

// a parsed kind pack after the others -> false + why (table full, ids / textures past 16 bits, fx.bin past FXP_ID0)
static bool fxp_add(FxPacks *s, const FxPack *p, char *why, size_t nwhy) {
    if (s->n < 1 || s->n >= FXP_MAX) { fxp_why(why, nwhy, "too many packs (%d, max %d)", s->n, FXP_MAX); return false; }
    if (s->pk[0].neff > FXP_ID0) { fxp_why(why, nwhy, "fx.bin has %u elements, the packs' ids start at %d", s->pk[0].neff, FXP_ID0); return false; }
    if ((uint64_t)s->next_id + p->neff > 0xFFFF) { fxp_why(why, nwhy, "element ids past 16 bits (%u + %u)", s->next_id, p->neff); return false; }
    if ((uint64_t)s->ntex_all + p->ntex >= 0xFFFF) { fxp_why(why, nwhy, "textures past 16 bits (%u + %u)", s->ntex_all, p->ntex); return false; }
    FxPack *d = &s->pk[s->n++];
    *d = *p;
    d->id0 = s->next_id, d->tex0 = s->ntex_all;
    s->next_id += p->neff, s->ntex_all += p->ntex;
    return true;
}

// global id -> its pack + the element's index in it (NULL: no such element)
static const FxPack *fxp_of(const FxPacks *s, int id, uint32_t *local) {
    if (id < 0 || s->n < 1) return NULL;
    if (id < FXP_ID0) {
        if ((uint32_t)id >= s->pk[0].neff) return NULL;
        if (local) *local = (uint32_t)id;
        return &s->pk[0];
    }
    for (int i = 1; i < s->n; i++)
        if ((uint32_t)id >= s->pk[i].id0 && (uint32_t)id < s->pk[i].id0 + s->pk[i].neff) {
            if (local) *local = (uint32_t)id - s->pk[i].id0;
            return &s->pk[i];
        }
    return NULL;
}

static const FEff *fxp_eff(const FxPacks *s, int id) {
    uint32_t l;
    const FxPack *p = fxp_of(s, id, &l);
    return p ? &p->eff[l] : NULL;
}

// by name: the kind packs first (file-name order), then fx.bin. -1 = none
static int fxp_find(const FxPacks *s, const char *name) {
    if (!name || s->n < 1) return -1;
    for (int i = 1; i <= s->n; i++) {
        const FxPack *p = &s->pk[i % s->n];  // 1, 2, .., n-1, then 0
        for (uint32_t e = 0; e < p->neff; e++)
            if (!strncmp(p->eff[e].name, name, 32)) return (int)(p->id0 + e);
        if (i % s->n == 0) break;
    }
    return -1;
}

// global texture i -> its record + pixels (NULL: past every pack's textures, i.e. the GPU's white)
static const FTex *fxp_tex_at(const FxPacks *s, uint32_t i, const uint8_t **px) {
    for (int k = 0; k < s->n; k++) {
        const FxPack *p = &s->pk[k];
        if (i >= p->tex0 && i < p->tex0 + p->ntex) {
            if (px) *px = p->pix + p->tex[i - p->tex0].off;
            return &p->tex[i - p->tex0];
        }
    }
    return NULL;
}

// a batch's texture in the global list (0xFFFF = untextured / bad -> the white)
static inline uint16_t fxp_tex(const FxPack *p, uint16_t t) { return t == 0xFFFF || t >= p->ntex ? 0xFFFF : (uint16_t)(p->tex0 + t); }

static bool fxp_name_ok(const char *nm) {
    size_t n = strlen(nm), np = strlen(FXP_PREFIX);
    if (n <= np + 4 || n >= FXP_NAME || strncmp(nm, FXP_PREFIX, np) || strcmp(nm + n - 4, ".bin")) return false;
    for (size_t i = np; i < n - 4; i++)  // fx_hl_<kind>.bin: kind = [a-z0-9_] only (no fx_hl_x.bin.tmp / .pre-s<NNN> copies)
        if (!((nm[i] >= 'a' && nm[i] <= 'z') || (nm[i] >= '0' && nm[i] <= '9') || nm[i] == '_')) return false;
    return true;
}

// the kind packs in folder dir, sorted by name -> count (at most max)
static int fxp_list(const char *dir, char (*out)[FXP_NAME], int max) {
    int n = 0;
#if defined(_WIN32) && !defined(FXP_USE_DIRENT)
    char pat[1024];
    snprintf(pat, sizeof pat, "%s/" FXP_PREFIX "*.bin", dir);
    WIN32_FIND_DATAA fd;
    HANDLE h = FindFirstFileA(pat, &fd);
    if (h == INVALID_HANDLE_VALUE) return 0;
    do {
        if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && fxp_name_ok(fd.cFileName) && n < max) snprintf(out[n++], FXP_NAME, "%s", fd.cFileName);
    } while (FindNextFileA(h, &fd));
    FindClose(h);
#else
    DIR *d = opendir(dir);
    if (!d) return 0;
    struct dirent *e;
    while ((e = readdir(d)))
        if (fxp_name_ok(e->d_name) && n < max) snprintf(out[n++], FXP_NAME, "%s", e->d_name);
    closedir(d);
#endif
    for (int i = 1; i < n; i++)  // insertion sort (a handful of names)
        for (int j = i; j > 0 && strcmp(out[j - 1], out[j]) > 0; j--) {
            char t[FXP_NAME];
            memcpy(t, out[j], FXP_NAME), memcpy(out[j], out[j - 1], FXP_NAME), memcpy(out[j - 1], t, FXP_NAME);
        }
    return n;
}

// the folder of a file path (fx.bin's) -> out ("." when it has none)
static void fxp_dir_of(const char *path, char *out, size_t nout) {
    const char *a = strrchr(path, '/'), *b = strrchr(path, '\\');
    const char *s = a > b ? a : b;
    if (!s) { snprintf(out, nout, "."); return; }
    snprintf(out, nout, "%.*s", (int)(s - path), path);
}

#endif
