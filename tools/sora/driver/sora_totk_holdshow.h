// Sora in TotK (Tears of the Keyblade), s328 holdshow: the items Link holds drawn on Sora. Port of Legend of Kairi's holdinv
// show (D:/SoraBotW/src/sw-a41 runtime/sora.c hold_tick :7578-7616 + runtime/linkpos.c linkpos_gear_show bits 1 + 2):
//   LoK: while Link holds inventory items (Link +0x88 = CarryBox / Item_* / Animal_Insect_*), Sora takes Link's hold pose
//   (LINK_OTHER) and the exe draws every actor within SHOW_NEAR_DIST 3 u of Link whose name starts with one of
//   "CarryBox;Item_;Animal_Insect_" (opacity 1 again: held items take hidden Link's opacity), at BotW's own place (delta 0;
//   LoK draws Sora on Link's skeleton, so Link's hands are Sora's); bit 2 logs every actor name within 2.5 u of Link once
//   per switch-on. The hold ends HOLD_OFF_N 10 frames after the slot emptied (put away / drop / throw): the items are hidden
//   with Link again (a dropped item is no longer near-and-held: TotK / BotW draw it themselves).
// Tears:
//   the hold    = TotK's carry verbs 42-46 (PreLift, Lift, Carry, PutCarriedObject, Throw) in action-state slot 1 (s328
//                 holdfix, VERIFIED: Carry 44 there while pouch materials are held) or slot 0 (VERIFIED: the drop = slot 0 45),
//                 the same signal the mimic's class "other" takes (sora_totk_mimic.h mimic_slot_verb, TOTK_SORA_MIMIC_HOLD);
//                 off HS_OFF_N updates after neither has one (LoK HOLD_OFF_N).
//   the items   = live actors (exe sora_totk_find_actors per name prefix) whose name starts with one of HS_NAMES (LoK HOLD_SHOW;
//                 TotK has no CarryBox: s328 probe, one Item_* actor per held material, up to 5) within HS_HAND_NEAR of Link's
//                 Weapon_R / Wrist_L (VERIFIED s328 p2: the held materials ride his Weapon_R; LoK's 3 u from Link would also take
//                 a dropped or a world item lying near him; without his bones that update: LoK's 3 m from his feet), nearest
//                 first, at most HS_NSLOT (an exe with 8 attach slots: 3).
//   the drawing = the attach bridge (runtime/sora_attach.h slots HS_SLOT0 ..): SORA_ATTACH_SHOW keeps each one drawn while
//                 Link is hidden (the exe's show_extra clears the item's "take my parent's hidden switch" bit, MC+0x108 bit 11,
//                 as for the Purah Pad). Mode 1 = KEEP (TotK's own place = Link's hand: LoK's literal delta 0); mode 2 = POS
//                 (TotK's place + Sora's Keyblade grip - Link's Weapon_R, one delta for all: Tears draws KH2 Sora at Link's feet
//                 in a retargeted pose, so Link's hand is not exactly Sora's; the bowshow rule, sora_totk_bow.h wthrowfit).
//   the end     = at the hold's end (or an item leaving his hand: dropped) the slot lets go. The exe's let-go then hides the
//                 item with Link; one update later an item that is alive and not in his hand gets its model switch back on
//                 (exe sora_totk_actor_show), so a dropped item lies visible on the ground (hs_back_tick). (s328 holdshow2) New
//                 items are taken only while a slot holds PreLift / Lift / Carry (hs_take_ok): never during the release, so a
//                 dropped / released item is TotK's own at once (LoK: its own place); after the hold every live item let go
//                 is switched on, even near his hand. (s328 fix328d) Only an item that was visible, or hidden only by copying
//                 hidden Link, when a slot first took it (hs_back_show; one TotK itself hid stays hidden), and a busy end
//                 (load / Mickey) with a carry verb still in a slot keeps the in-hand skip (hs_back_hold). (s328 fix328e, review328e
//                 L3) An item skipped as still in his hand stays queued (hs_back_keep) and is looked at again every update until
//                 it is taken again, leaves his hand (switched on) or the hold is over: one Link drops during Mickey no longer
//                 stays hidden on the ground.
//   the names   = LoK bit 2: every actor name within HS_LOG_NEAR 2.5 m of Link logged once per hold.
// Settings (sora_totk_cfg): TOTK_SORA_HOLDSHOW 0 / 1 / 2 (default HOLDSHOW_DEFAULT), TOTK_SORA_HOLDSHOW_NAMES (the prefix
// list, ';'). Key 0 = nothing (no read, no attach, no log line past the init line). Log "[holdshow] ...".
// TEST AIDS (never for players): TOTK_SORA_HOLDSHOW_LOG=1 (a census of every actor within 2.5 m of Link at the hold's start,
// every 3 s of it and 1 s after: name, distance, model switch + inherit bit, nearest Link bone and the item's place in that
// bone's frame; runs with the key 0 too), TOTK_SORA_HOLDSHOW_CAM=<on s>,<off s>[,<deg>[,<cm>]] (needs TOTK_SORA_CAMSET=1: the
// camera <cm> (250) from Link at <deg> (0 = in front of him, 90 = his left) looking at his chest, for front / side shots).
// Host test: tools/sora/driver/holdshow_test.c (HS_HOST). Game thread only.
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef HOLDSHOW_DEFAULT
#define HOLDSHOW_DEFAULT 2   // (s328 holdshow: 2 after the lab PASS: p4 all 5 held apples in Sora's hand, shown again on the ground after the drop; 0 = hidden with Link, as before)
#endif
// TotK's pouch materials keep BotW's Item_* names (Item_Fruit_A = Apple); bugs / lizards Animal_Insect_*; LoK's CarryBox
// (BotW's container of held items) has no TotK twin in the s328 probe (see recon/s328/S328_HELPER_HOLDSHOW.md).
// (s328 holdshow2) LoK's list means "the inventory materials" (sora.c hold_name_ok). TotK has more material names that start
// with neither: every PouchCategory Material row of TotK 1.4.3's RSDB/PouchActorInfo.Product.143.rstbl.byml.zs (VERIFIED, the
// user's romfs: 351 rows, 41 of them outside Item_ / Animal_Insect_) = Animal_Fish_*, BeeHome*, BombFruit*, ConfusionFruit*,
// ElectricalFruit, FireFruit, FldObj_Pinecone_A_01, IceFruit, LightBall_*, LightFruit, Obj_FireWoodBundle, SmokeFruit,
// SmokeFuit_Static (sic), WaterFruit. VERIFIED held from the Pouch (lab m2 / m3): LightBall_Small, FldObj_Pinecone_A_01,
// Obj_FireWoodBundle, FireFruit, BombFruit, BeeHome; with the old list they stayed hidden on Sora.
#define HS_NAMES_DEFAULT "Item_;Animal_Insect_;Animal_Fish_;BeeHome;BombFruit;ConfusionFruit;ElectricalFruit;FireFruit;FldObj_Pinecone_;" \
                         "IceFruit;LightBall_;LightFruit;Obj_FireWoodBundle;SmokeFruit;SmokeFuit_;WaterFruit"
