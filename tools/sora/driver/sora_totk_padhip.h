// Sora in TotK (s321 menus, LOKPLAN B7 / W4): the Purah Pad on Sora's hip. Port of Legend of Kairi's sora_slatehip.h
// (D:/SoraBotW/src/sw-a41 runtime; s94 b8-slatehip, s100 shsnap 2, s111 slatecut hip-or-hand, s112 world, s113 left hip):
// Link is hidden with his gear, so the hip item (BotW's Sheikah Slate, TotK's Purah Pad) was hidden while Sora stood there.
// LoK's modes, same numbers (key TOTK_SORA_PADHIP, LoK "set slatehip"):
//   0 off: the Pad stays hidden with Link (as before)
//   1 (LoK's default) shown in events (cutscenes, talks: TotK's world flag "event", LoK g_event) and while the game has it
//     out of the hip (in a hand / in the world: LoK's rune mode + slatecut states)
//   2 always shown
// Where (LoK shsnap, key TOTK_SORA_PADSNAP):
//   2 = LoK's shsnap 2 + shkeep 1: the Pad's PLACE on Sora's bone TOTK_SORA_PADBONE (LoK shbone 39, the right hip joint of
//       KH2 Sora's bake, the same bake here) + TOTK_SORA_PADX / Y / Z cm in Sora's facing frame (+x = his LEFT, y up, z
//       forward; LoK's s113 numbers 26 -4 -8 = the left hip, outside the shorts), the rotation the game's own this update
//   0 = LoK's shsnap 0, the game's own attach: in LoK that lands on Sora because LoK draws Sora on Link's skeleton; Tears
//       draws KH2 Sora at Link's feet in KH2's own motions, so the game's attach is Link's (hidden) hip, not Sora's. Hence
//       Tears' default is 2 (the LoK mode that puts it on Sora's hip bone); 0 is kept for an A/B.
// LoK s111 / s112 hip-or-hand (shhand 1, shhr 50 cm, shwr 75 cm, a 20-update dwell between switches): the game's own Pad
// place (exe sora_totk_attach_game while attached, else sora_totk_actor_mtx) is measured against its HOME, the place it had
// on Link's hip relative to his feet in his facing frame when first seen (Tears: LoK measured it against the drawn body's
// hip bone, which in LoK is Link's own; GUESS: home = the first sighting, Link standing or walking). Farther than shhr = in a
// hand, farther than shwr = in the world (a pedestal): the game's own place then (SORA_ATTACH_KEEP: Sora takes Link's pose
// in those moments through the mimic, LoK "Sora: Link's own hand attach is exactly his hand").
// TotK side: the hip actor is Accessory_SupportDevice (model Item_PurahPadDemo, bone Pod_C; recon/s320 R9), NOT one of
// Link's EquipmentUser gear actors (s321 menus run d1: his slots were empty on tk_dl_para), found by name (exe
// sora_totk_find_actor) and drawn through the general attach bridge (sora_totk_attach slot 1, SORA_ATTACH_SHOW + _POS or
// _KEEP; the exe's hide keeps a SHOW actor outside his slots shown too, sora_host_win.c show_extra).
// Not ported (BotW only): slvis (BotW's view bit 0), slatocc / slatedump (the Slate held in rune mode: TotK's Pad is not held
// for the abilities), bombhand (default 0 in LoK), Roxas' bones (Tears has no Roxas).
// Settings (sora_totk_cfg, read at init): TOTK_SORA_PADHIP, TOTK_SORA_PADSNAP, TOTK_SORA_PADBONE, TOTK_SORA_PADX/Y/Z,
// TOTK_SORA_PADHR, TOTK_SORA_PADWR, TOTK_SORA_PADHAND. Host test: tools/sora/driver/invsora_test.c (SORA_PAD_HOST).
// STATUS (s321 menus, tk_dl_para, FULL shots f5-f8 + probe w1-w5): NOT seen working. The attach takes Accessory_SupportDevice
// (slot 1; read back: switch on, inherit bit cleared, model matrix on Sora's bone; a write watch shows main+0x245030 is the
// only writer of its matrix, so the bridge's place stands), yet no Pad was drawn there, not even 1.2 m above Sora's head
// with Link shown. Hiding that actor's model on a vanilla Link changed nothing visible from the front; the teal piece on
// Link's left hip is Accessory_Battery (hiding it removed it). FIND: is the hip Pad drawn at all in this save, and by
// which actor (a back / left view of a vanilla Link, other saves); hence PADHIP default 0.
// (s321 padfind, D:/SoraBotW/recon/s321/S321_HELPER_PADFIND.md) ANSWER: TotK draws NO Purah Pad on Link's body in play. FULL
// side / back / left shots of a vanilla Link on tk_dl_para (probe runs v2 / v3, same script): hiding Accessory_SupportDevice's
// model changes no pixel at his hip (only animation-edge noise); the only hip piece is Accessory_Battery (model Item_Battery,
// the teal Zonai battery, also on Pod_C). romfs has one Pad mesh, Item_PurahPadDemo (+ the Dm_OP_0020 / Dm_ZN_0030 event
// animations): the Pad of cutscenes. So mode 1 (LoK's default) can only matter in events (GUESS, not run: where TotK shows
// the Pad); on the hip there is nothing of Link's to carry over (LoK's Slate hip has no TotK twin). Whether Sora should wear the
// battery there instead is the user's call (no LoK answer); not built.
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>

