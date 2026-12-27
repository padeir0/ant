# Ant

A compact, self-contained programmable-ant simulation. One C99 engine, two interfaces: a native machine-oriented CLI and a human browser editor. A roster of current competitors, fourteen campaign levels, no archived colonies or duplicate JS simulation.

## Build and play

```sh
./run
# Open http://127.0.0.1:8080
```

Native build: POSIX, GCC/Clang, pthreads, libm. Node is needed for asset embedding, inspection, benchmarks and integration tests. For standalone browser play, activate Emscripten (emsdk) and run `./rebuild`, then open root `index.html`. The engine is embedded in web/engine.js; no runtime packages or server are required.

The browser index is a launcher for three separate pages, using the same native or Wasm engine. Each workspace uses the full window; its title bar has a small Menu link back to the launcher.

- **Sandbox** (`sandbox.html`): edit assembly, import colony files under Colony, and choose the opponent, map, seed and cycle limit under Match. Import fixed `.antmap` files there; select None for solo testing.
- **Campaign** (`campaign.html`): fixed levels and objectives. Program the private campaign colony, then click Next only after the level succeeds. Previous revisits earlier levels without losing progress or the editable colony; Next remains available for previously cleared levels. Tips and the complete Ant 2.1 Docs are separate tabs. No sandbox colony picker or file imports are available in Campaign.
- **Map Editor** (`maps.html`): paint terrain, energy and spawn points, adjust size and cycle limit, import/export maps, or save and open a map in Sandbox. Select Pan or hold Shift to move the viewport; scroll to zoom.

Click an ant to pause and enter the Editor's inline debugger. Its read-only running source highlights the next instruction as you Step or Run; registers, private memory, energy, position, instruction pointer, radius, inbox count and birth cycle remain visible below it. Deselect, click the ant again, click an empty tile, or press Escape to restore the editable draft. Sandbox can inspect either team’s source; Campaign opponent source stays hidden. Runtime faults remain visible in Stats. Stats includes per-team resource and execution reports. Campaign code and each sandbox colony draft are automatically retained in separate local storage namespaces, including across reload and level changes. Sandbox Save publishes the draft for sandbox use; copies of campaign opponents stay in browser storage rather than overwriting native campaign fixtures. Use Export for a disk copy. Existing shared saved colonies remain accessible from Sandbox only. Serve the pages from the same HTTP origin for reliable browser persistence.

**GitHub Pages:** set Settings → Pages → Source to GitHub Actions. The included workflow builds and verifies WebAssembly and deploys the complete static site on every push to main. For branch-root publishing instead, run `./rebuild`, force-add generated web/engine.js, and push. `make dist` also produces a self-contained dist/ directory. The current archive includes all sources and static assets; web/engine.js is generated, not prebuilt.

```sh
./ant check examples/starter examples/forager
./ant match examples/starter examples/forager --maps maps/sand-gate.antmap --seeds demo --json run.json --timeline 100
./ant tournament --opponents 4 --rounds 10 --jobs 4 --report report.md --json results.json
./ant exaustive-tournament --maps rich-cave --rounds 2
node tools/inspect.js standings results.json
./ant campaign list
./ant campaign describe 1
./ant campaign run 1 examples/starter
./ant campaign submit 1 examples/starter
```

Use `--seat 1` to reverse a match, `--cycles N` for a cap, `--set costs.move=5` for rules. `--maps` accepts CSV names `rich-cave,desert,maze` or fixed files. `--csv FILE` produces a row per match; `--json -` produces only JSON. `ant help` lists flags. Campaign grids, seeds and opponent order are original; colonies are migrated to Ant 2.1. Historical balance results are not comparable. The default tournament samples a balanced set of opponents from the roster (four per colony by default); Grazer is campaign-only. Use **ant exaustive-tournament** for the original complete round robin, or **ant tournament --focus ID** with an explicit panel for challenger evaluation. See [competition.md](competition.md) for development, budgets and holdout procedures.

## Interactive tutorial

Select **English** or **Português (Brasil)** once on the main menu. The
preference applies to the launcher, Campaign, Sandbox, Map Editor and both
tutorial tracks, and persists in this browser. Return to the main menu to
change it. Documentation, tips, controls and results are localized; assembly
syntax, filenames, identifiers, data formats and raw C engine diagnostics
remain unchanged. Choose **Tutorial** on the main menu to begin either course.
The interface tour uses the real sandbox, campaign and visual map editor in
a read-only demonstration, with recorded native frames for debugging and
match results. The language course contains small compilable examples and
prediction exercises with revealable answers; practise in the normal Sandbox
without replacing your saved code. Neither course modifies colonies, map files,
campaign progress or the native simulation session. The demonstration reads the global language preference but never changes it.

## Ant 2.1: live sensing and concise assembly

`.radius 0` (default) is blind except for the ant's own tile. Radius R permits current-cycle reads of arrays such as `food[dx,dy]` across a square of side 2R+1; all summary instructions cover that square. Physical actions still use adjacent offsets, e.g. `move 1, -1`. The movement-event queue and directional codes are removed. Broadcasts are received within the receiver's radius. Construction costs include 100·R³, and starting classes must fit the 16,000 budget without the spawn attempt fee.

Ant 1.x and 2.0 assembly and opcode-specific rule overrides require migration; snapshots use ANTSNAP3 (older formats are rejected). Browser colonies use a new versioned storage key; old source remains in browser storage. Campaign progress and maps are retained. Map files are unchanged. The old stage-26 parity benchmark must be run on the Ant 1.x engine.

