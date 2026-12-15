// sora_totk_ready.h (s328 readystate, user pick s328 ~10 pm): Tears of the Keyblade's READY-TO-PLAY state, LoK's
// runtime/sora_ready.h port; the pure part is LoK's runtime/sora_ready_core.h (read through -I, like the other cores).
// Why: lab scripts timed / acted while the game sat in a menu (s328: a Tears fps run sat in the Dream Weapon picker the whole
// time and nobody noticed). One state per world update (ready_frame, after the update) and per paused tick (ready_present,
// the present's sora_mod_present while the world stands still). On every change: one line
//   [sora] <label>: [ready] <state> (was <old> for <s> s, change <n>)
// and the state file <game log minus .log>.ready.txt (run_game.py: <game>/logs/<tag>.ready.txt; the log = the file stderr
// goes to), written to <file>.tmp and moved over. Scripts: D:/SoraBotW/tools/main/wait_ready.sh.
// States: title (Title* screen) / loading (no world or no Link yet, LoadingFade_00) / dead (GameOver_00, or Link's life 0)
// / menu kh2 (KH2's pause menu, camp_busy) / menu <screen> (a deny-listed screen of runtime/sora_world_screens.h:
// PauseMenuBG_00, Pouch_00, AppMenuBG_00, SystemSaveLoad_00, MessageDialog_00 ...) / menu paused (the world stands still
// with no such screen: the paused tick) / menu mickey-choice / dream-picker (open) / dream-picker pending (no pick yet: it
// opens once Sora stands DRG.wait s in free play; LoK's rule) / cutscene (the event bit, or EventFade_00) / in-control.
// Default ON (user s328: log on change only, near-zero cost: the screen list is read only while the screen bit is set or
// the world is paused). TOTK_SORA_READY=0 = off (no lines, no file). TOTK_SORA_READY_FILE=<path> = that file instead,
// =0 = the log lines only. Host test: LoK's runtime/test/ready_test.c (tools/sora/driver/ready_test.sh).
#pragma once
#include "sora_ready_core.h"
#include "sora_world_screens.h"

// ---- the pure part (host test: tools/sora/driver/ready_test.c, SORA_READY_HOST)
// The open screens' list (sora_totk_screens: "Name_00 Other_00 ...") into in: a Title* screen = title, GameOver* = dead,
// EventFade* = cutscene, any other screen of the deny list (runtime/sora_world_screens.h) = a menu named after the first
// one (copied into menu, n bytes; in->menu set unless the caller set one already, e.g. "kh2"). Free-play screens: nothing.
static void trdy_screens_in(RdyIn *in, const char *scr, char *menu, size_t n) {
    menu[0] = 0;
    for (const char *p = scr; p && *p;) {
        while (*p == ' ') p++;
        const char *q = p;
        while (*q && *q != ' ') q++;
        size_t l = (size_t)(q - p);
        char name[64];
        if (l && l < sizeof name) {
            memcpy(name, p, l), name[l] = 0;
            if (!sora_screen_is_menu(name)) ;
            else if (!strncmp(name, "Title", 5)) in->title = true;
            else if (!strncmp(name, "GameOver", 8)) in->dead = true;
            else if (!strncmp(name, "EventFade", 9)) in->cutscene = true;
            else if (!menu[0] && l < n) memcpy(menu, name, l + 1);
        }
        p = q;
    }
    if (menu[0] && !in->menu) in->menu = menu;
}

// (s330 review T1) The list was cut at the caller's buffer (sora_world_win.c screens_scan stops there: the text then fills it
// to cap - 1 or cap - 2) while the screen bit says a deny-listed screen is open, and no name before the cut gave a state:
// "menu ?", never in-control. A whole list (not cut) changes nothing (no new flicker between the two reads).
static void trdy_screen_bit_in(RdyIn *in, bool screen_bit, const char *scr, size_t cap) {
    bool cut = scr && cap > 2 && strlen(scr) + 2 >= cap;
    if (screen_bit && cut && !in->menu && !in->title && !in->dead && !in->cutscene) in->menu = "?";
}