#ifndef PADHIP_DEFAULT
#define PADHIP_DEFAULT 0   // (LoK g_slatehip = 1; Tears 0: new keys start OFF, and s321 menus never saw the Pad drawn: see the head note)
#endif
#define PAD_SLOT 1         // the attach slot (sora_attach.h; slot 0 = Link's weapon, sora_totk_gear.h)
#define PAD_DWELL 20       // updates between two state changes (LoK: 20 presents)

typedef struct {
    int mode, snap, bone, off[3], hand, hr, wr;
} PadCfg;
static const PadCfg PAD_CFG_DEFAULT = {.mode = PADHIP_DEFAULT, .snap = 2, .bone = 39, .off = {26, -4, -8}, .hand = 1, .hr = 50, .wr = 75};
enum { PAD_HIP, PAD_HAND, PAD_WORLD };

// ---- pure part (host-tested)
// LoK sh_tick: shown = mode 2, or mode 1 in an event or while the Pad is out of the hip
static bool pad_show(const PadCfg *c, bool event, int state) { return c->mode == 2 || (c->mode == 1 && (event || state != PAD_HIP)); }
// a world point -> Link's facing frame at his feet (x = his LEFT, y up, z forward; yaw = direction (sin, cos))
static void pad_to_link(const float p[3], const float feet[3], float yaw, float out[3]) {
    float d[3] = {p[0] - feet[0], p[1] - feet[1], p[2] - feet[2]}, s = sinf(yaw), c = cosf(yaw);
    out[0] = c * d[0] - s * d[2], out[1] = d[1], out[2] = s * d[0] + c * d[2];
}
// LoK sh_model_place's hip / hand / world switch (shhand on; Tears: distance from home, both in Link's frame, metres):
// returns the new state (dwell = updates since the last switch). LoK measured a hand state against the PALM bone; Tears has
// one distance (from the hip home) for every state: past shwr = the world, past shhr = a hand, else the hip (LoK s112's
// world -> hip, hip -> hand, hand -> hip / world transitions all fall out of it). Hand and world both draw the game's own place.
static int pad_state(const PadCfg *c, int state, unsigned dwell, float dist) {
    if (!c->hand) return PAD_HIP;
    if (dwell <= PAD_DWELL) return state;
    float r = (float)c->hr * 0.01f, wr = (float)c->wr * 0.01f;
    if (wr < r) wr = r;
    return dist > wr ? PAD_WORLD : dist > r ? PAD_HAND : PAD_HIP;
}
static const char *pad_state_name(int s) { return s == PAD_HIP ? "hip" : s == PAD_HAND ? "hand" : "world (game's spot)"; }

#ifndef SORA_PAD_HOST
// ---- the driver part (sora_totk.c: LOG, sora_totk_cfg, sora_totk_link_pos / _link_face)
typedef int (*PadAttachFn)(int, uint64_t, uint32_t, int, const float *, int);
typedef int (*PadFindFn)(const char *, int, uint64_t *, uint32_t *);
typedef int (*PadOkFn)(uint64_t, uint32_t);
typedef int (*PadMtxFn)(uint64_t, uint32_t, float *);
typedef int (*PadGameFn)(int, float *);
typedef int (*PadVisFn)(uint64_t, uint32_t, int *, int *);
static struct {
    PadCfg c;
    bool bound, have_exe;
    PadAttachFn attach;
    void (*detach)(int);
    PadFindFn find;
    PadOkFn alive;
    PadMtxFn mtx;
    PadGameFn game;
    PadVisFn vis;
    uint64_t actor, next_find;
    uint32_t id;
    bool home_ok, attached, shown_was, logged_none;
    float home[3];
    int state, flags_was;
    unsigned dwell, finds, changes, moves_logged;
    uint64_t t_att;
    bool rb_logged;
} PH = {.c = {.mode = PADHIP_DEFAULT}, .shown_was = false, .flags_was = -1};

