// Host test of tools/sora/driver/sora_totk_netgear_core.h (s337 tgear: a friend's held TotK weapon on his Sora, Duet D5 5B):
// the want rule, the grip in the world (checked against LoK's own ngear_rows numbers, vendored sora_net_gear_core.h), the
// actor's state machine, the body servo, and LoK's NET_GEAR wire with TotK actor names. No game.
// Build + run: sh tools/sora/driver/netgear_test.sh [out dir]
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "sora_totk_netgear_core.h"
#include "sora_attach.h"            // (runtime/: sora_attach_mtx, the local Sora's weapon matrix)
#include "sora_net_gear_core.h"     // (LoK, vendored: ngear_local / ngear_hand / ngear_rows + the NET_GEAR wire)

static int g_fail, g_n;
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
static float frand(void) { return (float)rand() / (float)RAND_MAX * 2.0f - 1.0f; }

int main(void) {
    // ---- 1. tng_want (LoK ngd_pick's rule)
    CHECK(tng_want(true, 0, "Weapon_Sword_167", true) != NULL, "want: base Sora holding a known weapon");
    CHECK(!tng_want(false, 0, "Weapon_Sword_167", true), "key 0: nothing");
    CHECK(!tng_want(true, 1, "Weapon_Sword_167", true), "a Drive Form body: nothing (LoK: body 0 / 7 only)");
    CHECK(!tng_want(true, 8, "Weapon_Sword_167", true), "Mickey: nothing");
    {   // a bone pose frame: the actor stays (no churn, s337 r2), only its model is shrunk to nothing
        float at[3] = {1, 2, 3}, m[12];
        tng_hidden_mtx(at, m);
        CHECK(m[0] == 1e-4f && m[5] == 1e-4f && m[10] == 1e-4f && m[1] == 0 && m[4] == 0 && m[3] == 1 && m[7] == 2 && m[11] == 3, "hidden frame: 1/10000 at his feet");
    }
    CHECK(!tng_want(true, 0, NULL, true) && !tng_want(true, 0, "", true), "sheathed / unknown list: nothing");
    CHECK(!tng_want(true, 0, "Weapon_Sword_167", false), "a name our table does not swing (or a Keyblade): nothing");
    CHECK(!tng_want(true, 0, "Weapon_Sword_0123456789012345678901234", true), "a name past 31 letters: nothing");

    // ---- 2. tng_grip_world = sora_draw_bone_world (hand cases)
    {
        float b[12] = {1, 0, 0, 0, 1, 0, 0, 0, 1, 100, 50, 0}, feet[3] = {10, 20, 30}, o[12];
        CHECK(tng_grip_world(b, feet, 0, 0.01f, o), "grip ok");
        CHECK(fabsf(o[0] - 1) < 1e-6f && fabsf(o[5] - 1) < 1e-6f && fabsf(o[10] - 1) < 1e-6f, "face 0: the bone's axes as they are");
        CHECK(fabsf(o[3] - 11) < 1e-5f && fabsf(o[7] - 20.5f) < 1e-5f && fabsf(o[11] - 30) < 1e-5f, "face 0: feet + joint x scale (%.3f %.3f %.3f)", o[3], o[7], o[11]);
        CHECK(tng_grip_world(b, feet, 1.5707963f, 0.01f, o), "grip ok 90");
        // row 0 (1,0,0) turned by face 90 deg: (c x + s z, y, -s x + c z) = (0, 0, -1) -> column 0
        CHECK(fabsf(o[0]) < 1e-5f && fabsf(o[8] + 1) < 1e-5f, "face 90: x axis -> -z (%.3f %.3f %.3f)", o[0], o[4], o[8]);
        CHECK(fabsf(o[3] - 10) < 1e-5f && fabsf(o[11] - 29) < 1e-5f, "face 90: the joint 1 m along -z (%.3f %.3f)", o[3], o[11]);
        float sq[12] = {2, 0, 0, 0, 3, 0, 0, 0, 4, 0, 0, 0};   // (KH2 bones carry a scale: taken out)
        tng_grip_world(sq, feet, 0, 0.01f, o);
        CHECK(fabsf(o[0] - 1) < 1e-6f && fabsf(o[5] - 1) < 1e-6f && fabsf(o[10] - 1) < 1e-6f, "scaled bone: unit axes");
        float nan[12] = {NAN, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0};
        CHECK(!tng_grip_world(nan, feet, 0, 0.01f, o), "a NaN bone: refused");
    }

    // ---- 3. Tears' world matrix (grip_world + sora_attach_mtx) == LoK's ngear_rows drawn at feet / face (k 1): 2000 random cases
    {
        int bad = 0;
        double worst = 0;
        srand(337);
        for (int t = 0; t < 2000; t++) {
            float b[12], off[8], feet[3] = {frand() * 500, frand() * 100, frand() * 500}, face = frand() * 3.14159f, g[12], m[12], rows[12];
            // a rotation (random axis-angle) with a KH2-like scale, joint in cm
            float ax[3] = {frand(), frand(), frand()}, l = sqrtf(ax[0] * ax[0] + ax[1] * ax[1] + ax[2] * ax[2]) + 1e-3f, an = frand() * 3.0f, sc = 0.5f + (frand() + 1);
            for (int i = 0; i < 3; i++) ax[i] /= l;
            float c = cosf(an), s = sinf(an), C = 1 - c;
            float R[3][3] = {{c + ax[0] * ax[0] * C, ax[0] * ax[1] * C - ax[2] * s, ax[0] * ax[2] * C + ax[1] * s},
                             {ax[1] * ax[0] * C + ax[2] * s, c + ax[1] * ax[1] * C, ax[1] * ax[2] * C - ax[0] * s},
                             {ax[2] * ax[0] * C - ax[1] * s, ax[2] * ax[1] * C + ax[0] * s, c + ax[2] * ax[2] * C}};
            for (int r = 0; r < 3; r++) for (int j = 0; j < 3; j++) b[r * 3 + j] = R[r][j] * sc;
            b[9] = frand() * 80, b[10] = 60 + frand() * 60, b[11] = frand() * 80;
            off[0] = frand() * 0.2f, off[1] = frand() * 180, off[2] = frand() * 90, off[3] = frand() * 90, off[4] = 0.5f + (frand() + 1) * 0.5f;
            off[5] = frand() * 0.05f, off[6] = frand() * 0.05f, off[7] = frand() * 0.05f;
            if (!tng_grip_world(b, feet, face, 0.01f, g)) { bad++; continue; }
            sora_attach_mtx(g, off, m);
            if (!ngear_rows(b, off, 1.0f, rows)) { bad++; continue; }
            float fs = sinf(face), fc = cosf(face), sv = off[4] > 0.05f && off[4] < 4.0f ? off[4] : 1.0f;
            for (int j = 0; j < 4; j++) {   // LoK draws a model vertex v (cm) at feet + RotY(face)(sum v_j row_j + row 3) x 0.01 k
                float x = rows[j * 3], y = rows[j * 3 + 1], z = rows[j * 3 + 2];
                float w[3] = {fc * x + fs * z, y, -fs * x + fc * z};
                for (int i = 0; i < 3; i++) {
                    // axes: Tears' column j (metres per metre) = LoK's row j (cm per cm x s) turned (s / k -> s); place: feet + row 3 x 0.01
                    float want = j < 3 ? w[i] : feet[i] + w[i] * 0.01f, got = m[i * 4 + j];
                    (void)sv;
                    double e = fabs((double)want - got);
                    if (e > worst) worst = e;
                    if (e > (j < 3 ? 2e-4 : 2e-3)) bad++;
                }
            }
        }
        CHECK(bad == 0, "Tears' matrix differs from LoK's ngear_rows draw in %d values (worst %.6f)", bad, worst);
        printf("   grip == LoK ngear_rows: 2000 cases, worst difference %.2e\n", worst);
    }

    // ---- 4. tng_decide: one actor per friend, a load / sheathe / change / leave deletes, one request at a time
    {
        TngSlot s;
        memset(&s, 0, sizeof s);
        CHECK(tng_decide(&s, "Weapon_Sword_167", true, true, 0) == TNG_DO_CREATE, "none + wanted: create");
        CHECK(tng_decide(&s, "Weapon_Sword_167", true, false, 0) == TNG_DO_NOTHING, "the exe's one request is busy: wait");
        CHECK(tng_decide(&s, "Weapon_Sword_167", false, true, 0) == TNG_DO_NOTHING, "loading: never create");
        CHECK(tng_decide(&s, NULL, true, true, 0) == TNG_DO_NOTHING, "nothing wanted: nothing");
        s.retry_at = 500;
        CHECK(tng_decide(&s, "Weapon_Sword_167", true, true, 499) == TNG_DO_NOTHING && tng_decide(&s, "Weapon_Sword_167", true, true, 500) == TNG_DO_CREATE, "retry gap");
        s.st = TNG_ASK, snprintf(s.name, sizeof s.name, "Weapon_Sword_167");
        CHECK(tng_decide(&s, "Weapon_Sword_167", true, true, 1000) == TNG_DO_NOTHING, "asked: no second actor");
        CHECK(tng_decide(&s, "Weapon_Sword_001", true, true, 1000) == TNG_DO_NOTHING, "asked + changed: still one (the made one is checked on return)");
        CHECK(tng_made_keep(&s, "Weapon_Sword_167", true, 1000), "made + still wanted: kept");
        CHECK(!tng_made_keep(&s, "Weapon_Sword_001", true, 1000), "made but he changed: deleted");
        s.want_at = 1000;
        CHECK(tng_made_keep(&s, NULL, true, 1000 + TNG_GRACE_MS - 1), "made in a short gap (his Sora hidden an update): kept");
        CHECK(!tng_made_keep(&s, NULL, true, 1000 + TNG_GRACE_MS), "made but sheathed for the grace: deleted");
        CHECK(!tng_made_keep(&s, "Weapon_Sword_167", false, 1000), "made during a load: deleted");
        s.st = TNG_HAVE;
        CHECK(tng_decide(&s, "Weapon_Sword_167", true, true, 1000) == TNG_DO_KEEP, "have + wanted: keep (attach + hold)");
        CHECK(tng_decide(&s, "Weapon_Sword_167", true, false, 1000) == TNG_DO_KEEP, "have: a busy request does not matter");
        tng_seen(&s, "Weapon_Sword_167", 1000);
        CHECK(s.want_at == 1000, "seen: want_at");
        tng_seen(&s, "Weapon_Sword_001", 1200);
        CHECK(s.want_at == 1000, "another name: not seen");
        CHECK(tng_decide(&s, NULL, true, true, 1000 + TNG_GRACE_MS - 1) == TNG_DO_KEEP, "a short gap (late snapshot): kept (hidden)");
        CHECK(tng_decide(&s, NULL, true, true, 1000 + TNG_GRACE_MS) == TNG_DO_DELETE, "sheathed / left / hidden for the grace: delete");
        CHECK(tng_decide(&s, "Weapon_Sword_001", true, true, 1000) == TNG_DO_DELETE, "another weapon: delete (then make the new one)");
        CHECK(tng_decide(&s, "Weapon_Sword_167", false, true, 1000) == TNG_DO_DELETE, "a load: delete");
    }
    // ---- 5. failures: counted per name, given up after TNG_MAX_FAILS, another name starts again
    {
        TngSlot s;
        memset(&s, 0, sizeof s);
        uint64_t now = 0;
        for (int i = 0; i < TNG_MAX_FAILS; i++) {
            CHECK(tng_decide(&s, "Weapon_Bad", true, true, now) == TNG_DO_CREATE, "try %d", i + 1);
            tng_failed(&s, "Weapon_Bad", now);
            CHECK(s.retry_at == now + TNG_FAIL_MS && s.st == TNG_NONE, "fail: later");
            now += TNG_FAIL_MS;
        }
        CHECK(tng_decide(&s, "Weapon_Bad", true, true, now) == TNG_DO_NOTHING, "given up for that name");
        CHECK(tng_decide(&s, "Weapon_Sword_167", true, true, now) == TNG_DO_CREATE, "another name: tried");
        tng_failed(&s, "Weapon_Sword_167", now);
        CHECK(s.fails == 1 && !strcmp(s.fail_name, "Weapon_Sword_167"), "the count restarts per name");
    }
    // ---- 5c. (review337c B3) guard / far deletes: TNG_BAD_N within the window = quiet until the time is up or he moved
    {
        TngSlot s;
        memset(&s, 0, sizeof s);
        float here[3] = {10, 0, 10}, near5[3] = {15, 0, 10}, far11[3] = {21, 0, 10};
        CHECK(!tng_quiet(&s, here, 0), "fresh: not quiet");
        CHECK(!tng_bad(&s, here, 1000) && !tng_bad(&s, here, 2000), "two bad deletes: not yet");
        CHECK(tng_bad(&s, here, 3000), "the third within %d s: quiet", TNG_BAD_WIN_MS / 1000);
        CHECK(tng_quiet(&s, here, 3000) && tng_quiet(&s, near5, 3000 + TNG_BAD_WAIT_MS - 1), "quiet here and 5 m away");
        CHECK(!tng_quiet(&s, far11, 4000), "he moved %.0f m: made again", TNG_BAD_MOVE_M);
        CHECK(!tng_quiet(&s, here, 3000 + TNG_BAD_WAIT_MS), "time up: made again");
        TngSlot t;
        memset(&t, 0, sizeof t);
        tng_bad(&t, here, 1000), tng_bad(&t, here, 2000);
        CHECK(!tng_bad(&t, here, 1000 + TNG_BAD_WIN_MS + 1), "the third after the window: the count restarts, not quiet");
        CHECK(!tng_quiet(&t, here, 20000), "not quiet");
    }
    // ---- 5b. the Master Sword is never made; a name the game removes by itself is given up after TNG_MAX_LOST
    {
        TngSlot s;
        memset(&s, 0, sizeof s);
        CHECK(tng_decide(&s, "Weapon_Sword_070_Broken", true, true, 0) == TNG_DO_NOTHING && tng_decide(&s, "Weapon_Sword_070", true, true, 0) == TNG_DO_NOTHING,
              "Master Sword: never made (s337 r1: the game removes it)");
        CHECK(tng_decide(&s, "Weapon_Sword_071", true, true, 0) == TNG_DO_CREATE && !tng_never(NULL), "other names still made");
        uint64_t now = 0;
        for (int i = 0; i < TNG_MAX_LOST; i++) {
            CHECK(tng_decide(&s, "Weapon_Odd", true, true, now) == TNG_DO_CREATE, "lost try %d", i + 1);
            s.st = TNG_HAVE, s.actor = 0x1000, s.id = 7;
            snprintf(s.name, sizeof s.name, "Weapon_Odd");
            tng_lost(&s, now);
            CHECK(s.st == TNG_NONE && s.actor == 0 && s.retry_at == now + TNG_FAIL_MS && s.lost == i + 1, "lost: forgotten, later");
            now += TNG_FAIL_MS;
        }
        CHECK(tng_decide(&s, "Weapon_Odd", true, true, now) == TNG_DO_NOTHING, "removed %d times: given up", TNG_MAX_LOST);
        CHECK(tng_decide(&s, "Weapon_Sword_167", true, true, now) == TNG_DO_CREATE, "another name: tried");
        tng_failed(&s, "Weapon_Sword_167", now);
        CHECK(s.lost == 0 && s.fails == 1, "lost count restarts per name");
    }
    // ---- 6. the body servo: toward HOLD_UP above his feet, clamped; far = false (deleted, made again)
    {
        float feet[3] = {100, 10, -50}, v[3], hp[3];
        tng_hold_point(feet, NULL, hp);
        CHECK(hp[0] == 100 && hp[1] == 10 + TNG_HOLD_UP && hp[2] == -50, "hold point: above his feet");
        float lk_hi[3] = {101, 14, -50}, lk_lo[3] = {101, 2, -50}, h2[3];
        tng_hold_point(feet, lk_hi, h2);
        CHECK(h2[0] == 100 && h2[1] == 14 + TNG_HOLD_UP, "Link higher than him: above Link's height (%.1f)", h2[1]);
        tng_hold_point(feet, lk_lo, h2);
        CHECK(h2[1] == 10 + TNG_HOLD_UP, "Link lower: above his feet");
        CHECK(tng_link_near(hp, (float[3]){100, 10 + TNG_HOLD_UP - 2.0f, -50}) && !tng_link_near(hp, feet) && !tng_link_near(hp, NULL), "Link-near guard");
        float at[3] = {100, 10 + TNG_HOLD_UP, -50};
        CHECK(tng_servo(at, hp, v) && fabsf(v[0]) + fabsf(v[1]) + fabsf(v[2]) < 1e-6f, "on the point: no velocity");
        float low[3] = {100, 10 + TNG_HOLD_UP - 0.5f, -50};
        CHECK(tng_servo(low, hp, v) && fabsf(v[1] - 0.5f * TNG_SERVO_K) < 1e-4f, "0.5 m low: up at %.1f m/s", v[1]);
        float off10[3] = {110, 10 + TNG_HOLD_UP, -50};
        CHECK(tng_servo(off10, hp, v) && fabsf(sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]) - TNG_SERVO_MAX) < 1e-3f, "10 m away: clamped to %g m/s", TNG_SERVO_MAX);
        float far[3] = {100 + TNG_FAR_M, 10 + TNG_HOLD_UP, -50};
        CHECK(!tng_servo(far, hp, v) && v[0] == 0 && v[1] == 0 && v[2] == 0, "far: false, no velocity");
        float nanp[3] = {NAN, 0, 0};
        CHECK(!tng_servo(nanp, hp, v), "a NaN place: false");
    }
    // ---- 7. LoK's NET_GEAR wire with TotK actor names (tnet: the packet passes LoK's checks)
    {
        NetGearItem it[NET_GEAR_N], back[NET_GEAR_N];
        CHECK(ngear_local(it, "Weapon_Sword_167", true) == 1 && it[0].kind == NGK_MELEE && it[0].flags == NGF_HAND, "ngear_local: in hand");
        uint8_t b[NET_GEAR_PKT];
        int n = net_pack_gear(2, 77, it, 1, b, (int)sizeof b), nb = 0;
        uint8_t pl = 0;
        uint16_t sq = 0;
        CHECK(n > 0 && net_unpack_gear(b, n, &pl, &sq, back, &nb) && nb == 1 && pl == 2 && sq == 77, "pack / unpack (%d bytes)", n);
        CHECK(nb == 1 && !strcmp(back[0].name, "Weapon_Sword_167") && ngear_hand(back, nb) && !strcmp(ngear_hand(back, nb), "Weapon_Sword_167"), "his hand = the TotK name");
        CHECK(ngear_local(it, "Weapon_Lsword_174", false) == 1 && !ngear_hand(it, 1), "put away: not in his hand (no actor made)");
        CHECK(ngear_local(it, NULL, true) == 0 && !ngear_hand(it, 0), "Keyblade / none: empty list (key 0's list)");
        CHECK(ngear_local(it, "Weapon_Sword_167", true) == 1 && tng_want(true, 0, ngear_hand(it, 1), true), "the wire's name is what tng_want takes");
    }
    printf("netgear_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail != 0;
}