#ifndef SORA_READY_HOST
// ---- the game glue (sora_totk.c: ready_frame after each update, ready_present in the paused tick)
static struct {
    int on;               // TOTK_SORA_READY (default 1)
    bool init, said_fail;
    bool dirty;           // (s330 review L2, LoK's shape) the file lags the state: a change not written yet, or a failed write
    uint64_t last_try;    // GetTickCount64 of the last write try (rdy_flush_due: at most every RDY_FLUSH_MS)
    char path[1024];      // the state file ("" = none)
    RdyState s;
} TRDY = {.on = 1};

static uint64_t trdy_epoch_ms(void) {
    FILETIME ft;
    GetSystemTimeAsFileTime(&ft);
    uint64_t t = (uint64_t)ft.dwHighDateTime << 32 | ft.dwLowDateTime;
    return t >= 116444736000000000ull ? (t - 116444736000000000ull) / 10000 : 0;
}

static void trdy_init(void) {
    if (TRDY.init) return;
    TRDY.init = true;
    const char *e = getenv("TOTK_SORA_READY");
    if (e && *e == '0') TRDY.on = 0;
    const char *f = getenv("TOTK_SORA_READY_FILE");
    if (f && *f) {
        if (strcmp(f, "0") && strcmp(f, "none")) snprintf(TRDY.path, sizeof TRDY.path, "%s", f);
    } else {   // the file stderr goes to (run_game.py's log); a console / pipe = none
        char log[1024] = "";
        HANDLE h = GetStdHandle(STD_ERROR_HANDLE);
        WCHAR w[1024];
        DWORD k = h && h != INVALID_HANDLE_VALUE && GetFileType(h) == FILE_TYPE_DISK
                      ? GetFinalPathNameByHandleW(h, w, 1024, FILE_NAME_NORMALIZED | VOLUME_NAME_DOS) : 0;
        if (k && k < 1024 && !WideCharToMultiByte(CP_ACP, 0, w, -1, log, sizeof log, NULL, NULL)) log[0] = 0;
        if (!k || k >= 1024 || !rdy_path_from_log(log, TRDY.path, sizeof TRDY.path)) TRDY.path[0] = 0;
    }
    LOG("[ready] %s: \"[ready] <state>\" lines on every change%s%s", TRDY.on ? "ON (TOTK_SORA_READY, default 1)" : "OFF (TOTK_SORA_READY=0)",
        TRDY.path[0] ? ", state file " : f && *f ? ", no state file (TOTK_SORA_READY_FILE=0)" : ", no state file (stderr is not a file)", TRDY.path);
}

// true = written (or nothing to write); false = try again later (trdy_note's flush)
static bool trdy_write(void) {
    if (!TRDY.path[0]) return true;
    char body[160], tmp[sizeof TRDY.path + 8];
    int n = rdy_file_body(&TRDY.s, (unsigned)GetCurrentProcessId(), "tears", body, sizeof body);
    if (n <= 0 || n >= (int)sizeof body) return true;
    snprintf(tmp, sizeof tmp, "%s.tmp", TRDY.path);
    FILE *f = fopen(tmp, "wb");
    if (!f) {
        if (!TRDY.said_fail) TRDY.said_fail = true, LOG("[ready] cannot write %s: tried again every %d ms", tmp, RDY_FLUSH_MS);
        return false;
    }
    bool ok = fwrite(body, 1, (size_t)n, f) == (size_t)n;
    ok = !fclose(f) && ok;
    if (!ok) { remove(tmp); return false; }
    if (!MoveFileExA(tmp, TRDY.path, MOVEFILE_REPLACE_EXISTING)) {   // (a reader holds it open: write it in place)
        DeleteFileA(tmp);
        f = fopen(TRDY.path, "wb");
        if (!f) return false;
        ok = fwrite(body, 1, (size_t)n, f) == (size_t)n;
        return !fclose(f) && ok;
    }
    return true;
}