#define HS_NAMES_CAP 400     // (s328 holdshow2) bytes for the list (the default is ~190)
#define HS_SLOT0 5           // attach slots 5 .. 9 (sora_attach.h: 0 gear's weapon, 1 padhip, 2 torch / thrown weapon, 3 bow, 4 arrow)
#define HS_NBACK (2 * HS_NSLOT)   // (s328 fix328e, review328f T2) the back queue: 5 let go at a hold end + up to 5 re-queued ones (L3)
#define HS_NSLOT 5           // TotK holds up to 5 materials, one actor each (s328 probe p2). An exe with 8 attach slots (before s328
                             // holdshow) refuses 8 and 9: 3 of them drawn there (logged once)
#define HS_HAND_NEAR 0.45f   // m: a held item is this close to Link's Weapon_R / Wrist_L (s328 p1 / p2: 0.07 .. 0.15 m); a dropped
                             // or a world item is not. Without Link's bones this update: LoK's HS_NEAR from his feet
#define HS_OFF_N 10          // LoK HOLD_OFF_N (here player updates)
#define HS_NEAR 3.0f         // LoK SHOW_NEAR_DIST (m from Link)
#define HS_LOG_NEAR 2.5f     // LoK bit 2's 2.5 u
#define HS_DELTA_CAP 0.6f    // LoK's / bowshow's cap on the hand delta (m per axis): past it = TotK's own place that update
#define HS_SCAN 5            // updates between two scans for the held items
#define HS_FIND_MAX 512      // actors per name prefix read per scan (pool order: room for every loaded Item_*)
#define HS_CAND 64           // candidates within HS_NEAR kept per scan
#define HS_SORA_GRIP (-1)    // SORA_ATTACH_GRIP: the Keyblade grip bone, the twin of Link's Weapon_R (bowshow's thrown weapon / torch)

// ================================================================== the pure part (host test: holdshow_test.c)
static bool hs_hold_verb(int v) { return v >= 42 && v <= 46; }
// the hold signal this update: a carry verb in action-state slot 1 (the hold) or slot 0 (the put-down / throw)
static bool hs_held(int v0, int v1) { return hs_hold_verb(v0) || hs_hold_verb(v1); }
// (s328 holdshow2) may the scan TAKE a new item this update? Only while a slot still holds PreLift / Lift / Carry (42-44): once
// the release runs (45 PutCarriedObject / 46 Throw, or the latch's tail with no verb) no item comes INTO Link's hand. Lab m1:
// a dropped fairy (Animal_Insect_F) flew past his hand 0.3 s after the drop, was taken again (drawn 0.31 m above Sora's grip)
// and let go at the hold's end inside HS_HAND_NEAR, so it stayed hidden (switch 0) for good. LoK draws a released item at its
// own place (delta 0) for HOLD_OFF_N frames, then leaves it to BotW: leaving it to TotK at once looks the same.
static bool hs_take_ok(int v0, int v1) { return (v0 >= 42 && v0 <= 44) || (v1 >= 42 && v1 <= 44); }

// LoK hold_tick's latch: on at once, off after HS_OFF_N updates without the hold. 1 = on, 2 = off, 0 = no change.
typedef struct { bool on; int off_n; } HsLatch;
static int hs_latch_step(HsLatch *l, bool held, bool off_now) {
    if (off_now) {
        bool was = l->on;
        l->on = false, l->off_n = 0;
        return was ? 2 : 0;
    }
    if (held) {
        l->off_n = 0;
        if (l->on) return 0;
        l->on = true;
        return 1;
    }
    if (l->on && ++l->off_n >= HS_OFF_N) {
        l->on = false, l->off_n = 0;
        return 2;
    }
    return 0;
}

// LoK linkpos.c show_match: does n start with one of list's ';'-separated prefixes (empty parts skipped)?
static bool hs_name_ok(const char *list, const char *n) {
    if (!list || !n) return false;
    for (const char *p = list; *p;) {
        const char *e = strchr(p, ';');
        size_t len = e ? (size_t)(e - p) : strlen(p);
        if (len && !strncmp(n, p, len)) return true;
        p += len + (e ? 1 : 0);
    }
    return false;
}

