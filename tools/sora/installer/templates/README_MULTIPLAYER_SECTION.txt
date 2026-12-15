(s328 tinvite) The text for the MULTIPLAYER download's README (and the GitHub release page): a port of Legend of Kairi's
README_MULTIPLAYER_SECTION (D:/SoraBotW/src/sw-a41 tools/installer), with Tears' port, ZeroTier named too and NO join codes.
Not shipped by itself: the main session pastes it into "README - tester build.txt" (multiplayer zip only: change its line
"Single player only" and its "No co-op / multiplayer" line) at RC time. V = the release.
(s336 melty) For the MELTY build (mkzip --melty) leave out the sentence "Update.bat stays on your download." and the two zip
names (Melty lists its own downloads): it has no Update .bat, and mkzip refuses a Melty README that names one.

WHICH DOWNLOAD?
Every release has two downloads. Pick one:
  Tears-of-the-Keyblade-V.zip               play on your own
  Tears-of-the-Keyblade-V-multiplayer.zip   play on your own AND with friends (up to 4 players: you and 3 friends)
The single-player download has no multiplayer code at all: it never opens a network connection, so Windows never asks about
the firewall, and it has no "Invite friends" box and no Multiplayer launcher. The multiplayer download plays on your own too.
Everybody in a game needs the very same release of the multiplayer download.
Update.bat stays on your download. To switch, download the other one, unpack it and start its "Install Tears of the Keyblade.cmd"
with "Update an existing install" on your install folder: your saves stay. Going back to single player moves the
Multiplayer launcher away (a copy with your friends' addresses and room key is kept in the folder's .installer-ui\removed;
the multiplayer download uses it again).


MULTIPLAYER (TAILSCALE OR ZEROTIER)
Multiplayer works, but it is early: tested with 2 game copies on one PC so far (two real PCs and 3 or 4 players are not tested yet). Enemy positions and
copied enemy attacks can be late or out of sync, and a hit may not land now and then. Please report what you see.

Every player:
1. Installs Tailscale (tailscale.com, free) or ZeroTier (zerotier.com, free) and signs in. Be in ONE network: one of you invites
   the others (a Tailscale tailnet, or a ZeroTier network id everybody joins).
2. Copies each friend's address: the 100.x.y.z number (Tailscale) or the address ZeroTier shows, or his Tailscale name.
3. Runs the exact same Tears of the Keyblade release of the multiplayer download (the game refuses a friend on another release).
4. Starts "Install Tears of the Keyblade.cmd" again and presses "Invite friends": puts in the friends' addresses (one a
   line, up to 3) and a room key, the same secret words for everybody (press "Make one" and send it to your friends, away
   from the address). Save. The box also shows YOUR own address to send them.
   (By hand instead: right-click "Play Tears of the Keyblade Multiplayer.bat" > Edit, the  set "PEERS=  and  set "ROOMKEY=  lines.)
5. Double-clicks "Play Tears of the Keyblade Multiplayer.bat" (or the "Play together" button / the Multiplayer shortcut).
   The first time, Windows asks to let totk.exe through the firewall: allow it. The game uses UDP port 7792 (its own port,
   so Legend of Kairi's 7790 can run on the same PC).

Everybody keeps their own save: what the shared play changes in yours is listed below. An update keeps your friends' addresses
and the room key. "Play Tears of the Keyblade.bat" stays single player.

MENUS WITH A FRIEND IN THE ROOM
With a friend in the room, the pause menu (+), the map (-) and the KINGDOM HEARTS II menu no longer stop your world, as in
Legend of Kairi: your friends keep seeing you, and the enemies near you keep moving. Link stands still and takes no input
while a menu is open, so look around before you open one: an enemy can still hit you there, but a hit in a menu never
takes your last quarter heart. Confirming something in TotK's own menu (an item, Save, a map stamp or fast travel) stops
your world again until you close that menu, as when you play alone, and so does a menu open at midnight.
Playing alone, or with nobody in the room, menus pause the game as ever.
To have menus always pause: add the line  sora_net_nopause = 0  to totk.ini (or set TOTK_SORA_NET_NOPAUSE=0).

BROKEN CRATES, POTS, ORE AND TREES
As in Legend of Kairi, a crate, pot, wooden barrel, ore deposit or tree a friend breaks or cuts down is broken in your world too, when you
come near it (a tree falls the way his fell). Explosive barrels and switches are not shared. Drops are not shared: each player gets the
drops of his own copy. The room keeps its list of broken objects until the room ends, so an object that comes back (after a
Blood Moon, or when an area reloads) is broken again when you come near it, with its drops again.
To keep objects to your own world: add the line  sora_net_objs = 0  to totk.ini (or set TOTK_SORA_NET_OBJS=0).

SHARED LOOT
As in Legend of Kairi, the monster parts an enemy drops belong to the player who killed it: the other players' own parts of that
kill vanish once a copy of the killer's parts has appeared where they lie, so there is one set of parts for the room. Whoever
picks an item up first gets it, and it is gone for everyone. An item lying in the world (a mushroom, a weapon on the ground) that
one player picks up is gone in every world and does not come back there, until a Blood Moon. The weapon an enemy held, what you
drop or throw yourself, and what crates, pots and ore drop are not shared: each player keeps his own.
To keep loot to your own world: add the line  sora_net_loot = 0  to totk.ini (or set TOTK_SORA_NET_LOOT=0).


PLAYING ONLINE SAFELY
- Only play with people you trust. Anyone with your room key can join your game.
- Use Tailscale or ZeroTier: they keep the game's traffic between your own devices and your friends' devices.
- Never port-forward UDP 7792 (or any port) on your router to the internet for this game. You do not need it.
- The room key is a password. Do not post it in a chat, a stream, a video or a screenshot, and do not share your launcher or
  choices.json with it inside. "Make bug report.bat" takes it out for you (and your friends' addresses and your player name).
  Use the "Make one" key, or 16 or more characters; a short or common word is easy to guess.
- If you think someone else has your key, make a new one and send it only to your friends.
- What a friend's game can change in yours: only the shared play (shared enemy health and deaths, shared EXP for enemies killed
  near you, hits in duels you accepted, the room's time of day, fire a friend starts near you, and crates, pots, ore and trees a friend broke). It never runs commands, opens or writes files, or changes your settings, and every
  packet is checked (a broken or hostile one is dropped).
- Tears of the Keyblade is an unofficial fan mod, not made or supported by Nintendo, Square Enix or Disney. It is provided as is,
  under the MIT License, with no warranty: you play online at your own risk.
