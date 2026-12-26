<!-- MIT License — Copyright 2025 Artur Iure Vianna Fernandes -->
# Ant — specification 1.0

Players program ant colonies in assembly. A shared C engine drives the terminal and browser. The simulation is deterministic and independent of rendering and playback speed.

## 1. World and ants

- Rectangular grid, no wrapping, eight-neighbor movement; diagonals need no corner clearance.
- A tile is ground, **rock** (static) or **sand** (movable); both block movement. It holds at most one ant, ground energy, and one mark with a lifetime. Energy and marks belong to the coordinates and stay when sand moves over them.
- An ant has: team, class, body size (energy capacity and birth energy), energy, position, birth cycle, stable ID, 8 registers, private memory, instruction pointer, sensing FIFO, inbox FIFO. All numeric state starts at zero.
- Energy is the only resource; there is no HP. Numbers in registers and memory are binary64; energy, sizes and addresses are integers.
- A colony is a set of class files plus a designated starting class (the queen). Each side starts with one queen at full energy. Code is shared per class; VM state is private.
- **Coma:** at 0 energy an ant stays on its tile, does not execute, and its instruction pointer resets to 0. Registers, memory and queues survive. A transfer revives it; an attack on it while at 0 removes it.

## 2. Cycle

1. Expire marks. Snapshot every ant's observations.
2. Every active ant evaluates exactly one instruction against that snapshot, with no mutation.
3. Commit private state and charge fees, using start-of-cycle energy for affordability.
4. Commit builds: larger first, then younger, then lower ID; one per source and destination.
5. Commit other actions: **smaller first, then younger, then lower ID**. Each is validated against the working world. A removed ant's action is cancelled; an ant now at 0 energy still commits.
6. Deliver movement sightings and messages. Advance the cycle and check victory.

An unaffordable instruction takes all remaining energy, has no effect and does not advance. A runtime fault charges the fee and advances, with no writes or queue pops, and is logged.

## 3. Victory

Checked after each full commit.

- **Military:** only one colony has an active (energy > 0) ant.
- **Resource:** at the cycle cap (32,000), more total energy held by the colony's ants. Ground energy and ant count do not score.
- **Draw:** equal energy at the cap, or no active ants on either side.

## 4. Economy

**Spawn cost** = `ceil(50 + size + 0.03·memory² + 0.005·instructions² + 20·eyesight³)`. The 50 is the attempt fee, charged even on failure; the rest is paid only on success. The child has `size` energy, needs a free unblocked adjacent tile, and first acts next cycle.

**Fees per instruction:**

| Instruction | Energy |
|---|---:|
| `move` | `clamp(ceil(10·size/8000), 2, 20)` |
| `harvest`, `deposit` | 5 |
| `attack` | 15 |
| `spawn` (attempt) | 50 |
| `build` | 30 |
| `mark` | 1 + `ceil(0.04·TTL)` |
| `sense`, `send`, `recv`, `read` | 1 |
| all others | 0 |

Failed and blocked actions still pay.

