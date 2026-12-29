# Nothing But Net

ESPN NBA 2K5 as a native Windows program. The original Xbox game (`default.xbe`), statically recompiled to C with [xboxrecomp](https://github.com/sp00nznet/xboxrecomp)
and built as an x64 Windows program. Graphics: Direct3D 11. Controllers and window: SDL3. The game's data is read from the
unpacked disc in `../game_files`; none of it is in the exe. Started 2026-12-29 from the NHL 2K5 port.

Made by a fan, not by or for the game's makers. This repository holds no game files and no code made from them: you need your own copy
of the game (the North American Xbox release).

## Setting up from this repository

The C code of the game itself (`src/recomp/gen`) is generated on your machine from its `default.xbe` and is never committed.

You need Windows, Visual Studio with the C++ desktop tools, CMake 3.20 or later, Python 3.10 or later with
`pip install capstone`, SDL3's Visual C++ development package (3.4.10 used here) and the Dear ImGui sources (1.91.9b).
The commands are for PowerShell.

1. In an empty folder, get the parts side by side (FOURTHDOWN, the NFL 2K5 port, for its `live/`):

       git clone https://github.com/dennis48326/NOTHINGBUTNET.git nba2k5
       git clone https://github.com/dennis48326/FOURTHDOWN.git nfl2k5
       git clone https://github.com/sp00nznet/xboxrecomp.git
       git -C xboxrecomp checkout e71693bb389e604cefd2f39dc35cc18b1a8ff5c2
       git -C xboxrecomp apply ../nba2k5/toolkit/xboxrecomp.patch
       Copy-Item -Recurse nba2k5/analysis analysis

2. Unpack your own disc image into `game_files` beside them:

       cd xboxrecomp
       py -3 -m tools.xiso unpack <disc image>.iso -o ../game_files

3. Generate the game's code (still in xboxrecomp; `analysis/regen.sh` is the same for Git Bash):

       py -3 -m tools.xbe_parser ../game_files/default.xbe --json ../game_files/default_analysis.json
       py -3 -m tools.disasm ../game_files/default.xbe --text-only --extra-sections "D3D,DSOUND,WMADEC,XGRPH,XNET,XONLINE,XPP,PSFD_I,PSFD_B,PSFD_P,PSFD00" --seed-functions ../analysis/seed_functions.json
       py -3 -m tools.func_id ../game_files/default.xbe
       py -3 -m tools.abi_analysis ../game_files/default.xbe
       cd ..
       py -3 analysis/apply_xdk_names.py
       cd xboxrecomp
       py -3 -m tools.recomp ../game_files/default.xbe --all --split 250 --gen-dir ../nba2k5/src/recomp/gen --exclude-manual ../nba2k5/src/d3d_hle.c

4. Build:

       cd ../nba2k5
       cmake -S . -B build -DNBA_SDL3_DIR=<SDL3 folder>/cmake -DNBA_IMGUI_DIR=<Dear ImGui folder> -DLIVE_HOME=../nfl2k5
       cmake --build build --config RelWithDebInfo --parallel --target nba2k5

5. Start `build/RelWithDebInfo/NothingButNet.exe`. It finds `game_files` by itself.

## Playing

`build/RelWithDebInfo/NothingButNet.exe` opens the launcher: game files (a folder or a disc image to unpack), display, graphics,
music folder, controls. TIP OFF (or Enter, or Start on a pad) starts the game; `--no-launcher` skips the launcher.

F11: full screen. Escape: back to the launcher; what the game hasn't saved is lost. The game does not save by itself:
Load/Save, User Records (and Save Settings, Save Roster). Saves are in `../saves`. A log, `NothingButNet.log`, is written beside the exe.

Controllers: any pad SDL knows, up to four. A/B/X/Y by position; the shoulders are White (left) and Black (right).
The keyboard map is on the launcher's CONTROLS page.

Your own songs: `../music` (a folder in it = an album). In the game: Extras, Jukebox (the triggers change the album); for the
arena Extras, Arena Music.

## Playing online

The game's own XBOX LIVE menu works with the server of the ESPN NFL 2K5 port (built in). In the launcher's ONLINE page, sign in with
Discord once; after that the game signs in by itself. The account, name and friends are the same as in NFL 2K5 and NHL 2K5.

- Works: Quick Match, OptiMatch, Create a Match, ranked and unranked, NBA rules and Street (the draft too), 24/7 Online with your own
  created players, records and ratings, leaderboards, friends, the latest news. If the other side disappears, the game says so
  and returns to the menu; in a ranked match the one who stayed gets the win.
- Both players need the same version of this port and the same game files. Both play with the disc's rosters.
- Quick Match only looks for matches with NBA rules (the game does that); OptiMatch finds all.
- Not there: leagues, ESPN messages, downloads, voice (ESPN's and Microsoft's own servers).
- The server has to know the game: `server/games/nba2k5/game.txt` of the NFL 2K5 port, either built in or copied to
  `games/nba2k5/` in the server's data folder; then a restart.

`NothingButNet_online.key` beside the exe is the player's key: keep it, give it to nobody.

## Building

After the set-up above, from Git Bash in the folder above this one (`analysis` there is the working copy of `analysis/` here; copy
changes back to commit them):

    analysis/regen.sh    # xbe -> src/recomp/gen, 5 min; after changing seeds or adding a sub_X to d3d_hle.c
    analysis/build.sh    # 7 min in full

`src/recomp/gen` holds the game's own code: never commit it, or any game file.

## How it was made

The executable is a near twin of NFL 2K5's: the same libraries, byte for byte, at other addresses (Direct3D: NFL's minus 0x56AA0).
- `analysis/twin.py <nfl va>`: the same function here, by its code with the addresses masked (needs NFL 2K5's files too).
- `analysis/seed_functions.json`: functions the disassembler misses (first NFL's twins; `add_seeds.py` adds one).
- `src` started as NHL 2K5's ([CENTERICE](https://github.com/dennis48326/CENTERICE)).
- The toolkit is xboxrecomp with changes, `toolkit/xboxrecomp.patch`: the same as CENTERICE's.
- Inside, the project is still `nba2k5` (folder, CMake target, `NBA_` switches). The program was `nba2k5.exe` before; it takes over that one's
  settings, online key and shaders when it finds them beside it.
- `src/d3d_hle.c`: the 17 Direct3D entry points the game calls, and its idle thread (0x39180), which spun on a lock.
- Frame rate: 60; the game asks for 30 in some scenes (vblanks per frame: 0x80E384, set through 0x27840), left as it is.
- Left out of NHL 2K5's: the sync test, the roster fixes, 60 fps scenes.
- Online: `src/live.inc` (Xbox Live's functions, over the shared `nfl2k5/live`) and `src/netplay.inc` (a match: both PCs run all of it and
  exchange only the pads; checksums of the random numbers every tick). A function defined there needs its `_gen` line in
  `d3d_hle.c`, then regen. The pieces of a 24/7 player are exchanged by number; a stall of one picture could lock that up for good
  (the game's own flaw), see `np_in_turn`.

## When something doesn't happen in the game

Look for `resolve VA` in the log first: a function reached only through a pointer can be missed, and then its call does nothing.
`analysis/add_seeds.py <va>=<note>`, regen, build. (0x57F20 was one, in a match.)

- `analysis/tomatch.sh random:7`: start, play into a quick game, press random buttons. `analysis/play.sh do|alive|stop`
- `analysis/see.sh <name>`, `burst.sh <name> <count> <seconds>`: pictures into `analysis/shots`
- `analysis/two.sh`: a second copy with its own saves
- `analysis/xfn.py <va>`, `xref.py <va>`, `scan_gaps.py`, `seed_sweep.py`
- `analysis/live.sh`, `liveto.sh`: a server and two copies (Ann, Bob) on this PC, and the way into each kind of match. Tests of a match:
  `NBA_NET_CHECK=1` (both sides: compares more, writes packets down), `NBA_NET_DELAY`, `NBA_NET_LOSS`, `NBA_NET_HITCH`, `NBA_NET_RELAY=1`,
  `NBA_LIVE_QUARTER=1`, `NBA_NET_SCRAMBLE=1`, `NBA_NET_DUMP` + `dumpcmp.py`. "clock and state" may differ for some ticks there while
  the random numbers stay the same: seen in two played games, where it comes from was not looked for.
- `NBA_FRAME_LOG=1` + `benchsum.py`, `NBA_LAUNCHER_TEST`, `NBA_ESCAPE_AT`, `RECOMP_AUDIO_WAV=<file>`

