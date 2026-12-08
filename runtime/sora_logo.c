// Sora in TotK (Tears of the Keyblade), s324 logo: the host side of runtime/sora_logo.h (what it is, the switch, the file).
// sora_logo_init reads the baked texture once at start; sora_logo_build makes a layout archive with it (unpack with the
// archive's own dictionary from Pack/ZsDic.pack.zs, copy the texture in, pack again with the same dictionary), which
// runtime/romfs.c sora_logo_overlay serves in place of the archive, like the camera pack (camera_speed.c cam_pack_build).
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <zstd.h>

#include "cfg.h"
#include "host.h"
#include "sora_logo.h"

#define MAX_RAW (128u << 20)   // Common unpacked: 44 MB (TotK 1.4.3)
#define LEVEL 3                // the packed archive: ~0.3 s for Common (s324); the game unpacks any level

static uint8_t *logo_tex;      // SORA_LOGO_SIZE bytes, or NULL (off)

int sora_logo_init(const char *index_dir) {
    if (!sora_logo_want(cfg_get("TOTK_SORA_LOGO"))) {
        rt_log("logo: Tears of the Keyblade title logo off (TOTK_SORA_LOGO=1 for it)");
        return 0;
    }
    char path[2200];
    const char *set = cfg_get("TOTK_SORA_LOGO_TEX");
    if (set && *set) snprintf(path, sizeof path, "%s", set);
    else if (snprintf(path, sizeof path, "%s/%s", index_dir && *index_dir ? index_dir : ".", SORA_LOGO_FILE) >= (int)sizeof path) {
        rt_log("logo: the logo file's path is too long; TotK's title logo stays");
        return 0;
    }
    FILE *f = fopen(path, "rb");
    if (!f) {
        rt_log("logo: no %s (the setup's logo step makes it); TotK's title logo stays", path);
        return 0;
    }
    uint8_t *t = malloc(SORA_LOGO_SIZE + 1);
    size_t got = t ? fread(t, 1, SORA_LOGO_SIZE + 1, f) : 0;
    fclose(f);
    if (got != SORA_LOGO_SIZE) {
        rt_log("logo: %s is %zu bytes, not %u (run the setup again); TotK's title logo stays", path, got, SORA_LOGO_SIZE);
        free(t);
        return 0;
    }
    free(logo_tex);
    logo_tex = t;
    rt_log("logo: Tears of the Keyblade title logo from %s (TOTK_SORA_LOGO=0 for TotK's)", path);
    return 1;
}

// The dictionary of Pack/ZsDic.pack.zs (a SARC packed without one) whose id is `id`: its bytes in dics. 0 when none.
static int dict_of(const uint8_t *dics, size_t dn, unsigned id, size_t *at, size_t *size) {
    static const char *const names[] = {"zs.zsdic", "pack.zsdic", "bcett.byml.zsdic"};
    for (int i = 0; i < 3; i++) {
        size_t s, e;
        if (!sora_logo_sarc_find(dics, dn, names[i], &s, &e)) continue;
        if (ZSTD_getDictID_fromDict(dics + s, e - s) == id) {
            *at = s, *size = e - s;
            return 1;
        }
    }
    return 0;
}

int sora_logo_build(const char *rel, const void *in, size_t n, const void *zsdic, size_t zsdic_n, void **out, size_t *out_n) {
    *out = NULL;
    if (!logo_tex) return 0;
    clock_t t0 = clock();
    int ok = 0;
    uint8_t *dics = NULL, *raw = NULL;
    ZSTD_DDict *dd = NULL;
    ZSTD_CDict *cd = NULL;
    ZSTD_DCtx *dctx = NULL;
    ZSTD_CCtx *cctx = NULL;
    void *z = NULL;
    unsigned long long dn = ZSTD_getFrameContentSize(zsdic, zsdic_n);
    unsigned long long rn = ZSTD_getFrameContentSize(in, n);
    unsigned id = ZSTD_getDictID_fromFrame(in, n);
    size_t dic_at = 0, dic_n = 0;
    if (dn == ZSTD_CONTENTSIZE_UNKNOWN || dn == ZSTD_CONTENTSIZE_ERROR || dn > MAX_RAW || !(dics = malloc((size_t)dn)) ||
        ZSTD_decompress(dics, (size_t)dn, zsdic, zsdic_n) != dn || (id && !dict_of(dics, (size_t)dn, id, &dic_at, &dic_n))) {
        rt_log("logo: %s: its dictionary (id %u) is not in Pack/ZsDic.pack.zs; TotK's title logo stays", rel, id);
        goto done;
    }
    if (rn == ZSTD_CONTENTSIZE_UNKNOWN || rn == ZSTD_CONTENTSIZE_ERROR || rn > MAX_RAW || !(raw = malloc((size_t)rn)) ||
        !(dctx = ZSTD_createDCtx()) || (id && !(dd = ZSTD_createDDict(dics + dic_at, dic_n)))) {
        rt_log("logo: %s is not a zstd frame with a size; TotK's title logo stays", rel);
        goto done;
    }
    size_t got = dd ? ZSTD_decompress_usingDDict(dctx, raw, (size_t)rn, in, n, dd)
                    : ZSTD_decompressDCtx(dctx, raw, (size_t)rn, in, n);
    if (ZSTD_isError(got) || got != rn) {
        rt_log("logo: %s does not unpack; TotK's title logo stays", rel);
        goto done;
    }
    int r = sora_logo_patch(raw, (size_t)rn, logo_tex);
    if (r <= 0) {
        rt_log(r ? "logo: %s has " SORA_LOGO_TEX " in another size or format (another game version or a mod's): its own "
                   "stays" : "logo: %s has no " SORA_LOGO_TEX "; it stays as it is", rel);
        goto done;
    }
    size_t cap = ZSTD_compressBound((size_t)rn), zn = 0;
    if (id) cd = ZSTD_createCDict(dics + dic_at, dic_n, LEVEL);
    if ((!id || cd) && (cctx = ZSTD_createCCtx()) && (z = malloc(cap)))
        zn = cd ? ZSTD_compress_usingCDict(cctx, z, cap, raw, (size_t)rn, cd) : ZSTD_compressCCtx(cctx, z, cap, raw, (size_t)rn, LEVEL);
    if (!z || ZSTD_isError(zn) || !zn) {
        rt_log("logo: %s: packing failed; TotK's title logo stays", rel);
        goto done;
    }
    *out = z, *out_n = zn, z = NULL, ok = 1;
    rt_log("logo: %s with the Tears of the Keyblade logo (%llu bytes unpacked, %zu packed, %.0f ms)", rel, rn, zn,
           (double)(clock() - t0) * 1000.0 / CLOCKS_PER_SEC);
done:
    free(z);
    ZSTD_freeCCtx(cctx);
    ZSTD_freeCDict(cd);
    ZSTD_freeDCtx(dctx);
    ZSTD_freeDDict(dd);
    free(raw);
    free(dics);
    return ok;
}
