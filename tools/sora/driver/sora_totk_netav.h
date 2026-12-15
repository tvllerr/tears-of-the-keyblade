// Sora in TotK (Tears of the Keyblade), co-op stages 1 + 2 (s324 tcoop01 / tcoop02): the friend's Sora. Legend of Kairi's
// runtime/sora_net_avatar.h (Sora in BotW, D:/SoraBotW/src/sw-a41) BY COPY with the same names:
//   stage 1 (tcoop01) one draw actor per friend slot and body, loaded from the local bake pair with k + 1 "/./" put before the
//          file name (the exe's sora_draw_actor_load dedupes by path string: Tears' runtime/sora_draw_win.c, the same rule as
//          LoK's), drawn with sora_draw_actor_pose at his sampled feet / yaw / slot / clock (sora_net_peer.h peer_sample, 120 ms
//          behind); his Keyblades (sora_draw_actor_blade) and weapon shown / hidden; hidden past 150 m (3D), on NF_LOADING, in
//          our pause / load / Game Over (g_av_local_ok); his motion sounds (sora_sfx_motion over his clock); his name plate
//          (LoK sora_net_plate.h plate_quads, KH2's sys font) through the exe's sora_hud_label_slot; his swing ribbon (LoK
//          sora_net_ribbon.h, pure) on the exe's ribbons 2 + 2k; his sound events (kind 1) at his feet.
//   stage 2 (tcoop02, plan rows F1 / F2 / E1 / D4):
//          - his Drive Form body (SNAP body 1..6 = Valor .. Anti: <forms>/<form>_model / _pose.bin, Final's _s91 pose as
//            sora_totk_form.h fm_load) and Mickey's (body 8: <forms>/mickey_model / _pose.bin), each with its own motion table
//            (FM.mots / MK.mots when this game loaded them, else read once here); LoK AV_RESERVE: 4 draw actors stay free
//            (a refused body = base Sora drawn); a form's own swing SEs (slot + 10000 x body with sfx.bin's formse_v1, Limit's
//            K4xx raw; Mickey's 80000 + slot with mkse_v1, else silent), LoK av_sfx_slot.
//          - his outfit (LoK mp4 avatar_outfit_actor: <outfits>/<o>_<body>_model.bin with his body's pose, the "/./" path, 3
//            refusals = given up, retried after 10 s); Mickey none.
//          - his bone pose (LoK s170 av_bone_draw): the SNAP's 24 Link joints on his body's rig (Sora's, Mickey's), LoK's
//            retarget (sora_retarget_core.h rgc_retarget, the mimic's own), the Keyblade hidden as the local puppet; no
//            block / no rig = his idle / fall as stage 1.
//          - his fx events (kind 0: the fx.bin id his game's sora_fx_find gave, played here by the exe's sora_fx_spawn_id,
//            s324 tcoop02 exe; anchored to his Sora / Donald / Goofy as drawn here) and their moves / kill / fade (LoK Task 8:
//            fxtrack, NET_INTERP_MS behind); at most NET_RFX_MAX copies live (sora_net.h net_rfx_room).
//          - his ribbon per body (the forms' own hit bakes + windows: sora_totk_ribbon.h rb_window, Anti none) with each
//            Keyblade's own look (sora_totk_kbribbon.h kr_trail of the SNAP's kb ids), on 8 exe ribbons (s324 tcoop02 exe):
//            friend k on 2 + 2k / 3 + 2k, so friends 2 + 3 get ribbons too; the party's give way (LoK av_ribbon_busy).
//          - his sounds with LoK's listener (sora_totk_sfx.c g_tnet_sfx_listener: pan by the camera, 1 / d past 2 m).
//   (s337 tskate) his skate rider (LoK s172 netskate, NF_SKATE): his own copy of the rider actor (sora_totk_skate.h's file pair with
//          the slot's "/./") plays the SNAP's board slot / clock; no rider actor here / LoK "netskate 0" = his idle pose (bone, no block).
//   left   netgear / shots (stage 6), Melty's notes (stage 8), Roxas (body 7: not in Tears =
//          base Sora), his water ghost NF_GHOST when TOTK_SORA_NET_GHOSTFADE=0 (default 1 since s324 tcoop03: LoK).
// Included by sora_totk_net.h (after sora_net.h and net_fill).
#pragma once

#include "sora_net_ribbon.h"  // (LoK mp2-rib: the remote swing ribbon core, pure)
#include "sora_net_act.h"     // (LoK s209: which slots are attacks: the [tnet] swing-seen line)

#define AV_BODIES 9          // 0 Sora, 1..6 Valor..Anti, 7 Roxas, 8 Mickey (net_fill)
#define AV_RESERVE 4         // draw actors a remote FORM body must leave free (base Sora's copy may take any free one)
#define AV_OBODIES 7         // (mp4) bodies that have outfits: 0 Sora, 1..6 the forms (Roxas 7 / Mickey 8 never)
#define AV_LOOP_SIDE_CM 200  // loopback: the copy stands 2 m to Sora's right
#define AV_FAR_CM 15000      // farther than 150 m from the local Link: not drawn
#define AV_PLATE_CM 180      // the name plate's anchor (its bottom) over his feet
#define AV_MAXMOT 160        // a body's motion table read here (FM_MAXMOT 128, Mickey's 160)

static bool g_av_local_ok;  // (tnet_frame, each update before avatar_tick)
// (LoK slice 3) avatar_tick's verdict for the remote party: his Sora is drawn this update, fully opaque, in range; the party
// shares his loopback side shift (x / z, metres)
static bool g_av_party_ok[NET_MAX_PEERS];
static float g_av_shift[NET_MAX_PEERS][2];

__declspec(dllimport) void sora_draw_actor_off(int id);
__declspec(dllimport) void sora_draw_actor_ghost(int id, float alpha);
__declspec(dllimport) void sora_draw_actor_blade(int id, int chain, int alt);
int sora_sfx_play_at_net(int id, float gain, const float pos[3]);   // (sora_totk_sfx.c = LoK's sora_sfx.c)

static struct {
    bool tried, ok, dead;
    int (*cap)(void);
    int (*bones)(int);
    bool (*slot_pose)(int, int, float, float *);   // (LoK s170: no bone pose without them)
    void (*world)(int, const float *, const float *, float, float);
    int (*spawn_id)(int, const float *, float, float);   // (s324 tcoop02 exe: his fx by id; NULL = not played, counted)
    int formse, mkse;        // sfx.bin markers (< 0 = not there / not asked yet)
    unsigned fx_skipped, fx_played, fx_moved;
    char forms[400];
} AV = {.formse = -2, .mkse = -2};
// one remote player's avatar state (LoK AVS + the [tnet] line's)
static struct {
    bool dead, dead_logged, shown, plate_shown, is_far;
    int actor[AV_BODIES];   // 0 = not tried, > 0 = loaded, -1 = failed
    int cur;                // actor posed last frame (0 = none; ids are > 0, Sora's own is 0)
    int w, kb0, kb1;        // weapon shown / blades last set on cur (-1 = unset)
    float gh;
    int trig_slot; float trig_prev;
    int outfit, oact;       // (mp4) the outfit his SNAP says / the outfit actor drawn (0 = his normal body)
    int oid[OF_N][AV_OBODIES];  // outfit actor of (outfit, body 0..6): 0 untried, > 0 loaded, -1 given up
    int ofails[OF_N][AV_OBODIES];
    uint64_t ofail_at[OF_N][AV_OBODIES];
    int last_slot, last_body;   // (tnet) his slot / body drawn last ([tnet] line), -1 none
    unsigned swings, bones_drawn, bones_fb;   // (tnet) his slot turned into an attack while shown; bone poses drawn / fallen back
    int skact, skfails; uint64_t skfail_at;   // (s337 tskate, LoK s172) his skate rider actor: 0 untried, > 0 loaded, -1 given up
} AVS[NET_MAX_PEERS] = {[0 ... NET_MAX_PEERS - 1] = {.last_body = -1}};
_Static_assert(OF_N == NET_OUTFITS, "mp4: sora_totk_outfit.h OF_N must match the wire's NET_OUTFITS");
// (s324 tcoop02) a body's motion table when this game did not load it itself (Drive / Mickey off here): read once
static struct { Mot *t; int n; bool tried; } AVM[AV_BODIES];