// the k nearest of n candidates within lim (dist < 0 = not a candidate): their indices into out, nearest first; the count
static int hs_pick(const float *dist, int n, float lim, int k, int *out) {
    int m = 0;
    for (int i = 0; i < n; i++) {
        if (!(dist[i] >= 0 && dist[i] <= lim)) continue;
        int j = m < k ? m++ : k;   // (j == k: only if nearer than the last kept)
        if (j == k && !(dist[i] < dist[out[k - 1]])) continue;
        if (j == k) j = k - 1;
        while (j > 0 && dist[out[j - 1]] > dist[i]) out[j] = out[j - 1], j--;
        out[j] = i;
    }
    return m;
}

// The slot cap after the bridge refused our attach of slot index k (exe slot HS_SLOT0 + k). An exe from before s328 holdshow
// has 8 attach slots and refuses 8 and 9: then the cap drops to k for the rest of the run. But sora_totk_attach also returns 0
// for an actor that just went away (runtime/sora_attach_win.c: id mismatch / unreadable), so the cap drops only when the actor
// is still valid right after the refusal (alive = exe sora_totk_actor_mtx succeeds); a gone actor is just skipped
// (review328c L5).
static int hs_cap_refused(int k, int cap, bool alive) {
    return alive && HS_SLOT0 + k >= 8 && k < cap ? k : cap;
}

// (s328 fix328d, review328d L3) Switch an item back on after the hold? Its model switch (MC+0x9c) + inherit bit (MC+0x108 bit
// 11) as they were when a slot TOOK it (before our attach shows it): visible (1) = yes; hidden only because it copies its
// hidden parent (0 + inherit 1: in Link's hand) = yes; hidden by TotK itself (0 + inherit 0: a display / event item, an NPC's
// prop picked by the 3 m no-bones fallback) = no, TotK keeps it hidden. Not read (< 0: an exe without sora_totk_actor_vis,
// a failed read) = yes, as before. LoK never needs this: its opacity hook only overrides while the hold is shown, so BotW's
// own value is back the frame it stops; here the switch is written and stays.
// VERIFIED s328 holdshow2 census (hold start): held pouch items read switch 1 inherit 1.
static bool hs_back_show(int vis, int inh) {
    if (vis < 0 || inh < 0) return true;
    return vis != 0 || inh != 0;
}
// (s328 fix328d, review328d L4) the "hold" hs_back_tick gets: the latch, or a carry verb still in a slot. A busy end (a load /
// Mickey) forces the latch off while Link may still hold the items: those stay his (TotK copies his switch to them).
static bool hs_back_hold(bool latch_on, int v0, int v1) { return latch_on || hs_held(v0, v1); }
// (s328 fix328e, review328e L3) an item let go but still in Link's hand while that hold lasts: keep it queued (looked at again next
// update) instead of dropping it: before, nothing looked at it again, so one he dropped while the latch stayed off (Mickey) lay
// hidden on the ground (the exe's let-go left it switch 0 with the inherit bit, and no parent any more)
static bool hs_back_keep(bool hold, float d) { return hold && d <= HS_HAND_NEAR; }
// (s328 fix328e) where a let-go item a goes in the back queue (n entries): its own slot k when free (or already a), else the first
// free entry (a re-queued item from another slot may sit in k), else k (the queue is full: the oldest there is lost)
static int hs_back_slot(const uint64_t *back, int n, uint64_t a, int k) {
    if (!back[k] || back[k] == a) return k;
    for (int i = 0; i < n; i++) if (!back[i] || back[i] == a) return i;
    return k;
}
// (s328 fix328e, review328f T2) hs_let's queue step, pure: item a / id let go from slot k goes in the back queue (n entries) at
// hs_back_slot's entry, or nowhere (queue false: a gone actor / one the bridge refused). Returns the entry used, -1 = none.
static int hs_back_put(uint64_t *back, uint32_t *bid, int n, uint64_t a, uint32_t id, int k, bool queue) {
    if (!queue || !a) return -1;
    int b = hs_back_slot(back, n, a, k);
    back[b] = a, bid[b] = id;
    return b;
}

// Each item's switch at its first take this hold (a let go + retake keeps the first: by then the exe's let-go rewrote it).
// Small ring keyed by actor + id; cleared at a load. (s328 fix328e, review328e L4) A full ring never overwrites the record of
// an item still in a slot or in the back queue (live[]: nl actor + id pairs): those are skipped; only if all 16 are live
// (never: 5 slots + HS_NBACK 10 queued = 15) the oldest goes.
#define HS_NORIG 16
typedef struct { uint64_t a; uint32_t id; int vis, inh; } HsOrig;
static int hs_orig_find(const HsOrig *t, uint64_t a, uint32_t id) {
    for (int i = 0; i < HS_NORIG; i++) if (t[i].a == a && t[i].id == id && a) return i;
    return -1;
}
// store (a, id) -> (vis, inh) unless known; *ring = the next slot to overwrite. Returns its index.
static int hs_orig_put(HsOrig *t, int *ring, uint64_t a, uint32_t id, int vis, int inh, const uint64_t *la, const uint32_t *li, int nl) {
    int i = hs_orig_find(t, a, id);
    if (i >= 0) return i;
    for (int j = 0; j < HS_NORIG && i < 0; j++) if (!t[j].a) i = j;
    for (int n = 0; n < HS_NORIG && i < 0; n++) {   // (fix328e L4: the ring's next one that is not live)
        int r = *ring;
        bool live = false;
        for (int j = 0; j < nl && !live; j++) live = la[j] == t[r].a && li[j] == t[r].id;
        *ring = (*ring + 1) % HS_NORIG;
        if (!live) i = r;
    }
    if (i < 0) i = *ring, *ring = (*ring + 1) % HS_NORIG;
    t[i].a = a, t[i].id = id, t[i].vis = vis, t[i].inh = inh;
    return i;
}