static void padhip_init(void) {
    PH.c = PAD_CFG_DEFAULT;
    const char *e;
    if ((e = sora_totk_cfg("TOTK_SORA_PADHIP")) && *e) PH.c.mode = atoi(e) < 0 ? 0 : atoi(e) > 2 ? 2 : atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_PADSNAP")) && *e) PH.c.snap = atoi(e) == 0 ? 0 : 2;
    if ((e = sora_totk_cfg("TOTK_SORA_PADBONE")) && *e) PH.c.bone = atoi(e) < 0 ? 0 : atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_PADX")) && *e) PH.c.off[0] = atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_PADY")) && *e) PH.c.off[1] = atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_PADZ")) && *e) PH.c.off[2] = atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_PADHAND")) && *e) PH.c.hand = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_PADHR")) && *e) PH.c.hr = atoi(e) < 5 ? 5 : atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_PADWR")) && *e) PH.c.wr = atoi(e) < 5 ? 5 : atoi(e);
    LOG("[padhip] mode %d (0 off, 1 events + out of the hip, 2 always), snap %d (2 = on Sora's bone %d at %d %d %d cm, the game's rotation; "
        "0 = the game's own place), hand %d (hr %d cm, wr %d cm)", PH.c.mode, PH.c.snap, PH.c.bone, PH.c.off[0], PH.c.off[1], PH.c.off[2],
        PH.c.hand, PH.c.hr, PH.c.wr);
}
static void pad_bind(void) {
    if (PH.bound) return;
    PH.bound = true;
    HMODULE exe = GetModuleHandleA(NULL);
    PH.attach = (PadAttachFn)(void *)GetProcAddress(exe, "sora_totk_attach");
    PH.detach = (void (*)(int))(void *)GetProcAddress(exe, "sora_totk_detach");
    PH.find = (PadFindFn)(void *)GetProcAddress(exe, "sora_totk_find_actor");
    PH.alive = (PadOkFn)(void *)GetProcAddress(exe, "sora_totk_actor_ok");
    PH.mtx = (PadMtxFn)(void *)GetProcAddress(exe, "sora_totk_actor_mtx");
    PH.game = (PadGameFn)(void *)GetProcAddress(exe, "sora_totk_attach_game");
    PH.vis = (PadVisFn)(void *)GetProcAddress(exe, "sora_totk_actor_vis");
    PH.have_exe = PH.attach && PH.detach && PH.find && PH.alive && PH.mtx && PH.game;
    LOG("[padhip] exe exports sora_totk_attach / _find_actor / _actor_mtx / _attach_game: %s", PH.have_exe ? "found" : "MISSING (the Pad stays hidden: NEEDS EXE RELINK)");
}
static void pad_let_go(const char *why) {
    if (PH.attached && PH.detach) PH.detach(PAD_SLOT), LOG("[padhip] the Pad back to Link's hidden hip (%s)", why);
    PH.attached = false;
}
// every world update; drawn = Sora is drawn (Link hidden), event = TotK's event flag
static void padhip_tick(bool drawn, bool event, const float feet[3]) {
    if (PH.c.mode <= 0) { if (PH.attached) pad_let_go("padhip 0"); return; }
    pad_bind();
    if (!PH.have_exe) return;
    uint64_t now = GetTickCount64();
    if (PH.actor && !PH.alive(PH.actor, PH.id)) {
        LOG("[padhip] Accessory_SupportDevice %llx went away: looking again", (unsigned long long)PH.actor);
        PH.actor = 0, PH.attached = false, PH.home_ok = false;
    }
    if (!PH.actor && now >= PH.next_find) {
        PH.next_find = now + 1000, PH.finds++;
        if (PH.find("Accessory_SupportDevice", 0, &PH.actor, &PH.id)) {
            int v = -1, inh = -1;
            if (PH.vis) PH.vis(PH.actor, PH.id, &v, &inh);
            LOG("[padhip] the Purah Pad: Accessory_SupportDevice actor %llx id %u (MC visible %d, takes Link's switch %d), %u look(s)",
                (unsigned long long)PH.actor, PH.id, v, inh, PH.finds);
            PH.state = PAD_HIP, PH.dwell = 0;
        } else if (!PH.logged_none && PH.finds >= 5) PH.logged_none = true, LOG("[padhip] no Accessory_SupportDevice in the unit pool (no Purah Pad yet in this save?)");
    }
    if (!PH.actor) return;
    // the game's own place of the Pad this update, in Link's facing frame at his feet
    float g[12], yaw = 0, rel[3];
    bool have = (PH.attached && PH.game(PAD_SLOT, g)) || (!PH.attached && PH.mtx(PH.actor, PH.id, g));
    sora_totk_link_face(&yaw);
    if (have) {
        float gp[3] = {g[3], g[7], g[11]};
        pad_to_link(gp, feet, yaw, rel);
        if (!PH.home_ok && fabsf(rel[0]) < 1.0f && rel[1] > 0.2f && rel[1] < 1.6f && fabsf(rel[2]) < 1.0f) {
            PH.home_ok = true, memcpy(PH.home, rel, sizeof rel);
            LOG("[padhip] home on Link's hip: %.0f %.0f %.0f cm from his feet (x = his left, y up, z forward); its axes x %.2f %.2f %.2f "
                "y %.2f %.2f %.2f z %.2f %.2f %.2f", rel[0] * 100, rel[1] * 100, rel[2] * 100, g[0], g[4], g[8], g[1], g[5], g[9], g[2], g[6], g[10]);
        }
    }
    PH.dwell++;
    if (have && PH.home_ok) {
        float d[3] = {rel[0] - PH.home[0], rel[1] - PH.home[1], rel[2] - PH.home[2]};
        int ns = pad_state(&PH.c, PH.state, PH.dwell, sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]));
        if (ns != PH.state) {
            LOG("[padhip] the game's Pad is %.0f cm from its hip home: %s -> %s", sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]) * 100,
                pad_state_name(PH.state), pad_state_name(ns));
            PH.state = ns, PH.dwell = 0, PH.changes++;
        }
    }
    bool show = drawn && pad_show(&PH.c, event, PH.state);
    if (show != PH.shown_was)
        LOG("[padhip] mode %d, Pad %s (event %d, %s, Sora drawn %d)", PH.c.mode, show ? "shown" : "hidden", event, pad_state_name(PH.state), drawn), PH.shown_was = show;
    if (!show) { if (PH.attached) pad_let_go(!drawn ? "Sora not drawn" : "not shown in this mode"); return; }
    bool hip = PH.c.snap == 2 && PH.state == PAD_HIP;
    float off[8] = {0, 0, 0, 0, 1, PH.c.off[0] * 0.01f, PH.c.off[1] * 0.01f, PH.c.off[2] * 0.01f};
    int fl = 1 /* SORA_ATTACH_SHOW */ | (hip ? 4 /* SORA_ATTACH_POS */ : 2 /* SORA_ATTACH_KEEP */);
    if (!PH.attach(PAD_SLOT, PH.actor, PH.id, PH.c.bone, off, fl)) { PH.attached = false; return; }
    if (fl != PH.flags_was)
        LOG("[padhip] the Pad %s", hip ? "on Sora's hip bone (its place moved, the game's rotation)" : "in the game's own place (Link's hip / hand / world)"), PH.flags_was = fl;
    if (!PH.attached) PH.t_att = now;
    PH.attached = true;
    if (!PH.rb_logged && now - PH.t_att > 1000) {   // (read back: the switch, the inherit bit, the place the model calc ended with)
        int v = -1, inh = -1;
        float m[12] = {0};
        PH.rb_logged = true;
        if (PH.vis) PH.vis(PH.actor, PH.id, &v, &inh);
        PH.mtx(PH.actor, PH.id, m);
        LOG("[padhip] read back after %llu ms: MC visible %d, takes Link's switch %d, model at %.2f %.2f %.2f (Sora's feet %.2f %.2f %.2f)",
            (unsigned long long)(now - PH.t_att), v, inh, m[3], m[7], m[11], feet[0], feet[1], feet[2]);
    }
}
static void padhip_rest(void) { pad_let_go("no world"); PH.actor = 0, PH.home_ok = false, PH.state = PAD_HIP; }
static void padhip_unload(void) { pad_let_go("driver unload"); }
#endif   // SORA_PAD_HOST