static bool av_init(void) {
    if (AV.tried) return AV.ok;
    AV.tried = true;
    HMODULE exe = GetModuleHandleA(NULL);
    AV.cap = (int (*)(void))(void *)GetProcAddress(exe, "sora_draw_actor_capacity");
    AV.bones = (int (*)(int))(void *)GetProcAddress(exe, "sora_draw_actor_bone_count");
    AV.slot_pose = (bool (*)(int, int, float, float *))(void *)GetProcAddress(exe, "sora_draw_actor_slot_pose");
    AV.world = (void (*)(int, const float *, const float *, float, float))(void *)GetProcAddress(exe, "sora_draw_actor_world");
    const char *e = sora_totk_cfg("TOTK_SORA_FORMS_DIR");
    snprintf(AV.forms, sizeof AV.forms, "%s", e && *e ? e : FM_FORMS_DEF);
    AV.ok = true;   // (Tears: the draw calls are this driver's own imports from totk.dll.a: they are there)
    LOG("[net] avatar: draw exports found (Tears: totk.dll.a); capacity %d, bone pose %s; form / Mickey bodies from %s", AV.cap ? AV.cap() : 0,
        AV.slot_pose && AV.world && AV.bones ? "yes" : "NO (idle / fall)", AV.forms);
    return AV.ok;
}

// p with `dots` x "/./" before its file name (the separator p uses), into out (LoK av_dot_pathn: slot k uses k + 1)
static void av_dot_pathn(const char *p, char *out, size_t n, int dots) {
    const char *s = strrchr(p, '/'), *b = strrchr(p, '\\');
    if (b > s) s = b;
    char sep = s ? *s : '/', mid[16] = {0};
    for (int i = 0; i < dots && i < 6; i++) mid[2 * i] = '.', mid[2 * i + 1] = sep;
    if (!s) snprintf(out, n, "%s%s", mid, p);
    else snprintf(out, n, "%.*s%c%s%s", (int)(s - p), p, sep, mid, s + 1);
}
static int av_used(void) {
    int cap = AV.cap ? AV.cap() : 0, n = 0;
    for (int i = 0; i < cap && AV.bones && AV.bones(i) > 0; i++) n++;
    return n;
}
static bool av_file(const char *p) { DWORD a = GetFileAttributesA(p); return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY); }
// (s324 tcoop02) body b's bake files: 1..6 the forms (sora_totk_form.h fm_load: Final's _s91 motion / pose when present), 8 Mickey
// (sora_totk_mickey.h). false = no such body in Tears (7 Roxas)
static bool av_body_files(int body, char *mp, char *pp, char *tp, size_t n) {
    if (body >= 1 && body <= FM_NB) {
        int f = body - 1;
        const char *v = f == FORM_FINAL ? "_s91" : "";
        snprintf(mp, n, "%s/%s_model.bin", AV.forms, FM_FORMS[f].file);
        snprintf(pp, n, "%s/%s_pose%s.bin", AV.forms, FM_FORMS[f].file, v);
        snprintf(tp, n, "%s/%s_motion%s.bin", AV.forms, FM_FORMS[f].file, v);
        if (*v && !av_file(pp)) snprintf(pp, n, "%s/%s_pose.bin", AV.forms, FM_FORMS[f].file);
        if (*v && !av_file(tp)) snprintf(tp, n, "%s/%s_motion.bin", AV.forms, FM_FORMS[f].file);
        return true;
    }
    if (body == 8) {
        snprintf(mp, n, "%s/mickey_model.bin", AV.forms), snprintf(pp, n, "%s/mickey_pose.bin", AV.forms);
        snprintf(tp, n, "%s/mickey_motion.bin", AV.forms);
        return true;
    }
    return false;
}
static const char *av_body_name(int body) {
    return body == 0 ? "Sora" : body >= 1 && body <= FM_NB ? FM_FORMS[body - 1].name : body == 8 ? "Mickey" : body == 7 ? "Roxas" : "?";
}

// (s337 tskate, LoK s172 avatar_skate_actor) slot k's skate rider actor (Sora's; Tears has no Roxas): the local rider's file pair
// (sora_totk_skate.h skt_actor) with the slot's "/./"; 0 = not now (retried after 10 s), -1 = given up after 3 refusals
static int avatar_skate_actor(int k) {
    if (k < 0 || k >= NET_MAX_PEERS || !av_init() || !AV.cap) return 0;
    int *id = &AVS[k].skact;
    if (*id) return *id;
    uint64_t now = GetTickCount64();
    if (AVS[k].skfail_at && now - AVS[k].skfail_at < 10000) return 0;
    int cap = AV.cap(), used = av_used();
    if (cap - used <= AV_RESERVE) {
        AVS[k].skfail_at = now;
        if (++AVS[k].skfails >= 3) *id = -1;
        LOG("[net] slot %d Sora's skate rider: %d of %d draw actors in use, idle pose instead%s", k + 1, used, cap, *id < 0 ? " (given up)" : "");
        return *id;
    }
    char f[700], mp[720], pp[720];
    snprintf(f, sizeof f, "%s/skate_sora_model.bin", SKATE.forms[0] ? SKATE.forms : AV.forms), av_dot_pathn(f, mp, sizeof mp, k + 1);
    snprintf(f, sizeof f, "%s/skate_sora_pose.bin", SKATE.forms[0] ? SKATE.forms : AV.forms), av_dot_pathn(f, pp, sizeof pp, k + 1);
    int got = sora_draw_actor_load(mp, pp);
    if (got > 0) {
        *id = got;
        LOG("[net] slot %d Sora's skate rider loaded: actor %d (%s)", k + 1, got, mp);
    } else {
        AVS[k].skfail_at = now;
        if (++AVS[k].skfails >= 3) *id = -1;
        LOG("[net] slot %d Sora's skate rider: load failed (%s), idle pose instead%s", k + 1, mp, *id < 0 ? " (given up)" : "");
    }
    return *id > 0 ? *id : *id;
}