// SORA_ATTACH_POS's offset (Sora's facing frame, metres) that puts the game's place, game[], at Sora's bone with the same
// offset it has from Link's bone lbone[] (bowshow's bw_pos_off: the inverse of runtime/sora_attach_win.c's turn by face).
// false = a delta past HS_DELTA_CAP on an axis (a bad bone read): TotK's own place (KEEP) that update.
static bool hs_pos_off(const float game[3], const float lbone[3], float face, float off[8]) {
    float d[3] = {game[0] - lbone[0], game[1] - lbone[1], game[2] - lbone[2]}, s = sinf(face), c = cosf(face);
    memset(off, 0, sizeof(float) * 8);
    off[4] = 1;
    if (!(fabsf(d[0]) < HS_DELTA_CAP && fabsf(d[1]) < HS_DELTA_CAP && fabsf(d[2]) < HS_DELTA_CAP)) return false;
    off[5] = c * d[0] - s * d[2], off[6] = d[1], off[7] = s * d[0] + c * d[2];
    return true;
}
static float hs_dist3(const float a[3], const float b[3]) {
    float x = a[0] - b[0], y = a[1] - b[1], z = a[2] - b[2];
    return sqrtf(x * x + y * y + z * z);
}

#ifndef HS_HOST
// ================================================================== the game side (sora_totk.c: LOG, sora_totk_cfg, the mimic's
// Link bones g_mlb / g_mjn / MI, verb_name, g_mimic_verb1)
typedef int (*HsAttachFn)(int, uint64_t, uint32_t, int, const float *, int);
typedef int (*HsFindsFn)(const char *, uint64_t *, uint32_t *, char (*)[48], int);
static struct {
    bool bound;
    HsAttachFn attach;
    void (*detach)(int);
    int (*game)(int, float *);
    int (*mtx)(uint64_t, uint32_t, float *);
    HsFindsFn finds;
    int (*vis)(uint64_t, uint32_t, int *, int *);
    int (*show)(uint64_t, uint32_t, int);
    int (*bname)(int, char *, int);
    int (*bones)(float *, int);
    void (*cam)(int, const double *, const double *, float);
} HSX;
static int g_hs_mode = HOLDSHOW_DEFAULT, g_hs_log;
static char g_hs_names[HS_NAMES_CAP] = HS_NAMES_DEFAULT;
static double g_hs_cam_on = -1, g_hs_cam_off = -1, g_hs_cam_deg, g_hs_cam_cm = 250;
static struct {
    HsLatch l;
    uint64_t actor[HS_NSLOT];
    uint32_t id[HS_NSLOT];
    char name[HS_NSLOT][48];
    bool pos[HS_NSLOT];
    int scan, cap;                       // cap: the slots this exe takes (HS_NSLOT until one past 7 is refused)
    uint64_t back[HS_NBACK];             // let go last update: its model switch back on when it is no longer in Link's hand
    uint32_t back_id[HS_NBACK];
    HsOrig orig[HS_NORIG];               // (s328 fix328d L3) each item's switch when first taken
    int orig_ring;
    double t0, census_at;
    bool cam;
    unsigned holds, shown, census_n, backs, keeps;
} HS = {.cap = HS_NSLOT};

static void hs_bind(void) {
    if (HSX.bound) return;
    HSX.bound = true;
    HMODULE exe = GetModuleHandleA(NULL);
    HSX.attach = (HsAttachFn)(void *)GetProcAddress(exe, "sora_totk_attach");
    HSX.detach = (void (*)(int))(void *)GetProcAddress(exe, "sora_totk_detach");
    HSX.game = (int (*)(int, float *))(void *)GetProcAddress(exe, "sora_totk_attach_game");
    HSX.mtx = (int (*)(uint64_t, uint32_t, float *))(void *)GetProcAddress(exe, "sora_totk_actor_mtx");
    HSX.finds = (HsFindsFn)(void *)GetProcAddress(exe, "sora_totk_find_actors");
    HSX.vis = (int (*)(uint64_t, uint32_t, int *, int *))(void *)GetProcAddress(exe, "sora_totk_actor_vis");
    HSX.show = (int (*)(uint64_t, uint32_t, int))(void *)GetProcAddress(exe, "sora_totk_actor_show");
    HSX.bname = (int (*)(int, char *, int))(void *)GetProcAddress(exe, "sora_totk_link_bone_name");
    HSX.bones = (int (*)(float *, int))(void *)GetProcAddress(exe, "sora_totk_link_bones");
    HSX.cam = (void (*)(int, const double *, const double *, float))(void *)GetProcAddress(exe, "sora_totk_camera_set");
}

static void holdshow_init(void) {
    const char *e;
    if ((e = sora_totk_cfg("TOTK_SORA_HOLDSHOW")) && *e) g_hs_mode = atoi(e) < 0 ? 0 : atoi(e) > 2 ? 2 : atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_HOLDSHOW_NAMES")) && *e) snprintf(g_hs_names, sizeof g_hs_names, "%s", e);
    if ((e = sora_totk_cfg("TOTK_SORA_HOLDSHOW_LOG")) && *e) g_hs_log = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_HOLDSHOW_CAM")) && *e) {
        double a = -1, b = -1, deg = 0, cm = 250;
        if (sscanf(e, "%lf,%lf,%lf,%lf", &a, &b, &deg, &cm) >= 2 && b > a) g_hs_cam_on = a, g_hs_cam_off = b, g_hs_cam_deg = deg, g_hs_cam_cm = cm < 50 ? 50 : cm;
    }
    if (g_hs_mode || g_hs_log || g_hs_cam_on >= 0) hs_bind();
    LOG("[holdshow] %d (%s; TOTK_SORA_HOLDSHOW, default %d), names \"%s\"%s%s", g_hs_mode,
        g_hs_mode == 2 ? "the items Link holds drawn in Sora's hand" : g_hs_mode ? "the items Link holds drawn where TotK holds them" : "off: hidden with Link, as before",
        HOLDSHOW_DEFAULT, g_hs_names, g_hs_log ? "; TEST AID census on" : "", g_hs_cam_on >= 0 ? "; TEST AID camera on" : "");
    if (g_hs_mode && !(HSX.attach && HSX.detach && HSX.mtx && HSX.finds))
        LOG("[holdshow] exe exports sora_totk_attach / _detach / _actor_mtx / _find_actors MISSING: nothing drawn (NEEDS EXE RELINK)");
}

