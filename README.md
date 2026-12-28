<pre>
           ____  __                 __            ________________  _____
          / __ \/ /___ _____  ___  / /_______    /_  __/ ____/ __ \/ ___/
         / /_/ / / __ `/ __ \/ _ \/ __/ ___(_)    / / / __/ / / / /\__ \
        / ____/ / /_/ / / / /  __/ /_(__  )      / / / /___/ /_/ /___/ /
       /_/   /_/\__,_/_/ /_/\___/\__/____(_)    /_/ /_____/\____//____/
      
                         ____________  ___   __ __ _ __
                        /  _/ ____/  |/  /  / //_/(_) /_
                        / // / __/ /|_/ /  / ,<  / / __/
                      _/ // /_/ / /  / /  / /| |/ / /_
                     /___/\____/_/  /_/  /_/ |_/_/\__/
</pre>

# Planets: TEOS - IGM Kit

A kit in C for writing add-on games for *Planets: The Exploration of Space* (Planets: TEOS), the BBS space trading
game. One source file makes an add-on for the Linux and Windows doors and for the Major BBS / Worldgroup module.

Original developer of the game: Robinson Technologies (RTS), Seth Able Robinson.
Copyright (C) 1992-2026 Elwynor Technologies. GNU Affero General Public License v3 or later.

## What an IGM is

An IGM (In Game Module) is a small game inside the game. The sysop puts it on a planet; players find it in that
planet's menu, play, and come back to their ship. You write three short functions (somebody comes in, somebody typed
a line, the visit is over) and the kit does the rest: the caller's connection, colours, paging, time limits, hang-ups
and the locking of the game's files.

| The game | Is an IGM from this kit possible? |
|---|---|
| Door for Linux (x86-64) and Windows (64 bit), version 2.1 or later | yes, as a program of its own |
| Module RTSPTEOS for The Major BBS 10, Worldgroup 3.2 and Worldgroup 2, version 2.1 or later | yes, as a module (DLL) of its own |
| Door for DOS | **no.** It runs DOS add-ons as it always did; this kit does not make them |
| Door version 2.03 or older | no |

The kit is for C only. There is no Pascal version.

## What it can and cannot change

| An IGM can | An IGM cannot |
|---|---|
| change the visiting player's own trader: credits, bank, experience, cargo, fighters, shields, holds, torpedoes, power, jumps, the ship and its limits, the planet he is at, alignment, quest and a few more | change another player's trader |
| look at planets, items, ship types and other traders (a cloaked trader's planet stays hidden) | change planets, prices, ships, cartels or computer traders |
| send letters to other players (20 a visit) and put items in the daily news (5 a visit) | change the trader's own name, cartel membership, the "on now" mark or the fields the game keeps for itself |
| note something in eight numbers of the trader's record: seven are cleared every game day, one stays | add menus or commands anywhere but on the planet the sysop chose |

Every change is checked. A value out of its range, or more than the ship can carry, is refused, and then nothing of that
save is stored. The full list with all limits is in [igmkit.doc](igmkit.doc), section 6.

These rules hold for IGMs that use the kit's functions. They are not a wall against a hostile program: an IGM runs with
the rights of the BBS, so sysops should install only those they trust.

## What you need to build

| Target | You need |
|---|---|
| Linux door | gcc or clang |
| Windows door | Visual Studio with the C++ tools; or, on Linux, MinGW-w64 |
| Module for The Major BBS 10 | the Major BBS 10 development tree and Visual Studio 2026 (toolset v145; for another version see igmkit.doc, section 9) |
| Module for Worldgroup 3.2 | the Worldgroup 3.2 developer's kit and its Borland C++ 5 |
| Module for Worldgroup 2 | the Worldgroup 2 developer's kit and its Borland C++ 4.5 |

You need only the tools of the targets you want. The compilers and the BBS developer's kits are not part of this kit.
To try an IGM you also need the game itself.

## Quick start: a door IGM

Build the example, *The Salvage Yard*:

    Linux     kit/build.sh salvage/salvage.c
    Windows   kit\build.bat salvage\salvage.c    (in the "x64 Native Tools Command Prompt")

`build.sh` also makes `salvage.exe` if MinGW-w64 is installed. Install the program as described below and try it with
`./start.sh 0 -local` or `start.bat 0 -local` in the game's directory.

For your own IGM make a folder beside `salvage`, copy `salvage.c` into it under a new name, change it and build it the same way. The smallest one possible
is in igmkit.doc, section 4.

## Quick start: a module

1. Get your IGM to work as a door first. In the BBS a mistake can stop the whole system.
2. Each IGM has its own folder beside `kit`; all of them build with the code in `kit`. Copy the directory `salvage` beside the original and put your own name in place of `ELWSALV`, `elwsalv` and `salvage`,
   in the files and in their names. igmkit.doc, section 9, goes through it step by step.
3. Build it:

       The Major BBS 10   msbuild elwsalv.vcxproj /p:Configuration=Release /p:Platform=Win32 /p:SolutionDir=C:\V10\
       Worldgroup         make -fELWSALV.MAK

   Run these in the IGM's folder. `C:\V10\` stands for the top of your Major BBS 10 development tree. The import
   libraries of the Planets module are in `kit/lib`.

## Installing an IGM (sysops)

**Linux and Windows door**

1. Put the program in a directory below the game, for instance `igms`.
2. Run PLANCFG, choose (I)GM Control, go to a planet with `]` and select an empty line.
3. Enter a name for the menu and the command: `igms/salvage *` on Linux, `igms\salvage.exe *` on Windows. The `*`
   becomes the node number. A `?` beside an entry means that its program is not there.

Players must enter the game through `start.sh` or `start.bat`. IGMs are not available to callers on a serial line.
To remove an IGM delete its line, then its program.

**Major BBS / Worldgroup module**

1. Copy the `.DLL`, and the `.MSG` and `.MDF` files from the IGM's `Dist` folder, to the BBS directory and restart the BBS. No menu page is needed.
2. In Planets open the sysop editor, (I)GMs on the planets, and choose a planet, a line and the IGM.

To remove it empty the line in the sysop editor, then delete the three files.

## Files

| File | What |
|---|---|
| `igmkit.doc` | the manual: how to write an IGM, all functions, all limits, the module, a checklist |
| `kit/` | what every IGM uses; you do not change it |
| `kit/teosigm.h` | the interface; the only file an IGM has to include |
| `kit/teosrec.h` | the records of the game |
| `kit/teosrul.c`, `kit/teosrul.h` | the rules about what may be changed |
| `kit/igmhost.c` | makes a door program of your source |
| `kit/igmmod.c` | makes a BBS module of your source; it has the module's `init__` routine |
| `kit/build.sh`, `kit/build.bat` | build a door IGM |
| `kit/lib/` | import libraries of the module RTSPTEOS, one for each BBS version |
| `salvage/` | the example, The Salvage Yard; your IGMs go in folders like it |
| `salvage/salvage.c` | the game itself, the same for the door and the module |
| `salvage/igmname.h` | the module's names, including that of its `init__` routine |
| `salvage/elwsalv.*`, `salvage/elwsalv_exp.def` | the module's project, make file and headers |
| `salvage/Dist/` | the module's release files: `.DOC`, `.MSG`, `.MDF` and the ZIPs |
| `LICENSE` | the licence |

Most files have DOS line ends because the BBS tools need them; `build.sh` has Unix line ends. Please keep it that way.

## Licence

The kit is free software under the GNU Affero General Public License, version 3 or (at your option) any later version:
see [LICENSE](LICENSE). It comes without any warranty.

**IGMs built with this kit are under the AGPL v3 too, and must ship with their source.** Every such IGM contains code of
the kit. If you give one to others, in any form and at any price, you must

- put it under the AGPL, version 3 or later,
- include its complete source or a clear offer of it as the licence describes,
- keep the copyright notices and include the licence text.

If you change an IGM of somebody else, or the kit, and let callers play it on your BBS, section 13 of the licence asks you
to offer those callers your source.
