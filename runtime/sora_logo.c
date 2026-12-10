// Sora in TotK (Tears of the Keyblade), s324 logo: the host side of runtime/sora_logo.h (what it is, the switch, the file).
// sora_logo_init reads the baked textures once at start (the title logo; s324 loadlogo: the loading screen's mask +
// outline, sub-switch TOTK_SORA_LOGO_LOAD); sora_logo_build makes a layout archive with them (unpack with the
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

static uint8_t *logo_tex[SORA_LOGO_PARTS];   // each part's bytes (sora_logo_parts[i].size), or NULL (off / not made)

// One part's file (path) -> its bytes, or NULL (logged: what stays TotK's)
static uint8_t *read_part(int part, const char *path, const char *stays) {
    const sora_logo_part *p = &sora_logo_parts[part];
    FILE *f = fopen(path, "rb");
    if (!f) {
        rt_log("logo: no %s (the setup's logo step makes it); %s", path, stays);
        return NULL;
    }
    uint8_t *t = malloc((size_t)p->size + 1);
    size_t got = t ? fread(t, 1, (size_t)p->size + 1, f) : 0;
    fclose(f);
    if (got != p->size) {
        rt_log("logo: %s is %zu bytes, not %u (run the setup again); %s", path, got, p->size, stays);
        free(t);
        return NULL;
    }
    return t;
}

int sora_logo_init(const char *index_dir) {
    if (!sora_logo_want(cfg_get("TOTK_SORA_LOGO"))) {
        rt_log("logo: Tears of the Keyblade title logo off (TOTK_SORA_LOGO=1 for it)");
        return 0;
    }
    const char *dir = index_dir && *index_dir ? index_dir : ".";
    char path[2200];
    const char *set = cfg_get("TOTK_SORA_LOGO_TEX");
    int any = 0;
    if (set && *set) snprintf(path, sizeof path, "%s", set);
    else if (snprintf(path, sizeof path, "%s/%s", dir, SORA_LOGO_FILE) >= (int)sizeof path) {
        rt_log("logo: the logo file's path is too long; TotK's title logo stays");
        return 0;
    }
    uint8_t *t = read_part(SORA_LOGO_TITLE, path, "TotK's title logo stays");
    free(logo_tex[SORA_LOGO_TITLE]);
    logo_tex[SORA_LOGO_TITLE] = t;
    if (t) {
        rt_log("logo: Tears of the Keyblade title logo from %s (TOTK_SORA_LOGO=0 for TotK's)", path);
        any = 1;
    }
    // (s324 loadlogo) the loading screen's: mask + outline together, or neither
    for (int i = SORA_LOGO_LOAD_MASK; i <= SORA_LOGO_LOAD_OUTLINE; i++) free(logo_tex[i]), logo_tex[i] = NULL;
    if (!sora_logo_load_want(cfg_get("TOTK_SORA_LOGO_LOAD"))) {
        rt_log("logo: Tears of the Keyblade loading-screen logo off (TOTK_SORA_LOGO_LOAD=1 for it)");
        return any;
    }
    uint8_t *ld[2] = {NULL, NULL};
    for (int i = 0; i < 2; i++) {
        if (snprintf(path, sizeof path, "%s/%s", dir, sora_logo_parts[SORA_LOGO_LOAD_MASK + i].file) >= (int)sizeof path) {
            rt_log("logo: the loading logo's path is too long; TotK's loading-screen logo stays");
            break;
        }
        if (!(ld[i] = read_part(SORA_LOGO_LOAD_MASK + i, path, "TotK's loading-screen logo stays"))) break;
    }
    if (ld[0] && ld[1]) {
        logo_tex[SORA_LOGO_LOAD_MASK] = ld[0], logo_tex[SORA_LOGO_LOAD_OUTLINE] = ld[1];
        rt_log("logo: Tears of the Keyblade loading-screen logo from %s/%s + %s (TOTK_SORA_LOGO_LOAD=0 for TotK's)", dir,
               SORA_LOGO_LOAD_MASK_FILE, SORA_LOGO_LOAD_OUTLINE_FILE);
        any = 1;
    } else {
        free(ld[0]), free(ld[1]);
    }
    return any;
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
    int want = 0;
    for (int i = 0; i < SORA_LOGO_PARTS; i++) want |= logo_tex[i] != NULL;
    if (!want) return 0;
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
    int title = 0, load = 0;
    if (logo_tex[SORA_LOGO_TITLE]) {
        int r = sora_logo_patch_part(raw, (size_t)rn, SORA_LOGO_TITLE, logo_tex[SORA_LOGO_TITLE]);
        if (r <= 0)
            rt_log(r ? "logo: %s has " SORA_LOGO_TEX " in another size or format (another game version or a mod's): its own "
                       "stays" : "logo: %s has no " SORA_LOGO_TEX "; it stays as it is", rel);
        title = r > 0;
    }
    if (logo_tex[SORA_LOGO_LOAD_MASK]) {   // (s324 loadlogo) mask + outline together, or neither
        int r = sora_logo_patch_load(raw, (size_t)rn, logo_tex[SORA_LOGO_LOAD_MASK], logo_tex[SORA_LOGO_LOAD_OUTLINE]);
        if (r <= 0)
            rt_log(r ? "logo: %s has " SORA_LOGO_LOAD_MASK_TEX " or " SORA_LOGO_LOAD_OUTLINE_TEX " in another size or format "
                       "(another game version or a mod's): its own loading-screen logo stays"
                     : "logo: %s has no " SORA_LOGO_LOAD_MASK_TEX " + " SORA_LOGO_LOAD_OUTLINE_TEX "; its loading-screen "
                       "logo stays as it is", rel);
        load = r > 0;
    }
    if (!title && !load) goto done;
    const char *parts = title && load ? "title + loading screen" : title ? "title" : "loading screen";
    size_t cap = ZSTD_compressBound((size_t)rn), zn = 0;
    if (id) cd = ZSTD_createCDict(dics + dic_at, dic_n, LEVEL);
    if ((!id || cd) && (cctx = ZSTD_createCCtx()) && (z = malloc(cap)))
        zn = cd ? ZSTD_compress_usingCDict(cctx, z, cap, raw, (size_t)rn, cd) : ZSTD_compressCCtx(cctx, z, cap, raw, (size_t)rn, LEVEL);
    if (!z || ZSTD_isError(zn) || !zn) {
        rt_log("logo: %s: packing failed; TotK's title logo stays", rel);
        goto done;
    }
    *out = z, *out_n = zn, z = NULL, ok = 1;
    rt_log("logo: %s with the Tears of the Keyblade logo (%s; %llu bytes unpacked, %zu packed, %.0f ms)", rel, parts, rn, zn,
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