// Link's bone by TotK name (alt when missing), world place: the mimic's read of this update while it draws Link's pose, else
// our own read (exe sora_totk_link_bones, at most once an update)
static bool hs_link_bone(const char *name, const char *alt, float out[3]) {
    static float own[MIMIC_LINK_MAX * 16];
    static unsigned own_upd;
    static int own_n;
    const float *lb = g_mlb;
    int n = g_mjn;
    if (MI.cls == MC_NONE) {
        unsigned u = sora_totk_updates();
        if (own_upd != u || !own_n) own_upd = u, own_n = HSX.bones ? HSX.bones(own, MIMIC_LINK_MAX) : 0;
        lb = own, n = own_n > MIMIC_LINK_MAX ? MIMIC_LINK_MAX : own_n;
    }
    int b = sora_totk_link_bone_index(name);
    if ((b < 0 || b >= n) && alt) b = sora_totk_link_bone_index(alt);
    if (b < 0 || b >= n || n <= 0 || n > MIMIC_LINK_MAX) return false;
    for (int i = 0; i < 3; i++) out[i] = lb[b * 16 + 12 + i];
    return isfinite(out[0]) && isfinite(out[1]) && isfinite(out[2]);
}
// Link's hands this update: [0] Weapon_R (Wrist_R), [1] Wrist_L. s328 p2: all 5 held materials ride Weapon_R (their place in its
// frame stayed within 1 mm from 17.6 to 23.6 s); p1: 2 items, nearest bones a right and a left finger (~9 cm)
static int hs_hands(float h[2][3]) {
    int n = 0;
    if (hs_link_bone("Weapon_R", "Wrist_R", h[n])) n++;
    if (hs_link_bone("Wrist_L", NULL, h[n])) n++;
    return n;
}

// (s328 fix328e, review328f T2) queue = false: not queued at all (a gone actor / one the bridge refused: as before fix328e,
// whose `hs_let(k), HS.back[k] = 0` dropped the entry it had just made at k; since fix328e the entry may be another one, and
// clearing k dropped ANOTHER item's entry). Returns the queue entry used, -1 = none.
static int hs_let(int k, const char *why, bool queue) {
    if (!HS.actor[k]) return -1;
    if (HSX.detach) HSX.detach(HS_SLOT0 + k);
    LOG("[holdshow] slot %d: %s let go (%s)", HS_SLOT0 + k, HS.name[k], why);
    int b = hs_back_put(HS.back, HS.back_id, HS_NBACK, HS.actor[k], HS.id[k], k, queue);   // (fix328e L3: a re-queued item may sit in k)
    HS.actor[k] = 0, HS.name[k][0] = 0, HS.pos[k] = false;
    return b;
}
static void hs_let_all(const char *why) {
    for (int k = 0; k < HS_NSLOT; k++) hs_let(k, why, true);
}
// The exe's let-go (runtime/sora_host_win.c xshow_back) sets the item's "take my parent's switch" bit back and its model switch
// to hidden while Link is hidden: right for an item still in his hand (it copies hidden Link again), wrong for one he dropped
// (no parent any more: it would stay hidden on the ground). One update later: an item that is alive and NOT in his hand gets
// its switch back on (exe sora_totk_actor_show); one in his hand is left to its parent. (s328 holdshow2) Once the hold is over
// (hold false: the latch is off) nothing rides his hand any more: every live item let go is switched on, near his hand or not
// (lab m1: the released fairy hovered 0.39 m from his hand at the hold's end and stayed hidden). A parented item takes its
// parent's switch again from TotK itself (MC+0x108 bit 11, s328 holdshow p1), so this never shows one Link still holds.
static void hs_back_tick(const float hands[2][3], int nh, const float feet[3], bool hold) {
    for (int k = 0; k < HS_NBACK; k++) {
        if (!HS.back[k]) continue;
        uint64_t a = HS.back[k];
        uint32_t id = HS.back_id[k];
        HS.back[k] = 0;
        bool held = false;
        for (int j = 0; j < HS_NSLOT; j++) held |= HS.actor[j] == a && HS.id[j] == id;   // (taken again this update)
        float m[12];
        int oi = hs_orig_find(HS.orig, a, id);
        if (held) continue;
        if (!HSX.show || !HSX.mtx || !HSX.mtx(a, id, m)) {
            if (oi >= 0) HS.orig[oi].a = 0;
            continue;
        }
        float pp[3] = {m[3], m[7], m[11]}, d = 99;
        for (int h = 0; h < nh; h++) if (hs_dist3(pp, hands[h]) < d) d = hs_dist3(pp, hands[h]);
        if (!nh) d = hs_dist3(pp, feet) > HS_NEAR ? 99 : 0;
        if (hs_back_keep(hold, d)) {   // (still his: its first switch stays stored for a retake; fix328e L3: and looked at again)
            HS.back[k] = a, HS.back_id[k] = id;   // (k was emptied above)
            continue;
        }
        int vis = -1, inh = -1, ov = oi >= 0 ? HS.orig[oi].vis : -1, oh = oi >= 0 ? HS.orig[oi].inh : -1;
        if (oi >= 0) HS.orig[oi].a = 0;
        if (HSX.vis) HSX.vis(a, id, &vis, &inh);
        if (!hs_back_show(ov, oh)) {   // (s328 fix328d L3) TotK hid it before we took it: leave it hidden
            if (vis == 1) HSX.show(a, id, 0);   // (the exe's let-go writes switch 1 when Link is shown, sora_host_win.c xshow_back)
            HS.keeps++;
            LOG("[holdshow] actor %llx id %u let go (%.2f m from Link's hand): left hidden, as TotK had it when taken (switch 0, inherit 0; now %d%s)",
                (unsigned long long)a, id, d > 90 ? -1.0 : d, vis, vis == 1 ? ", set back to 0" : "");
            continue;
        }
        HSX.show(a, id, 1), HS.backs++;
        LOG("[holdshow] actor %llx id %u let go out of Link's hand (%.2f m from it): its model switch on again (was %d, inherit %d; when taken %d, %d)",
            (unsigned long long)a, id, d > 90 ? -1.0 : d, vis, inh, ov, oh);
    }
}