The read-only registers `energy`, `pos-x`, `pos-y` replace the old state
instructions. `food[0,0]` reads the ground energy under the ant,
even at radius 0. It updates each cycle.
`set d if CONDITION` replaces the six comparison opcodes;
`goto` accepts the same comparisons, and `and`/`or` produce booleans.
Spatial queries and random headings are native single-cycle operations:

```asm
argmax food where tags == GROUND within 1 -> r0, r1, r2
goto wander if r2 <= 0
move r0, r1 -> r3               ; actual movement: 1 or 0
; spawn worker, r0, r1 -> r2      ; actual commit result, 0 or 1
```

The optional `move` result is a register or memory destination, just like
`spawn`; self, blocked, occupied and outside tiles return 0, including a
lost movement contest. Legacy `move dx, dy` remains valid. Faults and
unaffordable attempts leave the destination unchanged.
Spatial query FIELD names are `food`, `tags`, `obstacles`, `friends`,
`enemies`, `marks`, and `ttls` (see the field table in [spec.md](spec.md)).
Queries exclude self, so use `food[0,0]` instead of a radius-zero query.
Use `find` for first matches, `argmin` for minima, `rand-dir` for a
uniform adjacent direction, and built-in constants such as `CAPACITY`,
`SPAWN_COST(worker)` and `FEE_MOVE`. See [spec.md](spec.md) for the complete
syntax and [modifications.md](modifications.md) for the design and migration.

The bundled colonies use the existing sensing arrays and compact movement/search
loops. Fewer instructions change construction costs and execution timing,
so historical competition scores may differ. Existing browser drafts are
preserved. If a draft used the removed `tile-energy` operand, replace it
with `food[0,0]` (for a computed address/offset, read it into a register
first). Rebuild the native engine with `make all`; for static hosting,
rebuild both assets and WebAssembly with `make dist` before deploying.

## Tune parameters

Declare a shared, compile-time parameter in any class file:

```asm
.tune REFUEL 900 700 1100 100 ; name initial minimum maximum step
set r1 if r0 < REFUEL
```

```sh
./ant tune colonies/champion-1 --map maps/campaign/11.antmap --rounds 2 --prefix train --out /tmp/champion-tuned
./ant tune /tmp/champion-tuned --map maps/campaign/11.antmap --opponent colonies/champion-1 --seeds holdout --max-evals 1
```

Values are colony-wide constants on a finite grid (both INITIAL and MAX must align with MIN + k·STEP). The search is deterministic best-improvement coordinate ascent, with both seats and a frozen opponent for duels. It minimizes candidate faults, then maximizes win/draw points, then total energy share; solo maps instead score success, survival and depletion. Without --out it prints the best values only. With --out it creates a new colony directory, never overwrites input; --max-evals caps search without claiming a local maximum if not verified. Use either --seeds with an explicit list or --rounds N with optional --prefix TEXT to generate 1–64 deterministic seeds (default prefix tune). Use a fresh seed set to test generalization. See [bench/tuning.md](bench/tuning.md).

## Record and ask questions

```sh
./ant match examples/starter examples/forager --snap game.snap --every 1000 --debug
./antquery game.snap info
./antquery game.snap --cycle 1000 around 1
./antquery game.snap --cycle 1250 --replay ant 1
./antquery game.snap --cycle 1000 radius 1 5 --metric path
./antquery game.snap track 1 energy
./antquery game.snap profile --team 0
./antquery game.snap energy 1
./antquery game.snap visits 1
./antquery game.snap history 1
./antquery game.snap sand
```

Other queries: `ants [--team T] [--class C] [--awake|--coma]`, `ant ID`, `tile X Y`, `area ID D [--ants-block]`, `visible ID`, `diff C1 C2`, `events [ID]`, `visits --tile X Y`. Results are JSON (human-readable in any JSON formatter). `--limit N` bounds list output. Unstored cycle/state is an error unless `--replay` is supplied.

Recording options: `--every N`, `--cycles-range A:B`, `--sections state,queues,debug`, `--ants id:1|team:0|class:worker`, `--history N`. With `--every 0` record inputs only. A record config file uses the same keys without dashes, e.g. `every = 1000`, `sections = state,queues,debug`, `ants = team:0`, passed via `--record-config FILE`. World and identity sections always complete. Debug events can be large; use a short range or filter. Use replay for data omitted by a filter.

## Repository tour

| Path | Purpose |
|---|---|
| src/antConfig.h, antAsm.h | rules, language, in-memory assembler |
| src/antWorld.h, antMap.h, antSense.h | maps, neighbourhood and paths |
| src/antEngine.h, antCampaign.h | VM, two-phase cycle, victory and campaign |
| src/antSnap.h, antReport.h, antJson.h | binary codec, JSON reports and buffers |
| src/antWeb.h | in-memory UI API used by native server and Wasm |
| src/alloc/ | Linear and pool allocators; MIT license |
| cmd/ | native file I/O, matches, tournaments, queries, server, Wasm bridge |
| web/ | UI and map editing, no simulation |
| maps/, colonies/ | 31 current colonies, campaign grids and opponent |
| tests/, bench/ | portable tests and external stage-26 comparison |
| spec.md, history.md, tips.md | rules and condensed historical knowledge |

`make test` runs strict compiler and integration tests; `ASAN_OPTIONS=detect_leaks=0 make test` only if leak sanitizer is unsupported. `node tests/ui.js` requires Playwright and a usable Chromium (override CHROMIUM). `make wasm && node tests/wasm.js` compares frames with native. The historical `bench/compare.sh` requires the Ant 1.x engine; its parity assertions are invalid for Ant 2.0.

See [vibe-readme.md](vibe-readme.md) for AI workflows and [migration-report.md](migration-report.md) for validation and limitations.
