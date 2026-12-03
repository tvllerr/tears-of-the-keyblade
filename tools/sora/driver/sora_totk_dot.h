// Sora in TotK (Tears of the Keyblade), s321 zipfix: damage over time takes Link's life with no KH2 flinch. Included by
// sora_totk_hurt.h (its hurt_tick asks dot_kind before it starts a reaction).
//
// Legend of Kairi's rule (sw-a41 runtime/sora.c:618-634 `malnoflinch`, tester PR #29 "Sora gets stuck on the hurt
// animation ... until he dies", 035a3267 / 394c9cce, default ON since fc29e9de): every malice tick (2 quarter hearts every
// ~130 frames) played KH2's flinch, the next tick came before its free frames, so Sora never got out. LoK skips the
// flinch when BotW's own damage call for that life drop was malice's: exe linkpos.c linkpos_player_dmg_last, a2 6 and
// f54 0 = NO REACTION SIZE (an enemy's hit always carries one). The life is still taken.
//
// Tears: TotK's damage-over-time kinds (cold, heat, burning, gloom ground) come with no hit reaction either. The driver
// sees TotK's reaction as Link's verb on the update of the life drop (VERIFIED: 206 of 206 enemy hits in the s319 / s320
// fight logs had verb 151 InterruptSmallHit / 152 InterruptMediumHit on that same update; sb/s319/hurt, sb/s320/*), so
// the Tears form of LoK's "no reaction size" is: the drop's update has no reaction verb (sora_totk_combo.h verb_hurt, the
// knockdown verbs of hurt_big_verb, 279 Damage). Such a drop takes the life and plays no flinch.
// GUESS: which verb TotK shows on a real cold / heat / burn / gloom tick (no such source is reachable by a short walk
// from our saves, report S321_HELPER_ZIPFIX.md); 231 FeelCold (Link shivers) is not a reaction verb, so a cold tick with
// it is damage over time here; 167 InterruptCombust (catching fire) and 260 InterruptMiasmaDown (gloom knockdown) ARE
// reaction verbs: they keep their flinch / blow, as LoK keeps every reaction BotW plays.
// Also (brief s321): a drop of Link's MAX hearts (TotK's gloom lowers it) is no hit: the old life above the new max and
// the life now = that max = the clamp to the lower max (the drop of the max itself is already skipped by hurt_tick's
// `mx == HU.max` gate; the clamp may come an update later).
//
// Setting (sora_totk_cfg: env, else totk.ini): TOTK_SORA_DOT_NOFLINCH=0|1 (default DOT_DEFAULT; 0 = every life drop
// flinches, exactly the s320 hurt_tick). Test aid: TOTK_SORA_HURT_DOT_AT=<world s>[,<every s>[,<count>]] takes 1 quarter
// heart from Link's life at that world second (and every <every> s after it, <count> times, default 1) through
// sora_totk_link_set_life: a life drop with no TotK reaction, as a damage-over-time tick is (tests only).
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#ifndef DOT_DEFAULT
#define DOT_DEFAULT 1   // (s321 zipfix: ON = LoK's malnoflinch default, after the live proof in the report)
#endif

enum { DOT_HIT = 0, DOT_TICK = 1, DOT_MAXDROP = 2 };

// a life drop old_life -> life (life < old_life), max hearts old_max -> max (hurt_tick passes it only when equal, but the
// clamp test reads them anyway); reaction = Link's verb on this update is a TotK hit reaction
// -> DOT_HIT (KH2's reaction, as before), DOT_TICK (damage over time: no flinch), DOT_MAXDROP (the life clamped to a lower max)
static int dot_kind(int32_t old_life, int32_t life, int32_t old_max, int32_t max, bool reaction) {
    if (life >= old_life) return DOT_HIT;   // (not a drop: the caller's job)
    if (max > 0 && (max < old_max || old_life > max) && life == max) return DOT_MAXDROP;
    if (!reaction) return DOT_TICK;
    return DOT_HIT;
}
// TotK's reaction verbs for dot_kind: verb_hurt (sora_totk_combo.h, Link's Interrupt* reactions incl. knockback, fall
// damage, shock, frozen, combust, miasma down), the blow's knockdown verbs, and 279 Damage (GUESS: a reaction too)
static bool dot_reaction_verb(int v, bool hurt_verb, bool big_verb) { return hurt_verb || big_verb || v == 279; }

// the test aid's schedule: "s[,every[,count]]" -> start, period, count; false = off / unreadable
static bool dot_test_parse(const char *e, double *at, double *every, int *count) {
    double a = -1, p = 0;
    int c = 1;
    if (!e || !*e) return false;
    int n = sscanf(e, "%lf,%lf,%d", &a, &p, &c);
    if (n < 1 || a < 0) return false;
    if (n < 2 || p <= 0) p = 0, c = 1;
    if (c < 1) c = 1;
    *at = a, *every = p, *count = c;
    return true;
}