// (TEST AID) every actor within HS_LOG_NEAR of Link (and every held-name actor within rad): name, distance, model switch,
// nearest Link bone + the place in its frame
static void hs_census(const char *when, const float feet[3], float rad) {
    static uint64_t fa[1024];
    static uint32_t fi[1024];
    static char fn[1024][48];
    static float lb[MIMIC_LINK_MAX * 16];
    if (!HSX.finds || !HSX.mtx) return;
    int n = HSX.finds("_", fa, fi, fn, 1024), nb = HSX.bones ? HSX.bones(lb, MIMIC_LINK_MAX) : 0, nnear = 0;
    if (nb > MIMIC_LINK_MAX) nb = MIMIC_LINK_MAX;
    HS.census_n++;
    for (int i = 0; i < n; i++) {
        float m[12];
        if (!HSX.mtx(fa[i], fi[i], m)) continue;
        float pp[3] = {m[3], m[7], m[11]}, d = hs_dist3(pp, feet);
        if (d > HS_LOG_NEAR && !(d <= rad && hs_name_ok(g_hs_names, fn[i]))) continue;
        nnear++;
        int vis = -1, inh = -1, bb = -1;
        if (HSX.vis) HSX.vis(fa[i], fi[i], &vis, &inh);
        float bd = 1e9f;
        for (int b = 0; b < nb; b++) {
            const float *B = lb + b * 16;
            float bp[3] = {B[12], B[13], B[14]}, x = hs_dist3(pp, bp);
            if (x < bd) bd = x, bb = b;
        }
        char bn[48] = "?";
        float loc[3] = {0, 0, 0};
        if (bb >= 0) {
            const float *B = lb + bb * 16;   // (column-major 4x4: axes 0..2 / 4..6 / 8..10, place 12..14)
            float r[3] = {pp[0] - B[12], pp[1] - B[13], pp[2] - B[14]};
            for (int a = 0; a < 3; a++) loc[a] = r[0] * B[a * 4] + r[1] * B[a * 4 + 1] + r[2] * B[a * 4 + 2];
            if (HSX.bname) HSX.bname(bb, bn, sizeof bn);
        }
        LOG("[holdshow] TEST AID census %s: %s actor %llx id %u %.2f m from Link (%.2f %.2f %.2f), switch %d inherit %d, nearest Link bone %d %s "
            "%.3f m (in its frame %.3f %.3f %.3f)", when, fn[i], (unsigned long long)fa[i], fi[i], d, pp[0], pp[1], pp[2], vis, inh, bb, bn, bd,
            loc[0], loc[1], loc[2]);
    }
    LOG("[holdshow] TEST AID census %s: %d of %d named actors (within %.1f m, held names within %.1f m), world %.2f s, slot verbs %d %s / %d %s",
        when, nnear, n, HS_LOG_NEAR, rad, sora_totk_world_s(), sora_totk_verb(), verb_name(sora_totk_verb()), g_mimic_verb1, verb_name(g_mimic_verb1));
}

// LoK bit 2: the actor names within HS_LOG_NEAR of Link, once per hold
static void hs_names_near(const float feet[3]) {
    static uint64_t fa[1024];
    static uint32_t fi[1024];
    static char fn[1024][48];
    if (!HSX.finds || !HSX.mtx) return;
    int n = HSX.finds("_", fa, fi, fn, 1024), k = 0;
    char line[600] = "";
    for (int i = 0; i < n; i++) {
        float m[12];
        if (!HSX.mtx(fa[i], fi[i], m)) continue;
        float pp[3] = {m[3], m[7], m[11]}, d = hs_dist3(pp, feet);
        if (d > HS_LOG_NEAR || strstr(line, fn[i])) continue;
        size_t L = strlen(line);
        if (L + strlen(fn[i]) + 12 < sizeof line) snprintf(line + L, sizeof line - L, "%s%s %.2f", k ? ", " : "", fn[i], d), k++;
    }
    LOG("[holdshow] names near Link (%.1f m): %s", HS_LOG_NEAR, k ? line : "none");
}

// (TEST AID) the camera in front of / beside Link for shots
static void hs_cam_tick(const float feet[3]) {
    if (g_hs_cam_on < 0 || !HSX.cam) return;
    double t = sora_totk_world_s();
    if (t >= g_hs_cam_on && t < g_hs_cam_off) {
        float yaw = 0;
        sora_totk_link_face(&yaw);
        double a = yaw + g_hs_cam_deg * 0.0174533, r = g_hs_cam_cm / 100.0;
        double eye[3] = {feet[0] + sin(a) * r, feet[1] + 1.5, feet[2] + cos(a) * r}, tg[3] = {feet[0], feet[1] + 1.2, feet[2]};
        HSX.cam(1, eye, tg, 0);
        if (!HS.cam) HS.cam = true, LOG("[holdshow] TEST AID camera on at world %.2f s: %.0f deg from Link's front, %.0f cm", t, g_hs_cam_deg, g_hs_cam_cm);
    } else if (HS.cam) {
        HSX.cam(0, NULL, NULL, 0), HS.cam = false;
        LOG("[holdshow] TEST AID camera off at world %.2f s", t);
    }
}

