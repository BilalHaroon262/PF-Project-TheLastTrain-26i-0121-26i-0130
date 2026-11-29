# The Last Train
**CS-1002: Programming Fundamentals (AI & DS) — Semester Project**

A deterministic, terminal-based C++17 rescue and building-exploration simulation. The player navigates a five-floor building, collects items and clues, solves the security-cabinet puzzle, rescues the passenger and cat, restores Lift 2, and prepares the final train while managing Energy and Time.

## Project structure

```text
.
├── CMakeLists.txt
├── README.md
├── include/
│   ├── config.h
│   ├── level.h
│   ├── logger.h
│   ├── physics.h
│   ├── simulator.h
│   ├── state.h
│   ├── switches.h
│   ├── util.h
│   └── viewer_iface.h
├── src/
│   └── core/
│       ├── level.cpp
│       ├── logger.cpp
│       ├── main_core.cpp
│       ├── physics.cpp
│       ├── simulator.cpp
│       ├── switches.cpp
│       ├── util.cpp
│       └── viewer_iface_core.cpp
├── data/
│   ├── building.txt
│   ├── initial-state.txt
│   ├── regular-test.txt
│   ├── perfect-test.txt
│   └── fail-test.txt
├── docs/
└── out/
```

## Requirements

- A C++ compiler with C++17 support (for example, `g++`).
- CMake 3.10 or newer, if using the CMake build.
- Run the program from the project root directory so the relative `data/` and `out/` paths resolve correctly.

## Build and run

### g++

From the project root:

```bash
g++ -std=c++17 -Wall -Wextra -Iinclude src/core/*.cpp -o last_train
./last_train
```


## Game commands

Enter one command per line. Type `help` during the game to display the in-game command list.

| Command | Purpose | Example |
|---|---|---|
| `start <floor> <room>` | Select the starting room before beginning gameplay | `start 1 2` |
| `move <floor> <room>` | Move to a directly connected room | `move 2 1` |
| `inspect` | Inspect the current room and discover available clues | `inspect` |
| `collect <symbol>` | Collect an object in the current room | `collect <` |
| `use <symbol>` | Use an item from inventory in the appropriate location | `use *` |
| `unlock <code>` | Attempt to unlock the security cabinet | `unlock 427` |
| `status` | Display the dashboard and objective checklist | `status` |
| `map` | Display the ASCII building map | `map` |
| `save` | Save the current game state | `save` |
| `load` | Restore a saved game state | `load` |
| `help` | Display available commands | `help` |
| `quit` / `exit` | End the current session | `quit` |

The game uses the symbols shown in `data/building.txt` to identify items. For example, `<` is the Master Key, `*` is the Fuse, and `@` is the Cat Carrier.

## Data and output files

- **`data/building.txt`** — building layout, room connections, and initial room objects. The program loads this map when it starts.
- **`data/initial-state.txt`** — initial Energy, Time, Score, and starting-room settings.
- **`data/regular-test.txt`, `data/perfect-test.txt`, `data/fail-test.txt`** — supplied command sequences for repeatable manual/test runs.
- **`out/savegame.txt`** — saved player state, inventory, objectives, remaining emergency trips, and room contents. Created or updated by the `save` command.
- **`out/game_summary.txt`** — final session report, written when the simulation ends.

The program expects the `out/` directory to exist. Keep it in place when running the project.

## Running the supplied command sequences

From the project root, redirect a test file into the program:

```bash
./last_train < data/regular-test.txt
./last_train < data/perfect-test.txt
./last_train < data/fail-test.txt
```

These files provide predefined command sequences. The program still reads its initial configuration from `data/initial-state.txt`, and save/summary output is written under `out/`.

To repeat a run from the same starting conditions, check the current contents of `out/` before running again. In particular, a test sequence that uses `load` depends on an existing `out/savegame.txt`.

## Implementation overview

The code is organized into small procedural modules and uses primitive variables, arrays, multi-dimensional arrays, and functions:

- **`main_core.cpp`** — initializes the game variables, loads the building and initial state, and starts the simulation.
- **`level.cpp`** — reads the building map and initial-state file and validates starting-room information.
- **`simulator.cpp`** — processes player commands and coordinates game-state changes.
- **`physics.cpp`** — handles movement connectivity and resource changes.
- **`switches.cpp`** — handles locked-door, lift, fuse, and cabinet mechanics.
- **`logger.cpp`** — saves and restores game state and writes the final session report.
- **`util.cpp`** — provides shared helper functions such as input trimming, string comparison, and value clamping.
- **`viewer_iface_core.cpp`** — displays the dashboard, room details, ASCII building map, and objective checklist.

The Viewer Interface displays information passed to it by the simulation; game rules and state changes are handled by the simulation and supporting modules.

## Notes

- The game is designed to use the supplied text files and relative paths. Launch it from the repository root.
- The project uses C++17 and can be built with warnings enabled using `-Wall -Wextra`.
- The supplied test command files are input sequences, not separate executables.