// slot k's remote draw actor for body <body> (LoK avatar_actor_for_body; lazy load, cached for the session); -1 = failed / refused
static int avatar_actor_for_body(int k, int body) {
    if (k < 0 || k >= NET_MAX_PEERS || body < 0 || body >= AV_BODIES || !av_init()) return -1;
    if (AVS[k].actor[body]) return AVS[k].actor[body];
    char mp[600], pp[600], tp[600], dm[700], dp[700];
    if (body == 0) {
        const char *m = sora_totk_cfg("TOTK_SORA_MODEL"), *q = sora_totk_cfg("TOTK_SORA_POSE");   // (the exe's actor 0 pair)
        snprintf(mp, sizeof mp, "%s", m && *m ? m : "D:/SoraBotW/data/sora_model.bin");
        snprintf(pp, sizeof pp, "%s", q && *q ? q : "D:/SoraBotW/data/sora_pose.bin");
    } else {
        if (!av_body_files(body, mp, pp, tp, sizeof mp)) {
            AVS[k].actor[body] = -1;
            LOG("[net] slot %d body %d (%s): not in Tears, base Sora drawn instead", k + 1, body, av_body_name(body));
            return -1;
        }
        int cap = AV.cap ? AV.cap() : 0;
        if (cap && cap - av_used() <= AV_RESERVE) {
            AVS[k].actor[body] = -1;
            LOG("[net] slot %d body %d (%s): %d of %d draw actors in use, base Sora drawn instead", k + 1, body, av_body_name(body), av_used(), cap);
            return -1;
        }
        if (!av_file(mp) || !av_file(pp)) {
            AVS[k].actor[body] = -1;
            LOG("[net] slot %d body %d (%s): its bake is not installed here (%s), base Sora drawn instead", k + 1, body, av_body_name(body),
                av_file(mp) ? pp : mp);
            return -1;
        }
    }
    av_dot_pathn(mp, dm, sizeof dm, k + 1), av_dot_pathn(pp, dp, sizeof dp, k + 1);
    uint64_t t = GetTickCount64();
    int id = sora_draw_actor_load(dm, dp);
    AVS[k].actor[body] = id > 0 ? id : -1;
    if (id > 0) LOG("[net] slot %d body %d loaded (%llu ms): actor %d (%s)", k + 1, body, (unsigned long long)(GetTickCount64() - t), id, dm);
    else LOG("[net] slot %d body %d: load failed (%s)%s", k + 1, body, dm, body ? ", base Sora drawn instead" : "");
    return AVS[k].actor[body];
}

// (mp4) slot k's outfit actor <o> (1..7) for body <body> (0..6): sora_totk_outfit.h ofx_get's file pair with the slot's "/./"
// spelling (never the local player's outfit actor, never another slot's). 0 = draw his normal body: no file, no free actor
// (g_of_reserve / AV_RESERVE stay free), load failed (retried after 10 s, 3 fails = given up).
static int avatar_outfit_actor(int k, int o, int body) {
    if (o <= 0 || o >= OF_N || body < 0 || body >= AV_OBODIES || !av_init() || !AV.cap) return 0;
    int *id = &AVS[k].oid[o][body];
    if (*id) return *id > 0 ? *id : 0;
    uint64_t now = GetTickCount64();
    if (AVS[k].ofail_at[o][body] && now - AVS[k].ofail_at[o][body] < 10000) return 0;
    int bi = body ? body - 1 : OF_BASE, cap = AV.cap(), used = av_used(), res = g_of_reserve > AV_RESERVE ? g_of_reserve : AV_RESERVE;
    if (cap < OF_MIN_CAP) { *id = -1; return 0; }
    char mp[700], pp[700], dm[760], dp[760];
    const char *e = sora_totk_cfg("TOTK_SORA_OUTFITS_DIR");
    snprintf(mp, sizeof mp, "%s/%s_%s_model.bin", OF.dir[0] ? OF.dir : e && *e ? e : OF_DIR_DEF, OF_FILE[o], OF_BODYNAME[bi]);
    if (!av_file(mp)) {
        *id = -1;
        LOG("[net] slot %d outfit %s body %d: %s missing, his normal body is drawn", k + 1, OF_NAME[o], body, mp);
        return 0;
    }
    if (cap - used <= res) {
        AVS[k].ofail_at[o][body] = now;
        int nf = ++AVS[k].ofails[o][body];   // (LoK mp4 review: 3 refusals = given up for the session)
        if (nf >= 3) *id = -1;
        if (nf == 1 || nf >= 3)
            LOG("[net] slot %d outfit %s body %d: %d of %d draw actors in use (%d must stay free), his normal body is drawn%s", k + 1, OF_NAME[o], body,
                used, cap, res, nf >= 3 ? " (given up for this session)" : "");
        return 0;
    }
    if (bi == OF_BASE) ofx_pose_path(bi, pp, sizeof pp);
    else {   // (ofx_pose_path reads FM.dir, empty with Drive off here: the forms dir of av_init)
        const char *v = bi == FORM_FINAL ? "_s91" : "";
        snprintf(pp, sizeof pp, "%s/%s_pose%s.bin", AV.forms, FM_FORMS[bi].file, v);
        if (*v && !av_file(pp)) snprintf(pp, sizeof pp, "%s/%s_pose.bin", AV.forms, FM_FORMS[bi].file);
    }
    av_dot_pathn(mp, dm, sizeof dm, k + 1), av_dot_pathn(pp, dp, sizeof dp, k + 1);
    uint64_t t = GetTickCount64();
    int a = sora_draw_actor_load(dm, dp);
    if (a <= 0) {
        AVS[k].ofail_at[o][body] = now;
        if (++AVS[k].ofails[o][body] >= 3) *id = -1;
        LOG("[net] slot %d outfit %s body %d: load failed (%s), his normal body is drawn", k + 1, OF_NAME[o], body, dm);
        return 0;
    }
    *id = a;
    LOG("[net] slot %d outfit %s body %d loaded (%llu ms): actor %d", k + 1, OF_NAME[o], body, (unsigned long long)(GetTickCount64() - t), a);
    return a;
}

// (s324 tcoop02) body b's motion table: this game's own (FM.mots / MK.mots) when loaded, else read once from its bake
static const Mot *av_body_table(int body, int *n) {
    *n = 0;
    if (body >= 1 && body <= FM_NB && FM.nmots[body - 1] > 0) return *n = FM.nmots[body - 1], FM.mots[body - 1];
    if (body == 8 && MK.nmots > 0) return *n = MK.nmots, MK.mots;
    if (body <= 0 || body >= AV_BODIES) return NULL;
    if (!AVM[body].tried) {
        AVM[body].tried = true;
        char mp[600], pp[600], tp[600];
        if (av_body_files(body, mp, pp, tp, sizeof mp) && (AVM[body].t = malloc(sizeof(Mot) * AV_MAXMOT)) != NULL) {
            AVM[body].n = av_file(tp) ? mot_file_load(tp, AVM[body].t, AV_MAXMOT) : 0;
            LOG("[net] body %d (%s): its own motion table %d slots (%s)", body, av_body_name(body), AVM[body].n, tp);
        }
    }
    return *n = AVM[body].n, AVM[body].t;
}
// the remote body's motion of mset slot <slot>: its form table first, then base Sora's (Mickey / Roxas never fall back);
// Tears' rule: the draw actor's pose bake must have the slot (mot_var)
static const Mot *av_mot(int body, int id, int slot) {
    const Mot *m = NULL;
    int n = 0;
    const Mot *t = body > 0 && body < AV_BODIES ? av_body_table(body, &n) : NULL;
    if (t && n > 0) m = mot_find(t, n, slot);
    if (!m && body != 7 && body != 8) m = mot_find(g_mots, g_nmots, slot);
    return m && sora_draw_actor_slot_frames(id, slot) > 0 ? m : NULL;
}
static const Mot *av_mot_id(int body, int id, int mot) {   // (mot_of's variant order, per body)
    static const int var[] = {3, 2, 0, 1};
    for (int i = 0; i < 4; i++) {
        const Mot *m = av_mot(body, id, mot * 4 + var[i]);
        if (m) return m;
    }
    return NULL;
}

