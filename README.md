# Tears of the Keyblade

Play *The Legend of Zelda: Tears of the Kingdom* as **Sora from KINGDOM HEARTS II**: Keyblade combos, magic, Drive Forms,
Donald and Goofy, summons, Limits, KH2's HUD and menus, on [TotK Recomp](https://github.com/valentderah/totk-pc-recomp)
(the native PC version you build from your own game).

<img src="docs/sora_final_form.gif" width="100%" alt="Tears of the Keyblade: Sora in Final Form doing an air combo with his floating Keyblades at Lookout Landing">

> [!IMPORTANT]
> Fan project, not affiliated with Nintendo, Square Enix or Disney. **No game files are included.**
> You need your own *Tears of the Kingdom* (update 1.4.3) set up in TotK Recomp, and your own
> *KINGDOM HEARTS HD 1.5+2.5 ReMIX* (Steam or Epic). Sora's model, moves, sounds and effects are made on your PC from
> your copy of KINGDOM HEARTS by the installer.

Single player, or with friends (see [Multiplayer](#multiplayer-early)). Windows. Early alpha: bugs are expected, reports are welcome.

## What you need
- **TotK Recomp 0.5.2-rc1 exactly** (other versions won't work yet), installed with its own installer, game update 1.4.3,
  and it must start and play on its own.
- **KINGDOM HEARTS HD 1.5+2.5 ReMIX** on Steam or Epic.
- About 18 GB free on the drive you unpack to.

## Install
1. Download one of the two zips from [Releases](../../releases) (single player, or `-multiplayer` to play with friends too) and unpack it into a folder with a plain name
   (e.g. `C:\Games\Tears of the Keyblade`), not inside your TotK Recomp folder.
2. Run **Install Tears of the Keyblade.cmd**. It finds TotK Recomp and KINGDOM HEARTS by itself.
3. Press **Install** (about 35 minutes). For the first ~15 minutes it runs KINGDOM HEARTS hidden to record Sora's
   effects: keep Steam / Epic open and don't start KINGDOM HEARTS yourself. If it stops with an error, press Install
   again; it carries on where it stopped.
4. Press **Play**, or use *Play Tears of the Keyblade.bat* from then on.

Your TotK Recomp folder, KINGDOM HEARTS and their saves are only read, never changed. Tears copies your TotK saves once
and keeps its own from then on.

## What's in
<img src="docs/sora_party_fight.gif" width="100%" alt="Sora fights at Lookout Landing with Donald and Goofy beside him, KH2 command menu and HP gauge on screen">

- KH2 Keyblade combos, hits, flinching, lock-on, levels and EXP, magic, Guard, Dodge Roll, Aerial Dodge, KH2 movement
  and Glide, no fall damage; Keyblade throw and Sealing Blade beam.
- KH2 pause menu: Status, Abilities, Keyblades, Items, Equipment, Drive Forms, Customize. Link's abilities (Ultrahand,
  Fuse, Ascend, Recall, Autobuild) in the KH2 command menu; Sora copies Link's pose while one is in use.
- KH2 air combos, counter-finishers (Counterguard, Upper Slash, Finishing Leap ...), Berserk Charge and the combo
  abilities' own effects (Magnet Burst, Explosion ...). Enemies react to every hit as in Legend of Kairi.
- Magic: Fire, Blizzard, Thunder, Cure, Magnet, Reflect. KH2 Defense lowers the damage Sora takes.
- Drive Forms: Valor, Wisdom, Limit, Master, Final, Anti.
- Donald and Goofy (after the paraglider) with their party Limits; summons Chicken Little, Genie and Peter Pan with
  their Limits; Mickey's rescue in big fights.
- Updrafts and campfires lift the Glide; hold R1 to dive; glide into a wall to grab it and climb.
- Save points at every shrine; chests (shrine chests too) teach abilities; prize orbs from enemies; each Keyblade with
  its own effects and its own swing-trail length.
- Link's gear: wear or take off his armor from the KH2 Equipment page; aim his bow with Sora holding it; throw his weapon.
- The Keyblade bounces off walls with KH2's clank, cuts down trees and breaks signs.
- Enemy KH2 levels follow how far your story is, as in Legend of Kairi (TotK's own enemy list, read from your game at
  install).
- Firelight and weather / indoor light on Sora, feet that stand on slopes, the fast-travel glow, KH2's Game Over,
  Mickey copying Link's climb / swim pose, Drive Form changes that blend in.
- Chop logs: a felled tree's log splits into a Bundle of Wood with one Keyblade hit, as in Legend of Kairi.
- Title logo: the title screen reads Tears of the Keyblade, with the Kingdom Key from your own KINGDOM HEARTS in place of the Master Sword (made by the installer from your own files; set SORA_LOGO = 0 in totk.ini to bring back TotK's logo).

<img src="docs/sora_magic.gif" width="100%" alt="Sora in a Drive Form casting magic from the KH2 Shortcuts menu (Fire, Blizzard, Thunder, Cure)">

<img src="docs/sora_guest_party.gif" width="100%" alt="Sora running and fighting beside two guest party members">

<img src="docs/sora_ascend_savepoint.gif" width="100%" alt="Link's Ascend through a ceiling, then a KH2 save point outside a shrine">

**Not yet:** Stitch, Tulin's gust lifting the Glide, TotK versions other than 1.4.3.

## Multiplayer (early)
Play with up to 3 friends over [Tailscale](https://tailscale.com) or [ZeroTier](https://zerotier.com) (both free). Each
player is their own Sora with their own save.

> [!NOTE]
> Honest status: multiplayer was tested with **2 game copies on one PC**. A real test between two PCs, and 3 or 4
> players, have not been done yet. Expect bugs, and please report them.

**Which download?** Every release has two zips:

| | File |
|---|---|
| Single player | `Tears-of-the-Keyblade-<version>.zip` |
| Multiplayer (also plays on your own) | `Tears-of-the-Keyblade-<version>-multiplayer.zip` |

The single-player zip has no multiplayer code at all: no network connection, no firewall question. *Update Tears of the
Keyblade.bat* keeps you on your kind of download. To switch, unpack the other zip and run its installer with "Update an
existing install" on your folder; your saves stay.

**Playing together**
1. Everybody installs the **multiplayer** zip of the **same release**, installs Tailscale or ZeroTier, signs in and joins
   one network.
2. Run **Install Tears of the Keyblade.cmd** again and press **Invite friends**: your name, your friends' addresses
   (`100.x.y.z` or a Tailscale name), and a room key (**Make one**; send it in a private message).
3. Start **Play Tears of the Keyblade Multiplayer.bat**. Allow the Windows firewall question. The game uses UDP port 7792.

Never port-forward that port on your router, and only play with people you trust: anyone with your room key can join.
The README inside the multiplayer zip has the full steps and the safety notes.

**Shared:** your friends' Soras (Drive Forms, outfits, party, effects, sounds), enemy health, deaths and attacks, EXP for
enemies killed near you, fire, the time of day, friends on the minimap, reviving a downed friend, duels, Warp to Friend.

**Not shared yet:** loot and drops, world objects (crates, trees, boulders), arrows and bombs, a friend's TotK weapon,
horses. Chests, shrines and Koroks stay each player's own.

## Controls (controller, KH2 layout)
Cross (A) jump · Circle (B) attack · Square (X) guard / Dodge Roll / hold in the air to glide · Triangle (Y) interact ·
L1 + face button magic shortcuts · D-pad command menu · L2 (LT) tap lock-on, hold Link's shield ·
Triangle + R1 throw the Keyblade · R1 while falling or gliding: dive · + KH2 pause menu. Full list: README in the zip.

## Reporting bugs
Open an [issue](../../issues). Say what you did just before it happened, then double-click **Make bug report.bat** in
the Tears folder (right after the problem, before playing again): it puts one zip on your Desktop with the game's and
the install's logs and your Windows / graphics card / driver details (no saves, no game files, your user name and PC
name removed). Attach that zip, and a screenshot or clip if it looks wrong. By hand instead: `logs\totk.log`, your
graphics card + driver version, and for install problems the `build-cache\logs` folder.

## Credits
Made by **tvllerr**.

**Contributors:** [Claude](https://claude.com/claude-code) (Anthropic's AI) ported the mod from Legend of Kairi to TotK Recomp (see *Made with Claude* below).

- **TotK Recomp** by Valiantsin Dzerakh and its contributors, and the projects it builds on (see THIRD_PARTY_NOTICES.md).
- **Legend of Kairi** (Sora in Breath of the Wild), whose KH2 code Tears shares.
- KINGDOM HEARTS II data comes from the player's own copy; nothing of it is in this repo or the release.

## Licence
MIT, as TotK Recomp. See LICENSE and THIRD_PARTY_NOTICES.md. TotK Recomp's own README is [README-TotKRecomp.md](README-TotKRecomp.md);
the Legend of Kairi files the mod shares are in [third_party/legend-of-kairi](third_party/legend-of-kairi/SYNC.md).

## Made with Claude

AI was used to make this mod. Tears of the Keyblade was ported from Legend of Kairi (Sora in Breath of the Wild)
to Tears of the Kingdom with the help of [Claude](https://claude.com/claude-code) (Anthropic's AI) in Claude Code.
Claude wrote the code (the mod DLL, the changes to TotK Recomp, the installer and the build tools) and reverse
engineered TotK's internals with Ghidra and live memory reads to find where each Legend of Kairi feature hooks in.
tvllerr directed the project, playtested the changes in game, and decided how it should look and feel.
