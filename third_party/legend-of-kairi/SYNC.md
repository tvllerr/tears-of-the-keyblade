# Legend of Kairi runtime files (vendored)

Copied by `tools/sora/sync_lok.sh` from Legend of Kairi (Sora in Breath of the Wild, https://github.com/tvllerr/legend-of-kairi)
b336-j8 @ 8452041e. These are the files the Tears driver compiles (KH2 combo / target / menu cores, Sora's KH2 numbers, the sound
player). Don't edit them here: change them in Legend of Kairi and run the script again. MIT, see LICENSE.

commit: 8452041e (b336-j8)
files: 155

runtime/melty/ (9 files, the same commit): Legend of Kairi's Melty Net connector (Melty's client + its glue, README.txt there).
NOT MIT: under Melty's own licence (Melty mashups only). Built only into the Melty multiplayer DLL (tools/sora/build_driver.sh SORA_TOTK_MELTY=1) and
export-ignore'd (.gitattributes): never in the public source.

runtime/sora_net_pilot.h (s341 tmeltynet round 2, the same commit, MIT): Melty's autopilot core, included only by the Melty
multiplayer DLL (tools/sora/driver/sora_totk_meltynote.h), so sync_lok.sh copies it by name (MELTY_EXTRA).