**Transfer limits** (acting ant's size `s`): harvest `floor(0.30·s)`, attack `floor(0.65·s)`, deposit `floor(0.70·s)`. Transfers are also limited by source energy and receiver room.

**Limits:** size 1–20,000; memory 0–1,024; 1–512 instructions per class; 24 classes per colony; 256 living ants in the whole match; eyesight 0–8; mark TTL 1–1,200; sensing queue 64; inbox 16.

All values above are configurable and validated; fees may be 0.

## 5. Language

```asm
.class scout
.size 250
.memory 4
.eyesight 0          ; optional, default 0
.const LIMIT 100
.tune REFUEL 900 700 1100 100 ; global grid parameter
.enum SEEK, RETURN   ; 0, 1, ...

start:
    energy -> [0]
    set-l [0], LIMIT -> r2
    goto refuel if r2
    rand 9 -> r1
    move r1
    goto start
refuel:
    harvest
    goto start
```

- One instruction per line; `;` or `#` comments; `label:` may precede an instruction. Falling off the end wraps to the start.
- Class, label and constant names are case-sensitive; opcodes and registers are not.
- `.tune NAME INITIAL MIN MAX STEP` declares a colony-wide read-only numeric constant, available in every class regardless of declaration order. Names must be unique and cannot collide with builtins, registers, labels or constants. STEP > 0; INITIAL and MAX lie on the finite grid starting at MIN. At most 128 parameters, 1,000,001 points per grid. Tunables substitute as immediate operands (including array indices and memory addresses), not class metadata. The native tuner searches these grids without changing VM semantics.
- **Value operand:** literal, constant, `r0`–`r7`, a read-only tile array, or `[x]` memory (x = literal, constant or register; no nesting or arithmetic).
- **Destination:** `r0`–`r7` or `[x]`. Multiple destinations must be distinct.
- All inputs and addresses are read before any write.
- Faults: address out of range, non-finite result, invalid direction or operand. Static errors are rejected at assembly.
- Built-in constants: `EMPTY = -2147483648`, `GROUND 0`, `FRIEND 1`, `ENEMY 2`, `ROCK`/`OBSTACLE 3`, `OUTSIDE 4`, `SAND 5`.

### Directions

| 0 top-left | 1 top | 2 top-right |
|---|---|---|
| 3 left | 4 here | 5 right |
| 6 bottom-left | 7 bottom | 8 bottom-right |

Aliases: `nw n ne w stay e sw s se`. A direction may also be any value operand equal to 0–8. x grows rightward, y downward.

### Instructions

| Syntax | Effect |
|---|---|
| `mov a -> d` | Copy |
| `add/sub/mul/div/mod a, b -> d` | Arithmetic; float division |
| `floor/ceil/abs/sqrt/sin/cos a -> d` | Scalar math (radians) |
| `atan2 y, x -> d` | Angle |
| `set-g/set-l/set-ge/set-le/set-e/set-ne a, b -> d` | 1 or 0 |
| `goto LABEL`, `goto LABEL if a` | Unconditional jump; conditional jump when nonzero |
| `rand n -> d` | Seeded integer in [0, n) |
| `energy -> d`, `position -> x, y` | Own state |
| `obstacle-count -> d`, `friend-count -> d`, `enemy-count -> d` | Number among the eight neighbours; outside counts as obstacle |
| `total-energy -> d`, `total-marks -> d` | Sum of ground energy, count of marked tiles, including here |
| `strongest-mark -> direction, value`, `weakest-mark -> direction, value` | Longest / shortest remaining TTL. Ties lowest direction. No mark: 4, EMPTY |
| `dist x1, y1, x2, y2 -> d` | Euclidean distance |
| `inner x1, y1, x2, y2 -> d` | Dot product |
| `scale x, y, k -> dx, dy` | Scale vector |
| `vecSum x1, y1, x2, y2 -> dx, dy` | Add vectors |
| `vecSub x1, y1, x2, y2 -> dx, dy` | First minus second |
| `dirTo x1, y1, x2, y2 -> d` | Direction from first point to second, by signs |
| `colinear x1, y1, x2, y2, tol -> d` | 1 if absolute determinant ≤ tol (tol ≥ 0) |
| `clamp v, lo, hi -> d` | Bound v; fault if lo > hi |
| `move dir` | Step to an empty unblocked tile; `here` is a paid no-op |
| `harvest` | Take ground energy under self |
| `deposit dir, a` | Give `a` (integer ≥ 0) to the ant there; to the ground if empty or `here` |
| `attack dir` | Steal from an adjacent ant, friend or foe; removes a comatose one |
| `spawn CLASS, dir` | Create a child |
| `build from, to` | Move adjacent sand to an empty unblocked adjacent tile; size ≥ 2,200; neither is `here` |
| `mark a, ttl` | Write on own tile; visible from the next cycle for `ttl` cycles; `EMPTY` clears |
| `read -> d` or `read -> d, t` | Own tile's mark and remaining lifetime |
| `send a` | Broadcast a number (not `EMPTY`) |
| `recv -> x, y, a` | Pop a message with sender position; empty gives (-1, -1, EMPTY) |
| `sense -> x, y, tag` | Pop a movement sighting; empty gives (-1, -1, OUTSIDE) |

## 6. Perception and communication

**Touch (free, all ants):** seven read-only arrays, indexed by direction code 0–8 (including here=4). Indices may be an integer literal, constant, register, or private memory reference `[x]`, e.g. `food[[0]]`. No further nesting. Literal invalid indices are assembly errors; computed invalid indices fault. Writes are rejected. Values come from the start of the cycle, irrespective of eyesight.

| Array | Value |
|---|---|
| `food[i]` | Ground energy, 0 outside |
| `tags[i]` | GROUND, FRIEND (including self), ENEMY, ROCK, OUTSIDE, SAND |
| `obstacles[i]` | 0, ROCK, OUTSIDE or SAND |
| `friends[i]`, `enemies[i]` | 0 or 1 |
| `marks[i]` | Mark value, EMPTY if absent |
| `ttls[i]` | Remaining lifetime or 0 |

Marks have no owner. Summary instructions have a base fee of zero and take one cycle. Old directional scalar observations and the separate memory read/write opcodes are not supported. Use `mov` for all private memory transfers.

**Eyesight (square radius, ignores walls):**
- `sense` receives only other ants' successful moves ending within range: destination and FRIEND/ENEMY. Full queue drops the oldest.
- `send` reaches every ant, friend or enemy, that sees the sender's position; blind ants can send but not receive. Full inbox drops the new message.
- Delivery uses positions after movement. Newborns do not receive that cycle's events. Nothing is readable before the next cycle.

## 7. Maps

Default 64×64. Three presets:

| Preset | Terrain | Rock threshold | Resource threshold | Energy per tile | Share of walls that is sand |
|---|---|---:|---:|---|---:|
| Rich Cave | Perlin | 0.18 | −0.02 | 120–1,400 | 0.18 |
| Desert | Perlin | 0.43 | 0.33 | 45–350 | 0.65 |
| Maze | DFS corridors (width 3, pitch 5) | n/a | 0.08 | 100–850 | 1.0 |

Generation:
- Separate seeded Perlin fields: terrain at `((x+0.37)/5.5, (y+0.73)/5.5)`, resources at `((x+9.81)/4, (y+17.23)/4)`.
- Energy = `round(min + (max−min)·clamp((noise−threshold)/0.48, 0, 1))`.
- Queens: same connected component, within 4 path steps of energy, at least 10 path steps apart, each with a free neighbor. Prefer well-separated sites (≥ 72% of the farthest option) near energy; randomize seats.
- Up to 24 deterministic retries, then an error.

Randomness: FNV-1a 32-bit hash of seed strings into mulberry32. `rand` is seeded per (match seed, cycle, ant ID).

## 8. Fixed maps and campaign

```text
antmap 1
name: sand-gate
cycles: 8000
food a 120
food b 1400
map:
########
#0.a%..#
#..a%b1#
########
```

Rectangular map, 1–96 tiles per dimension. Characters: . ground, # rock, % sand, 0/1 start positions, a–z food levels. Additional lines `at X Y AMOUNT` set specific energy amounts (coordinates zero-based). Exactly one start 0 required; duel requires start 1. Unusual connectivity is legal. Explicit CLI `--cycles` overrides a fixed map cap.

Campaign fixtures preserve all 14 original grids, seeds and solo/duel goals. Starting queen size 16,000. Solo: survive until cap and net-deplete at least half the ground energy. Duel: win with no faults. Submit unlocks the next level. Because prior colonies were deliberately deleted, fresh example opponents replace them; difficulty ranking is not preserved. Manifest: `maps/campaign/manifest.txt`.

## 9. Native and browser contracts

- Native `ant match|tournament|check|campaign|serve` and `antquery`; no JavaScript simulator. Input colonies consist of `colony.json` (id/name/queen/files) and class files. The C library takes in-memory sources.
- `ant serve` uses a single in-memory session, localhost 127.0.0.1 only. Host/Origin checks; saves under colonies/ and maps/ using confined directory handles.
- Emscripten compiles the same headers into embedded Wasm. The root index uses relative static paths; GitHub Actions builds and deploys the complete site. No historical profiles or tournament archives.
- JSON schema 1: report version, map/colony hashes, seed, seat, result, per-team energy/count/awake, births, deaths, peak, faults, opcode counts and fees, optional timeline.
- Snapshot format 1: magic ANTSNAP1; records H (inputs and settings, initial world and sources), S (cycle, result, sparse world, all ants, optional state/queues), D (debug events), I (index of cycle and offset). Prefix: type byte, little-endian u32 payload length and u32 FNV-1a checksum. Payload numbers fixed width LE u32/u64 or IEEE binary64; strings u32 bytes + UTF-8. No struct dumps. Read through antquery; replay is same-engine only.
- `--every 0` produces replay inputs and empty index. Cycle 0/final mandatory otherwise. Optional sections, filter, cycle range and debug history configured using CLI or record config.