// sfx_slot() for the remote's body (LoK av_sfx_slot): -1 = his motion sounds are off
static int av_sfx_slot(int body, int slot) {
    if (body <= 0 || body >= AV_BODIES) return slot;
    if (AV.formse < 0) AV.formse = sora_sfx_id("formse_v1") >= 0 ? 1 : -1;   // (sfx.bin loads on a worker: asked until it answers)
    if (AV.mkse < 0) AV.mkse = sora_sfx_id("mkse_v1") >= 0 ? 1 : -1;
    if (body == 8) return AV.mkse > 0 ? slot + 80000 : -1;   // (Tears mk_sfx_slot: no pack = silent)
    if (body == 7) return -1;
    if (body - 1 == FORM_LIMIT && slot >= 844) return slot;   // (Limit's own K4xx rows stay raw)
    return AV.formse > 0 ? slot + 10000 * body : slot;
}

// ---- the name plate (LoK Task 7 / mp4): sora_hud_label_slot by GetProcAddress (an exe without it = no plate, logged once)
#include "sora_net_plate.h"
#ifndef SORA_TOTK_NO_CAMP
typedef void (*AvLabelSlot)(int, const float *, const TcQuad *, int);
static struct {
    bool tried, font_tried, font_ok;
    AvLabelSlot label_slot;
    uint8_t *buf;
    CampSeq seq;
    SoraHudQuad q[PLATE_MAX];
    TcQuad tq[PLATE_MAX];
} AVPL;
// the KH2 sys font table: the camp's own copy when it loaded, else ours (the mickey choice's way, mkc_seq)
static const CampSeq *avpl_seq(void) {
    if (TC.ok) return &TC.seq;
    if (!AVPL.font_tried) {
        AVPL.font_tried = true;
        const char *e = sora_totk_cfg("TOTK_SORA_CAMPSEQ");
        char path[400];
        snprintf(path, sizeof path, "%s", e && *e ? e : "D:/SoraBotW/data/hud/camp_seq.bin");
        FILE *f = fopen(path, "rb");
        if (f) {
            fseek(f, 0, SEEK_END);
            long n = ftell(f);
            fseek(f, 0, SEEK_SET);
            AVPL.buf = n > 0 ? malloc((size_t)n) : NULL;
            AVPL.font_ok = AVPL.buf && fread(AVPL.buf, 1, (size_t)n, f) == (size_t)n && cs_load(&AVPL.seq, AVPL.buf, (size_t)n);
            fclose(f);
        }
        if (!AVPL.font_ok) free(AVPL.buf), AVPL.buf = NULL;
        LOG("[net] name plate font: %s %s", path, AVPL.font_ok ? "loaded" : "MISSING / bad (no plate)");
    }
    return AVPL.font_ok ? &AVPL.seq : NULL;
}
static void avatar_plate_off(int k) {
    if (!AVS[k].plate_shown) return;
    if (AVPL.label_slot) AVPL.label_slot(k, NULL, NULL, 0);
    AVS[k].plate_shown = false;
}
// <name> over head_world (TotK metres) this frame for slot k, alpha 0..1; an empty name = "Sora"
static void avatar_plate(int k, const float head_world[3], const char *name, float alpha) {
    if (!AVPL.tried) {
        AVPL.tried = true;
        AVPL.label_slot = (AvLabelSlot)(void *)GetProcAddress(GetModuleHandleA(NULL), "sora_hud_label_slot");
        LOG("[net] name plate: %s", AVPL.label_slot ? "on (sora_hud_label_slot, one per slot)" : "sora_hud_label_slot not in this totk.exe (NEEDS EXE RELINK), no plate");
    }
    const CampSeq *seq = AVPL.label_slot ? avpl_seq() : NULL;
    if (!seq) return;
    if (g_net_noplate) { avatar_plate_off(k); return; }
    int n = plate_quads(seq, name && *name ? name : "Sora", alpha, AVPL.q, PLATE_MAX);
    if (n <= 0) { avatar_plate_off(k); return; }
    for (int i = 0; i < n; i++) tc_quad_from_lok(&AVPL.tq[i], &AVPL.q[i]);   // (the camp's LoK quad -> the exe's)
    AVPL.label_slot(k, head_world, AVPL.tq, n);
    AVS[k].plate_shown = true;
}
#else
static void avatar_plate_off(int k) { (void)k; }
static void avatar_plate(int k, const float head_world[3], const char *name, float alpha) { (void)k, (void)head_world, (void)name, (void)alpha; }
#endif

// ---- his swing ribbon (LoK mp2-rib): sora_net_ribbon.h's core fed with Tears' tables (base: combo.h hit_slot; a form: its own hit
// bakes FM.hits, Mickey MK.hits; the exe's sora_fx_trail_open window, sora_totk_ribbon.h rb_window for a form's own rows; hits.h
// blade_world), drawn on the exe's ribbons 2 + 2k + blade (sora_fx_trail_put; 0 / 1 are ours). The s324 tcoop02 exe has 8
// ribbons: every friend slot gets its two; an older exe (4) = friend slot 0 only, as stage 1.
typedef int (*AvTrailPut)(int, const float *, const float *, int, int, int);
static struct { NetRib r[NET_MAX_PEERS]; bool inited, tried; AvTrailPut put; int (*open)(int, float); int nslots, style, last_style; unsigned puts; } AVRIB;

