# Easy Minigames

**Win the minigames in Red Dead Redemption (PC).**

Easy Minigames is a ScriptHookRDR mod that tips the odds your way in all six minigames. You still sit
down, bet and play; the game itself pays out the winnings and awards achievements.

> **Status:** early release. All six minigames have been tested in game. Not every town may have been
> tried, so please report what you find.

## Features

| Minigame | What the mod does | What you do |
|----------|-------------------|-------------|
| **Poker** | Deals you a royal flush and your opponents strong losing hands. Shows the board, everyone's cards and stacks. | Bet them out of their chips. |
| **Blackjack** | Deals you 21 (A♠ K♠) and the dealer 17. Shows every hand, including the hidden card. | Bet and collect. |
| **Liar's Dice** | Makes every die a six. Shows all dice and the best move. | Follow "Best move" to keep all five dice. |
| **Horseshoes** | Centres both of your shoes on the stake for ringers. | Throw as usual. The shoe jumps to the stake. |
| **Five Finger Fillet** | Presses the correct button at each prompt. | Press the first button of the round, then let go. |
| **Arm Wrestling** | Keeps you at full strength and your opponent tired. | Keep pushing. |

- The mod never writes money, chips, stats or achievements.
- It does nothing while you are not playing a minigame.
- Everything is shown in game. There are no menus, hotkeys or settings.

## Requirements

- Red Dead Redemption for PC
- ScriptHookRDR and an ASI loader

## Installation

1. Install ScriptHookRDR and the ASI loader into your game folder (the one containing `RDR.exe`).
2. Copy `EasyMinigames.asi` into the same folder.
3. Start the game and sit down at a minigame.

## Uninstall

Delete `EasyMinigames.asi` from the game folder.

## Good to know

- **The assists are always on.** To play a fair game, remove the file.
- **Poker:** if you hide one of your royal flush cards with the cheating device, that hand is not rigged.
- **Horseshoes:** an opponent's ringer still cancels yours.
- A game update can change the minigame scripts and break the mod. If something behaves oddly after an
  update, remove the file and report it.

## Reporting bugs

Please include the minigame, the town, your game version, and what you saw compared with what you expected.

---

## Contributing

Bug reports, live test results and pull requests are welcome.

### Build from source

You need:

- [CMake](https://cmake.org/) 3.20 or newer
- [Ninja](https://ninja-build.org/)
- A MinGW-w64 GCC toolchain with C++23 support, such as [w64devkit](https://github.com/skeeto/w64devkit)

With all three on your `PATH`, run from the project folder:

    cmake -S . -B build -G Ninja -DCMAKE_CXX_COMPILER=g++
    cmake --build build

The result is `build/src/EasyMinigames.asi`. Copy it into the game folder with the game closed.

### Project layout

| Path | Contents |
|------|----------|
| `src/main.cpp` | Entry point. Runs each game module once per frame. |
| `src/<game>.cpp` | One module per minigame. |
| `src/cards.cpp` | Deck reordering shared by poker and blackjack. |
| `src/memory.h` | Script memory addressing. |
| `src/overlay.cpp`, `src/scripthook.cpp` | Drawing and ScriptHookRDR exports. |
| `docs/dev-notes.md` | Research notes on the poker script. |
| `tools/readmem.py` | Dumps memory from the running game. |

### Rules for changes

- In-game UI only.
- Never write money, chips, stats or achievements. Wins must come from the game's own payout code.
- Do nothing when the matching minigame script is not running.
- One ASI, one module per game.

## License

MIT. See [LICENSE](LICENSE).
