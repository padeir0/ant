# Ant — specification 2.1

Players program ant colonies in assembly. A shared C engine drives the terminal and browser. The simulation is deterministic and independent of rendering and playback speed.

## 1. World and ants

- Rectangular grid, no wrapping, eight-neighbor movement; diagonals need no corner clearance.
- A tile is ground, **rock** (static) or **sand** (movable); both block movement. It holds at most one ant, ground energy, and one mark with a lifetime. Energy and marks belong to the coordinates and stay when sand moves over them.
- An ant has: team, class, body size (energy capacity and birth energy), energy, position, birth cycle, stable ID, 8 registers, private memory, instruction pointer, inbox FIFO. All numeric state starts at zero.
- Energy is the only resource; there is no HP. Numbers in registers and memory are binary64; energy, sizes and addresses are integers.
- A colony is a set of class files plus a designated starting class (the queen). Each side starts with one queen at full energy. Code is shared per class; VM state is private.
- **Coma:** at 0 energy an ant stays on its tile, does not execute, and its instruction pointer resets to 0. Registers, memory and queues survive. A transfer revives it; an attack on it while at 0 removes it.

## 2. Cycle

1. Expire marks. Snapshot every ant's observations.
2. Every active ant evaluates exactly one instruction against that snapshot, with no mutation.
3. Commit private state and charge fees, using start-of-cycle energy for affordability.
4. Commit builds: larger first, then younger, then lower ID; one per source and destination.
5. Commit other actions: **smaller first, then younger, then lower ID**. Each is validated against the working world. A removed ant's action is cancelled; an ant now at 0 energy still commits.
6. Deliver messages. Advance the cycle and check victory.

An unaffordable instruction takes all remaining energy, has no effect and does not advance. A runtime fault charges the fee and advances, with no writes or queue pops, and is logged.

## 3. Victory

Checked after each full commit.

- **Military:** only one colony has an active (energy > 0) ant.
- **Resource:** at the cycle cap (32,000), more total energy held by the colony's ants. Ground energy and ant count do not score.
- **Draw:** equal energy at the cap, or no active ants on either side.

## 4. Economy

**Construction cost** = `ceil(size + 0.03·memory² + 0.005·instructions² + 100·radius³)`. A spawn pays this cost on success, in addition to the 50-energy attempt fee (charged even on failure). Every designated starting class must have construction cost at most 16,000, excluding the attempt fee; its starting energy is its body size, not this budget. The child has `size` energy, needs a free unblocked adjacent tile, and first acts next cycle.

**Fees per instruction:**

| Instruction | Energy |
|---|---:|
| `move` | `clamp(ceil(10·size/8000), 2, 20)` |
| `harvest`, `deposit` | 5 |
| `attack` | 15 |
| `spawn` (attempt) | 50 |
| `build` | 30 |
| `mark` | 1 + `ceil(0.04·TTL)` |
| `send`, `recv`, `read` | 1 |
| all others | 0 |

Failed and blocked actions still pay.