// (LoK s223 av_ribbon_busy) Tears' party draws its ribbons on the top two (sora_totk_party.h pfx_ribbon_slot: 7 / 6 on an 8-ribbon
// exe, 3 / 2 on an older one): a shown friend k whose ribbons are 2 + 2k / 3 + 2k wins that ribbon
static bool av_ribbon_busy(int r) {
    int k = (r - 2) / 2;
    return r >= 2 && k < NET_MAX_PEERS && AVS[k].shown && AVRIB.put;
}
static const HitSlot *av_hit_find(const HitSlot *t, int n, int slot) {
    for (int i = 0; t && i < n; i++)
        if (t[i].slot == slot) return &t[i];
    return NULL;
}
// LoK hit_slot_form(form, slot, blade): base blade 0 = the combo's table; a form's r / l bakes (Wisdom none, Limit one); Mickey his
static const void *avrib_hit(void *ud, int form, int slot, int blade) {
    (void)ud;
    if (form < 0) return blade == 0 ? (const void *)hit_slot(slot) : NULL;
    if (form < FM_NB) return blade < 2 ? (const void *)av_hit_find(FM.hits[form][blade], FM.nhits[form][blade], slot) : NULL;
    if (form == 7) return blade == 0 ? (const void *)av_hit_find(MK.hits, MK.nhits, slot) : NULL;   // (body 8 = Mickey)
    return NULL;
}
// LoK ffx_trail_win_form: a form's window rows (Final / Limit their own with the s93 pack: rb_window), else the raw slot's
static bool avrib_win(void *ud, int form, int slot, float clock) {
    (void)ud;
    if (form >= 0 && form < FM_NB && RB.open && RB.find) return rb_window(form, slot, clock);
    return AVRIB.open && AVRIB.open(slot, clock) > 0;   // (base Sora; Mickey: the raw slot's rows, GUESS as LoK's)
}
static void avrib_blade(void *ud, const void *row, float clock, const float feet[3], float yaw, float to_u, float out[6]) {
    (void)ud;
    blade_world((const HitSlot *)row, clock, feet, yaw, to_u, out);
}
static bool avrib_ready(void) {
    if (!AVRIB.tried) {
        AVRIB.tried = true;
        int (*slots)(void) = (int (*)(void))(void *)GetProcAddress(GetModuleHandleA(NULL), "sora_fx_trail_slots");
        AVRIB.put = (AvTrailPut)(void *)GetProcAddress(GetModuleHandleA(NULL), "sora_fx_trail_put");
        AVRIB.open = (int (*)(int, float))(void *)GetProcAddress(GetModuleHandleA(NULL), "sora_fx_trail_open");
        int (*find)(const char *) = (int (*)(const char *))(void *)GetProcAddress(GetModuleHandleA(NULL), "sora_fx_find");
        AVRIB.nslots = slots ? slots() : 0;
        AVRIB.style = find ? find("kb00_trail") : -1;   // (the Kingdom Key's look: no per-Keyblade look / fx.bin not in yet)
        if (!slots || !AVRIB.put || !AVRIB.open || AVRIB.nslots < 4) AVRIB.put = NULL, LOG("[net] remote ribbon: NEEDS EXE RELINK (sora_fx_trail_slots / _put / _open)");
        else LOG("[net] remote ribbons: exe has %d trail slots (peer slots with 2 + 2k + blade < %d get one; the party's give way)%s", AVRIB.nslots,
                 AVRIB.nslots, AVRIB.nslots < 8 ? " (an exe before s324 tcoop02: friend 1 only)" : "");
    }
    return AVRIB.put != NULL;
}
// (LoK s216 kbfx_use(kbfx_row(item))->trail) blade b's look from the SNAP's kb value (kb_alt = KB_TAB row + 1): sora_totk_kbribbon.h
// kr_trail with TOTK_SORA_KBRIBBON on (LoK g_kbfx), else the Kingdom Key's as stage 1
static int avrib_style(int ka) {
    if (!KR.on || !KR.find || !KR.open) return AVRIB.style;
    int item = ka > 0 && ka <= KB_N ? KB_TAB[ka - 1].id : 0;
    int st = kr_trail(item, KR.find, KRI.pack >= 0 || KR.open(0, 0) >= 0, NULL, NULL);
    return st == KR_LATER ? AVRIB.style : st;
}
static void avrib_tick(int k, bool active, int body, int slot, float clock, const float feet[3], float yaw, float to_u, int kb0, int kb1,
                       uint64_t now) {
    if (!AVRIB.inited) {
        for (int i = 0; i < NET_MAX_PEERS; i++) netrib_init(&AVRIB.r[i]);
        AVRIB.inited = true;
    }
    if (!avrib_ready()) return;
    static const NetRibCb cb = {avrib_hit, avrib_win, avrib_blade, NULL};
    // (form: -1 base Sora, 0..5 the form, 7 Mickey; Anti swings with claws: no ribbon, LoK; Roxas not in Tears = none)
    int form = body >= 1 && body <= FM_NB ? body - 1 : body == 8 ? 7 : -1;
    NetRibIn in = {active && form != FORM_ANTI && body != 7, form, slot, clock, {feet[0], feet[1], feet[2]}, yaw, to_u, now};
    NetRibOut out[NETRIB_BLADES];
    if (!netrib_step(&AVRIB.r[k], &cb, &in, out)) return;
    for (int b = 0; b < NETRIB_BLADES; b++) {
        if (!out[b].push) continue;
        const int ex_slot = 2 + 2 * k + b;
        if (ex_slot >= AVRIB.nslots) continue;   // (mp4: the exe has no ribbon slot for this one)
        int st = avrib_style(b ? kb1 : kb0);
        AVRIB.put(ex_slot, out[b].grip, out[b].tip, out[b].on, st, 0);
        AVRIB.puts += out[b].on != 0;   // (the [tnet] 1 s stage 2 line: ribbon samples drawn, the last look)
        if (out[b].on) AVRIB.last_style = st;
        static int said[NET_MAX_PEERS][NETRIB_BLADES][2];   // (look + 1000 / body + 1; 0 = not said yet)
        int ka = b ? kb1 : kb0, item = ka > 0 && ka <= KB_N ? KB_TAB[ka - 1].id : 0;
        if (out[b].on && (said[k][b][0] != st + 1000 || said[k][b][1] != body + 1)) {   // (one line per look / body change: the lab's proof)
            said[k][b][0] = st + 1000, said[k][b][1] = body + 1;
            LOG("[tnet] slot %d ribbon %d (exe ribbon %d): body %d (%s), Keyblade item 0x%x -> look fx %d%s", k + 1, b, ex_slot, body, av_body_name(body),
                item, st, st == AVRIB.style ? " (the Kingdom Key's kb00_trail)" : "");
        }
    }
}

// slot k hidden: actor, plate, ribbon closing, party verdict
static void avatar_slot_off(int k) {
    g_av_party_ok[k] = false;
    avrib_tick(k, false, 0, -1, 0, (float[3]){0, 0, 0}, 0, KH_SCALE, 0, 0, 0);
    if (AVS[k].shown && AVS[k].cur > 0) sora_draw_actor_off(AVS[k].cur);
    AVS[k].shown = false, AVS[k].last_slot = -1, AVS[k].last_body = -1;
    avatar_plate_off(k);
}
static void avatar_off(void) { for (int k = 0; k < NET_MAX_PEERS; k++) avatar_slot_off(k); }
// hidden: queued events dropped, his moving fx copies gone (sora_net.h net_slot_drop)
static void av_drop_events(void) { for (int k = 0; k < NET_MAX_PEERS; k++) net_slot_drop(k); }