#ifdef SORA_MELTY
static bool g_tmn_title;   // (s341 tmeltynet: the title is up, for Melty's FRAME MENU flag, LoK title_tick's g_note_fl; Melty driver only)
#endif
// (one thread at a time: sora_mod_frame and sora_mod_present run under the host's busy flag)
static void trdy_note(const RdyIn *in) {
    trdy_init();
#ifdef SORA_MELTY
    g_tmn_title = in->title;
#endif
    if (!TRDY.on) return;
    const char *w;
    int st = rdy_pick(in, &w);
    uint64_t now = GetTickCount64();
    if (rdy_step(&TRDY.s, st, w, now, trdy_epoch_ms())) {
        char line[160];
        rdy_line(&TRDY.s, line, sizeof line);
        LOG("[ready] %s", line);
        TRDY.dirty = true;
    }
    if (rdy_flush_due(TRDY.dirty, now, TRDY.last_try)) TRDY.last_try = now, TRDY.dirty = !trdy_write();   // (s330 L2)
}

// the Dream Weapon picker: "" open, "pending" = it will open once Sora stands (no pick after the slot's sidecar, the exe
// can draw it, TotK's opening events not known to be running), NULL = none (sora_totk_dream.h dream_pre's own rule)
static const char *trdy_dream(void) {
    if (!DRG.on) return NULL;
    if (DRG.c.st != DR_OFF) return "";
    bool world_ok = TL.first_world_done || !TL.on;
    if (DRG.auto_on && DRG.c.pick < 0 && world_ok && DRG.fn && !DRG.said_ready && !(DRG.said_gate && !DRG.opening)) return "pending";
    return NULL;
}

// after every world update (sora_mod_frame)
static void ready_frame(void) {
    trdy_init();
    if (!TRDY.on) return;
    RdyIn in = {0};
    char scr[2048] = "", menu[64] = "";   // (s330 review T1: was 512; trdy_screen_bit_in covers a cut list)
    float p[3];
    unsigned wf = sora_totk_world_flags();
    bool world = sora_totk_link_pos(p) && sora_totk_world_s() >= 0;
    if (camp_busy()) in.menu = "kh2";
    if (wf & SORA_WORLD_SCREEN) sora_totk_screens(scr, sizeof scr), trdy_screens_in(&in, scr, menu, sizeof menu);
    trdy_screen_bit_in(&in, (wf & SORA_WORLD_SCREEN) != 0, scr, sizeof scr);
    in.loading = !world || (wf & SORA_WORLD_LOADING);
    int32_t life = -1, mx = -1;
    if (world && sora_totk_link_life(&life, &mx) == 1 && life <= 0) in.dead = true;
    if (!in.menu && MK.choosing) in.menu = "mickey-choice";
    in.dream = trdy_dream();
    if (wf & SORA_WORLD_EVENT) in.cutscene = true;
    trdy_note(&in);
}

// the paused tick (sora_mod_present: no world update for > SORA_PRESENT_IDLE_MS): the title, a menu, the Game Over screen,
// a load that stops the updates
static void ready_present(void) {
    trdy_init();
    if (!TRDY.on) return;
    RdyIn in = {0};
    char scr[2048] = "", menu[64] = "";   // (s330 review T1: was 512)
    unsigned wf = sora_totk_world_flags();
    if (camp_busy()) in.menu = "kh2";
    sora_totk_screens(scr, sizeof scr), trdy_screens_in(&in, scr, menu, sizeof menu);
    trdy_screen_bit_in(&in, (wf & SORA_WORLD_SCREEN) != 0, scr, sizeof scr);
    in.loading = (wf & SORA_WORLD_LOADING) != 0;
    if (!in.menu && !in.title && !in.dead && !in.cutscene && !in.loading) {
        // (the world stands still with no known screen: the Purah Pad's camera, a long hitch ...) only after 500 ms, so a
        // 100 ms hitch in free play (a shader compile) is no "menu paused" / "in-control" line pair (GUESS: 500 ms)
        if (sora_totk_since_update_ms() < 500) return;
        in.menu = "paused";
    }
    trdy_note(&in);
}
#endif   // SORA_READY_HOST
