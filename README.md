# The Last Train (CS-1002 Programming Fundamentals, Fall 2026)

A text-based rescue game in C++17. The player explores a 5-floor, 4-room-per-floor building,
collects items, solves puzzles, rescues a passenger and a cat, and catches the last train.
It uses only plain `int`, `char`, `bool`, arrays, pointers and references. There are no structs and no classes.

**Team:** Haiqa Ashfaq (26i-2547, Member 1) and Marwa Noor (26i-2544, Member 2)

## Build and run
```bash
g++ -std=c++17 -Wall -Wextra -Iinclude src/core/*.cpp -o last_train
./last_train
```
Run it from the project folder, because the game reads `data/building.txt` and `data/initial-state.txt`
and writes into `out/`.

## How to play
1. Type a starting room such as `F1-R2`. Rooms that cannot reach every goal are refused.
2. Commands: `move F3-R2`, `inspect`, `collect <`, `use %`, `unlock 427`, `map`, `goals`, `save`, `help`, `quit`.
3. Rules: Energy and Time run from 0 to 100. If either reaches 0, you lose.
   Blocked or wrong actions cost nothing.

| Action | Energy | Time |
|---|---|---|
| Door or stairs | -2 | -1 |
| Window | -3 | -2 |
| Lift | -4 | -3 |
| Inspect, collect, use | -1 | -1 |
| Energy Pack / Toolkit / Observation Token | +25 / +15 / +15 Time | |

Maximum score is 520.

## Folder layout
| Folder | Contents |
|---|---|
| `include/` | header files (declarations) |
| `src/core/` | source files (definitions) |
| `data/` | `building.txt`, `initial-state.txt` and the test input scripts `test_*.txt` |
| `out/` | files the game writes, plus saved example runs |
| `docs/` | `Flowchart.png`, `ConsoleUI.png`, `Project_Diagram.jpg` |

## Who wrote what
| Member | Files |
|---|---|
| Member 1 (Haiqa) | `level.cpp`, `physics.cpp`, `logger.cpp`, `main_core.cpp` |
| Member 2 (Marwa) | `util.cpp`, `viewer_iface_core.cpp`, `simulator.cpp`, `switches.cpp` |

## Reproducible results (determinism)
The game has no randomness and reads no clock. The same start room and the same commands always give the same
numbers. Test it by running the same script twice and comparing:
```bash
./last_train < data/test_win.txt > run1.txt
./last_train < data/test_win.txt > run2.txt
cmp run1.txt run2.txt && echo SAME
```

## Test scripts in data/
| File | What it shows |
|---|---|
| `test_win.txt` | a full winning run, final score 520/520 |
| `test_loss.txt` | running out of Energy/Time, which gives DEFEAT |
| `test_blocked_and_bad_input.txt` | locked door, Lift 2 offline, wrong commands, no cost for rejected actions |
| `test_bad_start_room.txt` | rejected start rooms, then a valid one |
| `test_save_quit.txt` | writes `out/savegame.txt` |

Run any of them with `./last_train < data/test_win.txt`.

## Output files (in out/)
- `savegame.txt` is the saved state.
- `game_summary.txt` is the final report (victory or defeat).
- `resource_log.txt` lists Energy and Time after each action (CSV).
- `*_victory.txt`, `*_defeat.txt` and `test_*_console.txt` are saved example runs.

## Memory
The Energy/Time logs are dynamic arrays (`new int[32]`). They double in size when full and are freed with
`delete[]` before the game ends.