// (LoK s170 av_bone_draw) the remote's mimic pose (climb / swim / ride / down / ...): the base motion of his bone block, bent onto
// the joints it carries by LoK's retarget (the rig of his body: Sora's, Mickey's), drawn with sora_draw_actor_world. False =
// nothing drawn (no exports / rig / slot, bone count not the rig's): the caller draws his idle / fall pose.
static float g_av_bpose[POSE_BUF_BONES * 12];
static bool av_bone_draw(int id, int body, const PeerPose *q, const float feet[3]) {
    if (!AV.slot_pose || !AV.world || !AV.bones || body == 7) return false;
    RagRig *rg = &g_mrig;
    float ysc = 1;
#ifdef MK_HAVE_RIG
    if (body == 8) rg = &g_rig_mk;
#else
    if (body == 8) return false;
#endif
    if (!rg->ok) return false;
    int nb = AV.bones(id);
    bool form = body >= 1 && body <= FM_NB && nb > SORA_RAG_BONES && nb <= POSE_BUF_BONES;
    if (nb <= 0 || nb > POSE_BUF_BONES || (nb != rg->nbones && !form)) return false;
    float clock = q->bones.clock;
    const Mot *bm = av_mot(body, id, q->bones.slot);
    if (bm) clock = peer_clock_wrap(clock, bm->frames, bm->loop, (bm->flags & 1) != 0);
    if (!AV.slot_pose(id, q->bones.slot, clock, g_av_bpose)) return false;
    static float L[MIMIC_J_N][3];
    memset(L, 0, sizeof L);
    for (int i = 0; i < NET_BONE_J; i++) memcpy(L[NET_BONE_LINK[i]], q->bones.j[i], sizeof L[0]);
    float hu[3], hl[3];
    memcpy(hu, q->bones.hu, sizeof hu), memcpy(hl, q->bones.hl, sizeof hl);
    if (rg->bind && sora_rag_bind_pos[SORA_J_ROOT][1] > 0) ysc = rg->bind[rg->root][1] / sora_rag_bind_pos[SORA_J_ROOT][1];
    if (body == 8 && (q->flags & NF_GHOST)) ysc = (float)g_mkswim / 100;   // (LoK s170 review SF-4: a swimming Mickey)
    // the head turn: LoK passes true (BotW's Head axes); Tears' mimic checks TotK's axes at each start (sora_totk_mimic.h:313):
    // the same check on the joints he sent
    float nk[3], lf[3], u[3] = {hu[0], hu[1], hu[2]}, l[3] = {hl[0], hl[1], hl[2]};
    for (int c = 0; c < 3; c++) nk[c] = L[LINK_J_HEAD][c] - L[LINK_J_NECK][c], lf[c] = L[LINK_J_ARM_1_L][c] - L[LINK_J_ARM_1_R][c];
    bool hok = v3norm(nk) && v3norm(lf) && v3norm(u) && v3norm(l);
    bool head_on = hok && v3dot(u, nk) > 0.5f && v3dot(l, lf) > 0.3f;
    rgc_retarget(rg, (const float (*)[3])L, hu, hl, g_av_bpose, nb, form, ysc, head_on, NULL, NULL);
    if (!(q->flags & NF_WEAPON)) {   // (the local puppet's Keyblade hide + a form's 2nd blade, on his rig / bone count)
        mimic_keyblade_hide(g_av_bpose, rg);
        if (form) mimic_keyblade2_hide(g_av_bpose, SORA_RAG_BONES, nb);
    }
    AV.world(id, g_av_bpose, feet, q->yaw, KH_SCALE);
    return true;
}