// an actor's place for the pick: the game's own (sora_totk_attach_game) while it is in one of our slots (the model is moved
// to Sora's hand then), else its model matrix
static bool hs_place(uint64_t a, uint32_t id, float out[3]) {
    float m[12];
    for (int k = 0; k < HS_NSLOT; k++)
        if (HS.actor[k] == a && HS.id[k] == id && HSX.game && HSX.game(HS_SLOT0 + k, m)) {
            out[0] = m[3], out[1] = m[7], out[2] = m[11];
            return true;
        }
    if (!HSX.mtx(a, id, m)) return false;
    out[0] = m[3], out[1] = m[7], out[2] = m[11];
    return true;
}

// after mimic_tick (Link's bones read this update) + bow_tick: v0 = the slot 0 verb, shown = Sora drawn, busy = a load / Mickey
static void holdshow_tick(int v0, bool shown, bool busy, const float feet[3]) {
    if (!g_hs_mode && !g_hs_log && g_hs_cam_on < 0) return;
    hs_cam_tick(feet);
    double t = sora_totk_world_s();
    float hands[2][3];
    bool backs = false;
    for (int k = 0; k < HS_NBACK; k++) backs |= HS.back[k] != 0;
    int nh = g_hs_mode && (HS.l.on || backs || hs_held(v0, g_mimic_verb1)) ? hs_hands(hands) : 0;   // (no bone read outside a hold)
    if (g_hs_mode && backs) hs_back_tick(hands, nh, feet, hs_back_hold(HS.l.on, v0, g_mimic_verb1));   // (s328 fix328d L4)
    int ev = hs_latch_step(&HS.l, hs_held(v0, g_mimic_verb1), busy);
    if (ev == 1) {
        HS.t0 = t, HS.holds++, HS.scan = 0;
        LOG("[holdshow] on: Link holds (slot verbs %d %s / %d %s) at world %.2f s%s", v0, verb_name(v0), g_mimic_verb1, verb_name(g_mimic_verb1), t,
            g_hs_mode ? ": the held items are drawn" : "");
        if (g_hs_mode) hs_names_near(feet);
        if (g_hs_log) hs_census("hold start", feet, HS_LOG_NEAR), HS.census_at = t + 1;
    } else if (ev == 2) {
        LOG("[holdshow] off after %.2f s at world %.2f s (verbs %d %s / %d %s)", t - HS.t0, t, v0, verb_name(v0), g_mimic_verb1, verb_name(g_mimic_verb1));
        hs_let_all("the hold ended");
        if (g_hs_log) HS.census_at = t + 1;
    }
    if (g_hs_log && HS.census_at > 0 && t >= HS.census_at) {
        hs_census(HS.l.on ? "holding" : "after the hold", feet, HS.l.on ? HS_LOG_NEAR : 8.0f);
        HS.census_at = HS.l.on ? t + 3 : 0;
    }
    if (!g_hs_mode || !HSX.attach || !HSX.mtx || !HSX.finds) return;
    bool any = false;
    for (int k = 0; k < HS_NSLOT; k++) any |= HS.actor[k] != 0;
    if (!HS.l.on || !shown) {
        if (any) hs_let_all(!shown ? "Sora not drawn" : "no hold");
        return;
    }
    // the slots' actors still alive? (a put-away item goes away: let go at once)
    for (int k = 0; k < HS_NSLOT; k++) {
        float m[12];
        if (HS.actor[k] && !HSX.mtx(HS.actor[k], HS.id[k], m)) hs_let(k, "gone", false), HS.scan = 0;
    }
    if (--HS.scan <= 0) {   // the nearest matching actors in Link's hand (no bones: within HS_NEAR of his feet, LoK)
        HS.scan = HS_SCAN;
        static uint64_t ca[HS_CAND];
        static uint32_t ci[HS_CAND];
        static char cn[HS_CAND][48];
        static float cd[HS_CAND];
        static uint64_t ta[HS_FIND_MAX];
        static uint32_t ti[HS_FIND_MAX];
        static char tn[HS_FIND_MAX][48];
        float lim = nh ? HS_HAND_NEAR : HS_NEAR;
        int nc = 0;
        for (const char *p = g_hs_names; *p;) {   // (one pool walk per prefix; strstr in the exe, prefix here)
            const char *e = strchr(p, ';');
            size_t len = e ? (size_t)(e - p) : strlen(p);
            char pre[48];
            if (len && len < sizeof pre) {
                memcpy(pre, p, len), pre[len] = 0;
                int got = HSX.finds(pre, ta, ti, tn, HS_FIND_MAX);
                for (int i = 0; i < got && nc < HS_CAND; i++) {
                    float pp[3];
                    if (!hs_name_ok(g_hs_names, tn[i]) || !hs_place(ta[i], ti[i], pp)) continue;
                    bool dup = false;
                    for (int j = 0; j < nc; j++) dup |= ca[j] == ta[i] && ci[j] == ti[i];
                    float d = nh ? 99 : hs_dist3(pp, feet);
                    for (int h = 0; h < nh; h++) if (hs_dist3(pp, hands[h]) < d) d = hs_dist3(pp, hands[h]);
                    if (dup || d > lim) continue;
                    ca[nc] = ta[i], ci[nc] = ti[i], cd[nc] = d;
                    memcpy(cn[nc], tn[i], sizeof cn[nc]);
                    nc++;
                }
            }
            p += len + (e ? 1 : 0);
        }
        int pick[HS_NSLOT], np = hs_pick(cd, nc, lim, HS.cap, pick);
        for (int k = 0; k < HS_NSLOT; k++) {   // (a slot whose actor is no longer picked lets go)
            bool keep = false;
            for (int j = 0; j < np && HS.actor[k]; j++) keep |= ca[pick[j]] == HS.actor[k] && ci[pick[j]] == HS.id[k];
            if (HS.actor[k] && !keep) hs_let(k, "left Link's hand", true);
        }
        bool take = hs_take_ok(v0, g_mimic_verb1);   // (s328 holdshow2: no new item during the release)
        for (int j = 0; j < np && take; j++) {
            int i = pick[j], have = -1, fr = -1;
            for (int k = 0; k < HS.cap; k++) {
                if (HS.actor[k] == ca[i] && HS.id[k] == ci[i]) have = k;
                if (!HS.actor[k] && fr < 0) fr = k;
            }
            if (have >= 0 || fr < 0) continue;
            HS.actor[fr] = ca[i], HS.id[fr] = ci[i], HS.pos[fr] = false;
            snprintf(HS.name[fr], sizeof HS.name[fr], "%s", cn[i]);
            HS.shown++;
            int ov = -1, oh = -1, oi = hs_orig_find(HS.orig, ca[i], ci[i]);   // (s328 fix328d L3: its switch before our attach shows it)
            if (oi >= 0) ov = HS.orig[oi].vis, oh = HS.orig[oi].inh;
            else {
                if (!HSX.vis || !HSX.vis(ca[i], ci[i], &ov, &oh)) ov = oh = -1;
                uint64_t la[HS_NSLOT + HS_NBACK];
                uint32_t li[HS_NSLOT + HS_NBACK];
                int nl = 0;
                for (int k = 0; k < HS_NSLOT; k++)   // (fix328e L4: the records still needed)
                    if (HS.actor[k]) la[nl] = HS.actor[k], li[nl++] = HS.id[k];
                for (int k = 0; k < HS_NBACK; k++)
                    if (HS.back[k]) la[nl] = HS.back[k], li[nl++] = HS.back_id[k];
                hs_orig_put(HS.orig, &HS.orig_ring, ca[i], ci[i], ov, oh, la, li, nl);
            }
            LOG("[holdshow] slot %d: %s (%.2f m from %s) drawn %s (switch %d inherit %d%s)", HS_SLOT0 + fr, cn[i], cd[i], nh ? "Link's hand" : "Link",
                g_hs_mode == 2 ? "in Sora's hand" : "where TotK holds it", ov, oh, oi >= 0 ? ", as first taken" : "");
        }
    }
    // mode 2: TotK's place + Sora's grip - Link's Weapon_R (one delta for every item: they ride his right hand, s328 p2)
    float face = 0;
    sora_totk_link_face(&face);
    for (int k = 0; k < HS_NSLOT; k++) {
        if (!HS.actor[k]) continue;
        float off[8] = {0, 0, 0, 0, 1, 0, 0, 0}, g[12];
        int fl = 1 /* SORA_ATTACH_SHOW */ | 2 /* SORA_ATTACH_KEEP */;
        if (g_hs_mode == 2 && nh && HSX.game && HSX.game(HS_SLOT0 + k, g)) {   // (the game's place of the last move; first update KEEP)
            float gp[3] = {g[3], g[7], g[11]};
            if (hs_pos_off(gp, hands[0], face, off)) fl = 1 | 4 /* SORA_ATTACH_POS */;
        }
        if (HS.pos[k] != (fl == 5)) {
            static unsigned said;
            if (said++ < 24) LOG("[holdshow] slot %d: %s %s (offset %.3f %.3f %.3f m)", HS_SLOT0 + k, HS.name[k], fl == 5 ? "in Sora's hand (grip)" : "TotK's own place",
                                 off[5], off[6], off[7]);
            HS.pos[k] = fl == 5;
        }
        if (HSX.attach(HS_SLOT0 + k, HS.actor[k], HS.id[k], HS_SORA_GRIP, off, fl)) continue;
        float am[12];
        bool alive = HSX.mtx(HS.actor[k], HS.id[k], am) != 0;   // (review328c L5: refused a live actor, or did it just go away?)
        int cap = hs_cap_refused(k, HS.cap, alive);
        if (cap != HS.cap) {   // (an exe from before s328 holdshow: 8 attach slots)
            HS.cap = cap;
            LOG("[holdshow] this exe has %d attach slots: %d held items drawn (all 5 with the s328 holdshow exe, SORA_ATTACH_SLOTS 12)", HS_SLOT0 + k, k);
        }
        if (alive) hs_let(k, "the bridge refused it", false);
        else hs_let(k, "gone", false), HS.scan = 0;   // (as the "still alive?" check above)
    }
}
static void holdshow_rest(void) {   // (a load / no world)
    if (HS.l.on) LOG("[holdshow] off (no world)");
    HS.l.on = false, HS.l.off_n = 0;
    hs_let_all("load");
    for (int k = 0; k < HS_NBACK; k++) HS.back[k] = 0;   // (no world: the pointers are not used across a load)
    memset(HS.orig, 0, sizeof HS.orig), HS.orig_ring = 0;
    if (HS.cam && HSX.cam) HSX.cam(0, NULL, NULL, 0), HS.cam = false;
}
static void holdshow_unload(void) {
    hs_let_all("unload");
    if (HS.cam && HSX.cam) HSX.cam(0, NULL, NULL, 0), HS.cam = false;
    if (g_hs_mode || g_hs_log)
        LOG("[holdshow] summary: %u holds, %u items drawn, %u switched on again after a drop, %u left hidden (TotK's), %u census lines", HS.holds, HS.shown,
            HS.backs, HS.keeps, HS.census_n);
}
#endif