**Transfer limits** (acting ant's size `s`): harvest `floor(0.30·s)`, attack `floor(0.65·s)`, deposit `floor(0.70·s)`. Transfers are also limited by source energy and receiver room.

**Limits:** size 1–20,000; memory 0–1,024; 1–512 instructions per class; 24 classes per colony; 256 living ants in the whole match; sensing radius 0–8; mark TTL 1–1,200; inbox 16.

Rules coefficients and limits are configurable and validated; the starting-class budget is fixed at 16,000. Fees may be 0.

## 5. Language

```asm
.class scout
.size 250
.memory 4
.radius 1            ; optional, default 0 (blind)
.const LIMIT 100
.tune REFUEL 900 700 1100 100 ; global grid parameter
.enum SEEK, RETURN   ; 0, 1, ...

start:
    goto refuel if energy < LIMIT
    rand-dir -> r1, r2
    goto start if tags[r1,r2]
    move r1, r2
    goto start
refuel:
    harvest
    goto start
```

- One instruction per line; `;` or `#` comments; `label:` may precede an instruction. Falling off the end wraps to the start.
- Class, label and constant names are case-sensitive; opcodes and registers are not.
- `.tune NAME INITIAL MIN MAX STEP` declares a colony-wide read-only numeric constant, available in every class regardless of declaration order. Names must be unique and cannot collide with builtins, registers, labels or constants. STEP > 0; INITIAL and MAX lie on the finite grid starting at MIN. At most 128 parameters, 1,000,001 points per grid. Tunables substitute as immediate operands (including array indices and memory addresses), not class metadata. The native tuner searches these grids without changing VM semantics.
- **Value operand:** literal, constant, `r0`–`r7`, `energy`, `pos-x`, `pos-y`, a read-only tile array with two offsets, or `[x]` memory (x = literal, constant or register; no nesting or arithmetic).
- **Special registers:** `energy` (ant energy), `pos-x`, and `pos-y` (absolute position) are read-only, case-insensitive live start-of-cycle values, valid anywhere a register may be read, including indices. They are not compile-time constants. They cost no extra instruction, fee or memory; writes are assembly errors. To retain a sample, copy with `mov`.
- **Destination:** `r0`–`r7` or `[x]`. Multiple destinations must be distinct.
- All inputs and addresses are read before any write.
- Faults: address out of range, non-finite result, invalid offset or operand. Static errors are rejected at assembly.
- Built-in constants: `EMPTY = -2147483648`, `GROUND 0`, `FRIEND 1`, `ENEMY 2`, `ROCK`/`OBSTACLE 3`, `OUTSIDE 4`, `SAND 5`.

### Built-in economic constants

| Name | Value |
|---|---|
| `CAPACITY`, `CAPACITY(CLASS)` | Current or named class maximum energy |
| `CONSTRUCTION_COST`, `CONSTRUCTION_COST(CLASS)` | Current or named class construction price (without spawn attempt) |
| `SPAWN_COST(CLASS)` | Named class construction price plus spawn attempt fee |
| `FEE_MOVE` | Actual size-dependent move fee |
| `FEE_HARVEST`, `FEE_DEPOSIT`, `FEE_ATTACK`, `FEE_BUILD`, `FEE_SPAWN`, `FEE_SEND`, `FEE_RECV`, `FEE_READ` | Configured fees; spawn is attempt only |
| `FEE_MARK_BASE`, `FEE_MARK_TTL_RATE` | Mark fee base and per-TTL rate |
| `FEE_MARK(TTL)` | Base + ceil(TTL × rate), for a valid literal, constant or tunable TTL |

Economic constants are case-sensitive; `FEE_` names, `CAPACITY`,
`CONSTRUCTION_COST` and `SPAWN_COST` are reserved. They use actual
rules, including overrides, and final assembled class metadata/instruction
counts (forward class references permitted). They substitute as immediate
operands; they cannot affect metadata or instruction counts. Unknown classes
and invalid compile-time TTL are errors.

### Conditions

A condition is either a VALUE operand (true iff nonzero) or two VALUE
operands separated by `==`, `!=`, `<`, `<=`, `>`, or `>=`.
`goto LABEL if CONDITION` branches on truth; `set DESTINATION if CONDITION`
always writes 1 or 0. `and` and `or` combine two values using the same
nonzero truthiness, evaluate both operands, and return 1 or 0. No compound
expressions or short-circuiting. For negation use `set r0 if r0 == 0`.
All operations use one instruction and one cycle, with configurable fees.
The old `energy`, `position` and six `set-*` opcodes are removed.

### Offsets

Coordinates increase rightward (x) and downward (y). Tile arrays and physical actions use relative pairs `dx,dy`; (0,0) is the ant's own tile. Physical action components must be integers from -1 to 1, regardless of sensing radius. Direction codes and aliases are not supported.

### Instructions

| Syntax | Effect |
|---|---|
| `mov a -> d` | Copy |
| `add/sub/mul/div/mod a, b -> d` | Arithmetic; float division |
| `floor/ceil/abs/sqrt/sin/cos a -> d` | Scalar math (radians) |
| `atan2 y, x -> d` | Angle |
| `set d if CONDITION` | Write boolean 1 or 0 |
| `and/or a, b -> d` | Logical conjunction/disjunction; 1 or 0, both inputs evaluated |
| `goto LABEL`, `goto LABEL if CONDITION` | Unconditional or conditional jump |
| `rand n -> d` | Seeded integer in [0, n) |
| `rand-dir -> dx, dy` | Uniform seeded adjacent offset, excluding (0,0); ignores terrain |
| `argmax/argmin FIELD [where PREDICATE] [within R] -> dx, dy, value` | Spatial extremum |
| `find PREDICATE [within R] -> dx, dy` | First matching tile |
| `obstacle-count -> d`, `friend-count -> d`, `enemy-count -> d` | Number within the sensing square, excluding self; outside counts as obstacle |
| `total-energy -> d`, `total-marks -> d` | Sum of ground energy, count of marked tiles within the sensing square, including here |
| `strongest-mark -> dx, dy, value`, `weakest-mark -> dx, dy, value` | Longest / shortest remaining TTL within radius. Ties row-major (dy, then dx). No mark: 0, 0, EMPTY |
| `dist x1, y1, x2, y2 -> d` | Euclidean distance |
| `inner x1, y1, x2, y2 -> d` | Dot product |
| `scale x, y, k -> dx, dy` | Scale vector |
| `vecSum x1, y1, x2, y2 -> dx, dy` | Add vectors |
| `vecSub x1, y1, x2, y2 -> dx, dy` | First minus second |
| `dirTo x1, y1, x2, y2 -> dx, dy` | Componentwise sign of target minus source (one-tile step, not pathfinding) |
| `colinear x1, y1, x2, y2, tol -> d` | 1 if absolute determinant ≤ tol (tol ≥ 0) |
| `clamp v, lo, hi -> d` | Bound v; fault if lo > hi |
| `move dx, dy [-> d]` | Step to an empty unblocked tile; optional flag 1 on actual movement, 0 on attempted failure |
| `harvest` | Take ground energy under self |
| `deposit dx, dy, a` | Give `a` (integer ≥ 0) to the ant there; to the ground if empty or (0,0) |
| `attack dx, dy` | Steal from an adjacent ant, friend or foe; removes a comatose one |
| `spawn CLASS, dx, dy [-> d]` | Attempt birth; optional flag 1 on actual success, 0 on attempted failure |
| `build fx, fy, tx, ty` | Move adjacent sand to an empty unblocked adjacent tile; size ≥ 2,200; neither offset is (0,0) |
| `mark a, ttl` | Write on own tile; visible from the next cycle for `ttl` cycles; `EMPTY` clears |
| `read -> d` or `read -> d, t` | Own tile's mark and remaining lifetime |
| `send a` | Broadcast a number (not `EMPTY`) |
| `recv -> x, y, a` | Pop a message with sender position; empty gives (-1, -1, EMPTY) |

Optional move/spawn results: input and destination addresses are validated against
the start-of-cycle state; a valid affordable attempt writes its result at
action commit, after contest priority is determined. For `move`, a blocked,
occupied, outside or self tile yields 0 (including the paid (0,0) no-op);
an actual change of tile yields 1. For `spawn`, those failures, reaching
the population cap or insufficient construction funds yield 0; a created
child yields 1. Commit-time occupancy is authoritative, including contests
and tiles vacated earlier in the same cycle. Operand faults, unaffordable
attempt fees, and removed actors produce no result write. Comatose surviving
actors retain results. Attempt fees and construction pricing remain unchanged.
Omitting the optional destination preserves existing instruction behavior.

## 6. Perception and communication

**Sensing (fresh, square radius, ignores walls):** seven read-only arrays indexed by relative coordinates, e.g. `food[-2,1]` or `food[[0],r1]`. Each offset is a literal, constant, register or private-memory reference, with no nested tile arrays. Both components must be integers in [-radius, radius]; literal violations are assembly errors, computed violations fault. A blind ant (radius 0) reads only (0,0), so `food[0,0]` reads the current tile even without sensing neighbors; outside-map tiles use OUTSIDE and zero food/TTL. All reads observe start-of-cycle state, not an event history. Increased radius costs 100·radius³ at construction (0, 100, 800, 2700, ...). Radius is class metadata, fixed for the ant's lifetime.

| FIELD (bare in queries) | Array read | Value |
|---|---|---|
| `food` | `food[dx,dy]` | Ground energy, 0 outside |
| `tags` | `tags[dx,dy]` | GROUND=0, FRIEND=1 (including self), ENEMY=2, ROCK/OBSTACLE=3, OUTSIDE=4, SAND=5 |
| `obstacles` | `obstacles[dx,dy]` | 0 for non-obstacles, ROCK=3, OUTSIDE=4 or SAND=5 |
| `friends` | `friends[dx,dy]` | 1 for friendly ant (including self), 0 otherwise |
| `enemies` | `enemies[dx,dy]` | 1 for enemy ant, 0 otherwise |
| `marks` | `marks[dx,dy]` | Mark value, EMPTY if absent |
| `ttls` | `ttls[dx,dy]` | Remaining mark lifetime or 0 |

**Spatial queries:** `FIELD` is exactly one of the seven bare names above:
`food`, `tags`, `obstacles`, `friends`, `enemies`, `marks`, `ttls`.
These names are case-insensitive. They may be used as the field of `argmax`/`argmin` and on the
left of a `where`/`find` predicate. A predicate is a field nonzero test
or `FIELD COMPARISON VALUE`,
where VALUE is an ordinary scalar operand evaluated once. Radius R defaults
to the class radius, must be integral in [0, radius], and may be dynamic.
Literal violations are assembly errors; computed violations fault. Search
only in-world tiles, excluding (0,0); include rock, sand and ants unless
filtered out. Consequently `within 0` always finds nothing; use
`food[0,0]` to inspect food here (available even at radius 0). Outside values can only be read
with array indices, not found in queries. A bare `marks` predicate is true even
when absent (EMPTY is nonzero); use `ttls > 0` or `marks != EMPTY` to
find marked tiles. Select the first row-major match for `find`; extrema also
break ties row-major. No result: (0,0) or (0,0,EMPTY) respectively. EMPTY is a
numeric field value and can be a legitimate selected value (use coordinates
to distinguish). Queries are observations, not actions; they do not reserve
tiles, move or guarantee paths. They each take one cycle and default to
zero fee, like `rand-dir`, `set`, `and` and `or`. `rand-dir` maps
the existing seeded integer in [0,8) to row-major adjacent offsets.

```asm
argmax food where tags == GROUND within 1 -> r0, r1, r2
goto wander if r2 <= 0
move r0, r1 -> r3
; r3 is 1 only if the ant actually moved
```

Marks have no owner. Summaries cover the entire sensing square; counts exclude the observer and totals/mark searches include the center. Each instruction still takes one cycle. Summary instructions and direct array reads have zero base fee. Use `mov` for private memory transfers.

**Messaging:** `send` reaches every other existing ant (friend or enemy) whose own sensing radius includes the sender, based on positions after movement; no wall occlusion. Blind ants may send but cannot receive from another tile. Full inbox drops the new message. Newborns do not receive until their next cycle. Delivered messages are readable next cycle and retain the sender's position at broadcast time.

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

Campaign fixtures preserve all 14 original grids, seeds and solo/duel goals. Starting class construction budget 16,000 (excluding attempt fee), as in all matches. Solo: survive until cap and net-deplete at least half the ground energy. Duel: win with no faults. Submit unlocks the next level. Because prior colonies were deliberately deleted, fresh example opponents replace them; difficulty ranking is not preserved. Manifest: `maps/campaign/manifest.txt`.

## 9. Native and browser contracts

- Native `ant match|tournament|exaustive-tournament|check|tune|campaign|serve` and `antquery`; no JavaScript simulator. Input colonies consist of `colony.json` (id/name/queen/files) and class files. The C library takes in-memory sources.
- Native tournament: the default tournament uses a deterministic balanced sparse pairing graph, with `--opponents N` (default four) and `--pairing-seed TEXT`. It clamps the degree to roster size minus one and rounds down an odd degree for an odd roster (rejecting zero); `--focus` samples at most N rivals without a parity restriction. Every scheduled pair plays all requested map/seed combinations in both seats. Sampled standings use points per game; JSON schema 2 adds a tournament object (mode, requested/effective opponent counts, pairs, pairingSeed, focus). `exaustive-tournament` retains the previous complete round robin or complete focus schedule. See [competition.md](competition.md).
- Native tuner: `--rounds N` (1–64) generates reproducible strings PREFIX-1 through PREFIX-N, with optional `--prefix` (default tune), mutually exclusive with `--seeds`. Each evaluation uses the same seeds and both seats on duels; coordinate ascent is unchanged.
- `ant serve` uses a single in-memory session, localhost 127.0.0.1 only. Host/Origin checks; saves under colonies/ and maps/ using confined directory handles.
- Emscripten compiles the same headers into embedded Wasm. The root index uses relative static paths; GitHub Actions builds and deploys the complete site. No historical profiles or tournament archives.
- JSON schema 2: engine version (2.1.0 for this ISA), report version, map/colony hashes, seed, seat, result, per-team energy/count/awake, births, deaths, peak, faults, opcode counts and fees, optional timeline.
- Snapshot format 3: magic ANTSNAP3; records H (inputs and settings, initial world and sources), S (cycle, result, sparse world, all ants, optional state/inbox), D (debug events), I (index of cycle and offset). Prefix: type byte, little-endian u32 payload length and u32 FNV-1a checksum. Payload numbers fixed width LE u32/u64 or IEEE binary64; strings u32 bytes + UTF-8. No struct dumps. Read through antquery; replay is same-engine only; versions 1 and 2 snapshots are rejected.
- `--every 0` produces replay inputs and empty index. Cycle 0/final mandatory otherwise. Optional sections, filter, cycle range and debug history configured using CLI or record config.


### Web interface

- A menu-only index.html links to three addressable workspaces: Sandbox (sandbox.html), Campaign (campaign.html), Map Editor (maps.html), and to the two-track Tutorial (tutorial.html). No cross-workspace navigation row; a small Menu link occupies existing pane title-bar space. Shared retro beveled gray/teal interface inspired by the accompanying Grades project; no additional runtime dependency.
- Campaign has an editor-side column with Editor, Stats, Tips, Docs, and the map-side column with playback controls. Next advances only after a successful completed run with the fixed campaign seed, rules, map and opponent; previously completed levels do not require another victory. Previous revisits earlier levels, disabled at the first level. Changing levels stops the current run and preserves the editable campaign colony and the highest completed level; the selected level and progress survive reloads. No sandbox rule overrides in campaign. The campaign player colony is initialized independently, has no sandbox colony selector/import/export, and its editable draft is browser-autosaved across levels and page visits. Sandbox drafts are separate per colony; switching colonies or pages does not discard them. The existing sandbox catalog and campaign progress keys are preserved. Sandbox copies of campaign opponents do not overwrite their native fixtures.
- Sandbox organizes controls into Editor, Colony, Match, Stats and Docs tabs. Import colony manifests/classes and fixed maps; choose solo or duel. Display outcome prominently. Selecting a live ant on the map enters a read-only inline Editor debugger and pauses automatic playback; the reported next instruction is highlighted in the exact submitted class source, with VM registers, private memory, energy, position, IP, radius, inbox count and birth cycle visible simultaneously. Step/Run updates the highlight and state. Clearing selection, resetting or removing the selected ant restores the unchanged editable file and its selection; campaign opponent source is hidden while its reported VM state remains inspectable. Runtime faults are shown in Stats.
- Map Editor is visual: click/drag terrain and food brushes, move each spawn point by selecting a tile, set map dimensions/cycle limit, preview, import, save/export, or open in Sandbox. Ground, rock, sand, food and spawn markers are distinct. Editing preserves antmap 1 semantics; invalid maps cannot be saved or exported.
- Docs describes every current opcode with valid examples, register and memory semantics, perception, constants and directives. Campaign Tips are per-level guidance, not required solutions.
- A single English / Português (Brasil) selector lives on the main menu. The browser persists one global language preference, used by all web pages, both tutorial tracks, and read-only demo workspaces. Localize presentation, including documentation, level titles/tips, status, actions and accessibility labels; preserve ISA syntax, IDs, data and raw engine diagnostics. There is no language selector within a workspace or tutorial. Existing tutorial language preferences are accepted as a fallback.
- Native and static packaging serve the same UI and C/Wasm engine. Browser progress is stored in local storage; mobile uses the existing single-pane toggle when two columns do not fit.