// one remote player (slot k): pose, plate, ribbon, sounds, events, moving fx (LoK av_slot_tick)
#ifdef SORA_MELTY
// (s341 tmeltynet, LoK sora_net_avatar.h av_note_drawn, s209) one friend's Sora drawn this frame, for Melty's FRAME note
// (sora_net_note.h): drawn, animated (a real motion, his board slot or his drawn joints) and the helper's puppet meter by his room
// peer id, and (round 2) on screen: a 1 m ball at his chest inside the camera's view (LoK linkpos_camera_view / _proj; Tears: the
// view from TotK's look-at camera, sora_totk_meltynote.h tmn_cam; no camera: not counted on screen, as LoK). Melty driver only.
static void tnet_note_drawn(const NetPeerSlot *sl, const float feet[3], bool animated, uint64_t now) {
    if (!NET.melty) return;
    g_nnote.drawn++;
    if (animated) g_nnote.animated++;
    if (tmn_on_screen(feet)) g_nnote.on_screen++;   // (round 2: TotK metres, as LoK's BotW metres)
    if (nmelty_is(sl->ip, sl->port))
        sora_melty_addon_puppet(nmelty_peer(sl->ip), feet[0], feet[1], feet[2], nnote_peer_moving(&sl->p, now, 1.0f, NNOTE_MOVING_MPS),
                                -1.0f, (float)NET_INTERP_MS);
}
// (s341 round 2, LoK av_ptya) HIS body's attack table, the one his attack start played from: 0 Sora = kh_ptya, 1..6 Valor..Anti =
// this copy's form tables (sora_totk_drive.h DV.body, read from the KH2 data: none read = no table, no PLAYED for that form), 8
// Mickey = MK.ptya; 7 Roxas: Tears has no Roxas table (none); any other = kh_ptya (LoK's default)
static const KhPtya *tnet_body_ptya(int body, int *n) {
    if (body >= 1 && body <= 6) {
        const DvBody *b = &DV.body[body - 1];
        *n = b->ok ? (b->n < 64 ? b->n : 64) : 0;
        return b->ok ? b->ptya : NULL;
    }
    if (body == 8) return *n = MK.nptya > 0 ? MK.nptya : 0, MK.nptya > 0 ? MK.ptya : NULL;
    if (body == 7) return *n = 0, NULL;
    return *n = (int)(sizeof kh_ptya / sizeof kh_ptya[0]), kh_ptya;
}
#endif
static void av_slot_tick(int k, uint64_t now) {
    NetPeerSlot *sl = &NET.slot[k];
    PeerPose q = sl->used ? peer_sample(&sl->p, now) : (PeerPose){0};
    bool show = q.valid && q.alpha > 0 && !(q.flags & NF_LOADING) && !AVS[k].dead && !sl->hidden;
    if (!g_tnet_ghostfade && q.alpha < 1) show = false;   // (no ghost call: sora_totk_net.h g_tnet_ghostfade)
    AVS[k].is_far = false;
    if (show) {
        float dx = q.feet[0] - g_tnet_body[0], dy = q.feet[1] - g_tnet_body[1], dz = q.feet[2] - g_tnet_body[2];
        float far_u = AV_FAR_CM * KH_SCALE;
        if (dx * dx + dy * dy + dz * dz > far_u * far_u) show = false, AVS[k].is_far = true;
    }
    int body = q.body < AV_BODIES ? q.body : 0, id = -1;
    if (show) {
        id = avatar_actor_for_body(k, body);
        if (id < 0 && body) body = 0, id = avatar_actor_for_body(k, 0);
        if (id < 0) {   // (a refused base Sora: this slot is not drawn; the others still are)
            AVS[k].dead = true;
            if (!AVS[k].dead_logged) AVS[k].dead_logged = true, LOG("[net] slot %d not drawn: base Sora's copy did not load", k + 1);
            show = false;
        }
    }
    if (!show) {
#ifdef SORA_MELTY   // (s341 tmeltynet, LoK s209: the puppet meter forgets a hidden puppet; Melty driver only)
        if (NET.melty && sl->used && nmelty_is(sl->ip, sl->port)) sora_melty_addon_forget(nmelty_peer(sl->ip));
#endif
        avatar_slot_off(k); net_slot_drop(k); return;
    }
    AVS[k].outfit = q.outfit < OF_N ? q.outfit : 0, AVS[k].oact = 0;
    if (AVS[k].outfit > 0 && body < AV_OBODIES) {   // (mp4: his outfit; a refused / missing one = his normal body, same motions)
        int oa = avatar_outfit_actor(k, AVS[k].outfit, body);
        if (oa > 0) id = oa, AVS[k].oact = oa;
    }
    // (s337 tskate, LoK s172) riding: his own copy of the rider actor (rider + board) plays the SNAP's board slot; no rider actor = the idle pose
    bool skflag = (q.flags & NF_SKATE) != 0, skate = false;
    if (skflag && g_net_skate) {
        int sa = avatar_skate_actor(k);
        if (sa > 0) id = sa, skate = true;
    }
    if (skflag) { if (skate) g_net_skate_drawn++; else g_net_skate_fb++; }
    if (body != AVS[k].last_body)
        LOG("[tnet] slot %d \"%s\" body %d (%s)%s%s drawn (actor %d)", k + 1, sl->p.name, body, av_body_name(body), AVS[k].oact ? ", outfit " : "",
            AVS[k].oact ? OF_NAME[AVS[k].outfit] : "", id);
    AVS[k].last_body = body;

    float feet[3] = {q.feet[0], q.feet[1], q.feet[2]};
    if (g_net_loop) {   // (right of his facing (sin, cos) in x, z = (-cos, sin))
        float side = AV_LOOP_SIDE_CM * KH_SCALE;
        feet[0] += -cosf(q.yaw) * side, feet[2] += sinf(q.yaw) * side;
    }
    g_av_party_ok[k] = q.alpha >= 1, g_av_shift[k][0] = feet[0] - q.feet[0], g_av_shift[k][1] = feet[2] - q.feet[2];   // (slice 3)
    // slot + clock: his own, wrapped by his body's motion; a bone pose = the body's fall (air) or idle, looping on our clock
    int slot = q.slot;
    float clock = q.clock;
    bool bone = (q.flags & NF_BONEPOSE) != 0 || (skflag && !skate);   // (s337 tskate, LoK s172: a rider not drawn as one = the idle pose too)
    const Mot *m;
    if (skate) {   // (LoK: his board slot, wrapped by the rider's own table)
        int fr = 0, lp = -1;
        m = NULL;
        if (skc_slot_info(slot, &fr, &lp)) clock = peer_clock_wrap(clock, fr, lp, lp >= 0);
    } else if (bone) {
        m = av_mot_id(body, id, (q.flags & NF_AIR) ? MOT_FALL : MOT_IDLE);
        if (m) slot = m->slot, clock = m->frames ? fmodf((float)(now % 600000) * 0.06f, (float)m->frames) : 0;
    } else m = av_mot(body, id, slot);
    if (m) clock = peer_clock_wrap(clock, m->frames, m->loop, (m->flags & 1) != 0);

    bool fresh = !AVS[k].shown || id != AVS[k].cur;
    if (id != AVS[k].cur) {
        if (AVS[k].cur > 0 && AVS[k].shown) sora_draw_actor_off(AVS[k].cur);
        AVS[k].cur = id, AVS[k].w = AVS[k].kb0 = AVS[k].kb1 = -1, AVS[k].gh = -1;
    }
    float gh = g_tnet_ghostfade && q.alpha < 1 ? q.alpha : 0;   // (LoK: + his water ghost NF_GHOST: not drawn in Tears, see the top)
    if (gh != AVS[k].gh) sora_draw_actor_ghost(id, gh), AVS[k].gh = gh;
    // (review337c B2) a rider's id / slot are the board's: no TotK weapon on it (not posed = hidden, deleted after the 1.5 s grace = LoK,
    // the rider has no weapon)
    bool tg = !skate && tng_pose(k, body, id, bone, slot, clock, feet, q.yaw, now);   // (s337 tgear: his TotK weapon on his grip; LoK ngd_pick: then no Keyblade)
    int w = (q.flags & NF_WEAPON) != 0 && !tg;
    if (skate) {}   // (s337 tskate, LoK s172: the rider actor has no Keyblade; the local rider never sets one either)
    else if (w != AVS[k].w) sora_draw_actor_weapon(id, w != 0), AVS[k].w = w;
    if (!skate && (q.kb_chain != AVS[k].kb0 || q.kb_alt != AVS[k].kb1) && q.kb_chain > 0) {   // (0 = his driver has no Keyblade table)
        sora_draw_actor_blade(id, 0, q.kb_chain), sora_draw_actor_blade(id, 1, q.kb_alt > 0 ? q.kb_alt : 1);
        AVS[k].kb0 = q.kb_chain, AVS[k].kb1 = q.kb_alt;
    }
    bool bdrawn = false;
    if (bone && g_net_bone) {   // (LoK s170 bonedraw) his joints retargeted here; else the idle / fall below
        if (q.bones_ok) g_net_bone_recv++, bdrawn = av_bone_draw(id, body, &q, feet);
        if (bdrawn) g_net_bone_drawn++, AVS[k].bones_drawn++;
        else g_net_bone_fb++, AVS[k].bones_fb++;
    }
    if (!bdrawn && (m || skate)) sora_draw_actor_pose(id, slot, clock, feet, q.yaw, KH_SCALE);
    avrib_tick(k, !bone && !skate, body, slot, clock, feet, q.yaw, KH_SCALE, q.kb_chain, q.kb_alt, now);
    AVS[k].shown = true;
#ifdef SORA_MELTY
    tnet_note_drawn(sl, feet, m != NULL || skate || bdrawn, now);   // (s341 tmeltynet: LoK av_note_drawn, Melty's FRAME note)
    {   // (s341 round 2: LoK av_note_played, Melty's PLAYED note; other pose = his board or a bone pose)
        bool other = skflag || (q.flags & NF_BONEPOSE);
        int n = 0;
        const KhPtya *t = tnet_body_ptya(q.body, &n);
        bool hm = NET.melty && !other && q.slot != TMN.act_slot[k] && av_mot(body, id, q.slot) != NULL;
        tmn_played(k, nmelty_is(sl->ip, sl->port) ? nmelty_peer(sl->ip) : -1, t, n, q.slot, other, fresh, hm);
    }
#endif
    {   // (tnet) his swing seen: the drawn slot turned into one of base Sora's attacks (LoK sora_net_act.h, as Melty's PLAYED)
        int motion = -1;
        if (!bone && !skate && slot != AVS[k].last_slot && !fresh && body == 0 &&
            nact_kind(slot, kh_ptya, (int)(sizeof kh_ptya / sizeof kh_ptya[0]), &motion) == NACT_ATTACK) {
            AVS[k].swings++;
            if (g_tnet_log) LOG("[tnet] slot %d \"%s\" swing seen: slot %d (motion %d) at %.2f %.2f %.2f, %u so far", k + 1, sl->p.name, slot, motion,
                                feet[0], feet[1], feet[2], AVS[k].swings);
        }
        AVS[k].last_slot = slot;
    }
    {
        float head[3] = {feet[0], feet[1] + AV_PLATE_CM * KH_SCALE, feet[2]};
        avatar_plate(k, head, sl->p.name, q.alpha);
    }

    // his motion sounds (swings, steps, voice rows): from where the clock was, not re-fired on (re)appearing; his body's own SEs
    // (av_sfx_slot); (s324 tcoop02) with LoK's listener: panned by our camera, 1 / d past 2 m (sora_totk_sfx.c)
    if (fresh) AVS[k].trig_slot = slot, AVS[k].trig_prev = clock;
    else {
        PeerRange r[2];
        float keep;
        int n = peer_trigger_ranges(AVS[k].trig_slot, AVS[k].trig_prev, slot, clock, m ? m->frames : 0, m ? m->loop : 0,
                                    m && (m->flags & 1), r, &keep);
        int ss = bone || skate ? -1 : av_sfx_slot(body, slot);   // (s337 tskate: LoK, no Sora motion sounds on a board slot)
        g_tnet_sfx_listener = 1;
        for (int i = 0; i < n && ss >= 0; i++) sora_sfx_motion(ss, r[i].from, r[i].to, feet);
        g_tnet_sfx_listener = 0;
        AVS[k].trig_slot = slot, AVS[k].trig_prev = keep;
    }

    // (slice 3) the remote's bodies as drawn here this update, for the anchored fx: Sora = the pose just drawn (feet / q.yaw,
    // loopback shift included); Donald / Goofy = net_party_remote_pose (false = not shown)
    NetBody rb[3];
    memset(rb, 0, sizeof rb);
    rb[0].ok = true, memcpy(rb[0].feet, feet, sizeof feet), rb[0].yaw = q.yaw;
    for (int w2 = 0; w2 < NET_PARTY_N; w2++) rb[1 + w2].ok = net_party_remote_pose(k, w2, rb[1 + w2].feet, &rb[1 + w2].yaw);

    // fx / sfx events, NET_INTERP_MS after they came (the pose shows that moment now)
    int kept = 0;
    for (int i = 0; i < sl->ninq; i++) {
        NetInEvent e = sl->inq[i];
        if (now < e.at + NET_INTERP_MS) { sl->inq[kept++] = e; continue; }
        float pos[3] = {e.ev.pos[0] + feet[0] - q.feet[0], e.ev.pos[1] + feet[1] - q.feet[1], e.ev.pos[2] + feet[2] - q.feet[2]};
        float eyaw = e.ev.yaw;
        const NetBody *ab = e.ev.anchor ? net_anchor_body(rb, e.ev.anchor) : NULL;
        if (ab) {   // (slice 3) at the body as drawn now; a party member not shown = the remote Sora (GUESS, LoK's)
            net_anchor_dec(ab, e.ev.pos, e.ev.yaw, pos, &eyaw);
            NET.st.anc_guess += ab != &rb[e.ev.anchor - 1];
        }
        if (e.ev.kind == 0) {
            NetRemoteFx *r = &sl->rfx[e.ev.seq];   // (Task 8: its later places / kill move our copy)
            net_rfx_free(r);   // (LoK s298: two queued events of one seq = the first copy is killed, not orphaned)
            net_rfx_room();    // (mp2: his copies hold at most NET_RFX_MAX fx slots, in total over all peers)
            int h = AV.spawn_id && e.ev.id >= 0 ? AV.spawn_id(e.ev.id, pos, eyaw, e.ev.scale) : -1;
            if (!AV.spawn_id) AV.fx_skipped++;
            else if (h >= 0) AV.fx_played++;
            if (h >= 0 && h < 32) net_fxo_spawned(h, -1);   // (LoK fx_spawn_g: a slot of ours reused here stops sending)
            if (h >= 0 && h < 32 && !r->kill) r->h1 = h + 1, r->gen = fx_gen(h);
            else if (h >= 0 && h < 32) sora_fx_kill(h);   // (killed before it showed here)
        } else if (e.ev.kind == 1) {
            g_tnet_sfx_listener = 1;
            sora_sfx_play_at_net(e.ev.id, e.ev.scale, pos);
            g_tnet_sfx_listener = 0;
        }
        NET.st.ev_played++, sl->st.ev_played++;
    }
    sl->ninq = kept;

    // (Task 8) his moving fx (Blizzard shards, bound rings, bullets): on the track, NET_INTERP_MS behind like the pose
    uint64_t at = now > NET_INTERP_MS ? now - NET_INTERP_MS : 0;
    for (int i = 0; i < NET_RFX_N; i++) {
        NetRemoteFx *r = &sl->rfx[i];
        if (!r->h1) continue;
        int h = r->h1 - 1;
        if (!fx_mine(h, r->gen)) { r->h1 = 0; continue; }   // (ended here on its own, slot reused)
        if (r->kill && at >= r->kill_at) {
            if (r->kflags & NMV_FADE) sora_fx_fadeout(h, r->fade);
            else sora_fx_kill(h);
            r->h1 = 0;
            continue;
        }
        float p[3], y;
        if (fxtrack_sample(&r->tr, at, p, &y)) {
            const NetBody *ab = r->tr.anc ? net_anchor_body(rb, r->tr.anc) : NULL;
            if (ab) {   // (slice 3) the sampled offset on the body as drawn THIS update: a bound fx needs no moves
                float wv[3], wy;
                net_anchor_dec(ab, p, y, wv, &wy);
                memcpy(p, wv, sizeof p), y = wy;
            } else if (r->tr.anc) continue;
            else for (int c = 0; c < 3; c++) p[c] += feet[c] - q.feet[c];
            sora_fx_move(h, p, y), AV.fx_moved++;
        }
    }
}

static void avatar_tick(uint64_t now) {
    if (!NET.on || !g_av_local_ok || AV.dead) { avatar_off(); av_drop_events(); return; }
    if (!av_init()) { AV.dead = true; avatar_off(); av_drop_events(); return; }
    for (int k = 0; k < NET_MAX_PEERS; k++) av_slot_tick(k, now);
}

static void avatar_diag(void) {
    LOG("[net] avatar: %s, %d slot(s), fx events played %u (not played, no exe export: %u), copies moved %u",
        !AV.tried ? "not started" : AV.dead || !AV.ok ? "OFF" : "ok", NET_MAX_PEERS, AV.fx_played, AV.fx_skipped, AV.fx_moved);
    for (int k = 0; k < NET_MAX_PEERS; k++)
        LOG("[net]   slot %d: %s%s, shown %d, actor %d, plate %d, outfit %s actor %d, swings seen %u, bone poses %u (fallback %u); "
            "body actors 0..8: %d %d %d %d %d %d %d %d %d", k + 1, NET.slot[k].used ? "peer" : "free", AVS[k].dead ? " (NOT DRAWN)" : "", AVS[k].shown,
            AVS[k].cur, AVS[k].plate_shown, OF_NAME[AVS[k].outfit], AVS[k].oact, AVS[k].swings, AVS[k].bones_drawn, AVS[k].bones_fb,
            AVS[k].actor[0], AVS[k].actor[1], AVS[k].actor[2], AVS[k].actor[3], AVS[k].actor[4], AVS[k].actor[5], AVS[k].actor[6],
            AVS[k].actor[7], AVS[k].actor[8]);
}
