# Ant — AI working manual

Read this file first, then the relevant sections of [spec.md](spec.md) and [styleguide.md](styleguide.md). Ant is a deterministic C99 simulation for programming colonies in assembly; there is no second JS engine. Keep the repository small: do not feed generated web/assets.js, web/engine.js, snapshots, Git objects, or full tournament JSON into the model. Query the results instead.

## Build and locate code

- `make` builds `ant` (CLI and local server) and `antquery` (snapshot inspection).
- `./run` starts the native editor; `./rebuild` regenerates browser assets and embedded WebAssembly (requires Emscripten and Node).
- `src/antConfig.h`: rules/opcodes; `antAsm.h`: assembler; `antEngine.h`: VM and cycle; `antWorld.h`, `antSense.h`, `antMap.h`: world.
- `cmd/ant.c`: matches/tournaments; `antTune.h`: parameter search; `antquery.c`: snapshot queries; `src/antWeb.h`: shared frontend bridge.
- `colonies/`: 31 current competitors; each manifest lists ordered classes and starting class. `maps/campaign/`: fourteen original boards, seeds and opponents. Grazer is campaign-only.
- `examples/`: small readable starter policies. Use these to learn syntax, not as performance baselines.

## Develop and evaluate a colony

1. Copy a colony to an independent directory and give it a unique manifest ID for match/tournament comparisons. Read its queen and relevant worker(s); do not change rules to improve a colony.
2. `./ant check PATH` catches language errors and reports class sizes and spawn costs. Use `mov` for register, array and private-memory operands; no load/store. Read `energy`, `pos-x`, `pos-y` as live special registers; read `food[0,0]` for ground energy here. Use `set d if CONDITION` and conditional `goto` with comparisons; `and`/`or` are logical. Use `argmax`/`argmin`/`find` for neighborhood queries, `rand-dir` for adjacent headings, and `move dx, dy -> d` / `spawn CLASS, dx, dy -> d` for actual commit status. Use `CAPACITY`, `SPAWN_COST(CLASS)` and fee constants instead of guessing costs. Tiles use `food[dx,dy]` etc. Set `.radius R` explicitly; omitted means blind. Actions take adjacent offset pairs. Each instruction consumes a cycle even when free. Large programs raise spawn cost.
3. Run a controlled match:
   `./ant match A B --maps maps/open-harvest.antmap --seeds probe --seat 0 --json -`.
   Reverse the seat with `--seat 1`. Use `--cycles N` for quick probes; verify with full map durations. Results include per-team fees, faults, births and energy.
4. Diagnose failure rather than guessing:
   `./ant match A B --maps maze --seeds probe --snap /tmp/game.snap --every 500 --debug --cycles-range 0:5000`.
   `./antquery /tmp/game.snap info`; `./antquery /tmp/game.snap --cycle 1000 around 1`; `./antquery /tmp/game.snap profile --team 0`.
   Use `--replay` for unstored cycles. Other useful queries: ant, tile, track, history, visible, events, diff, radius, visits, energy.
5. Use tunables for policy constants (global to a colony, no VM cost):
   `.tune REFUEL 900 700 1100 100`; then `set r1 if r0 < REFUEL` in any class.
   `./ant tune A --map maps/campaign/08.antmap --opponent B --rounds 2 --prefix train --out /tmp/tuned`.
   Without --out, scores are reported without writing files. With no opponent, the original input is frozen as the opponent on duel maps; solo maps optimize survival/depletion. Search changes one grid step at a time, prefers fewer faults, then points, then energy share (solo: survival and depletion). Stop at a local maximum or explicit --max-evals. A local maximum is not a global maximum; avoid overfitting.
6. Screen candidates with sampled opponents; test held-out seeds, both seats and different maps:
   `./ant tournament --opponents 4 --maps rich-cave,desert,maze --rounds 2 --prefix holdout --jobs 4 --report /tmp/report.md --json /tmp/results.json`.
   `node tools/inspect.js standings /tmp/results.json`. Without explicit paths it loads the roster directories and samples up to four opponents per colony by default. Use --focus ID with a fixed explicit panel to compare candidates, --pairing-seed to rotate pairings, and ant exaustive-tournament for the old full round robin. Read [competition.md](competition.md) for the staged competition workflow. Never tune on the holdout you use to report final strength.
7. Campaign: `./ant campaign list`, `./ant campaign describe N`, `./ant campaign run N PATH` (does not change progress); `submit` enforces unlocking. Solo levels need 50% depletion and survival. Duel levels need a victory without faults. Starting class construction cost must not exceed 16000 excluding attempt fee.

## Engine changes

Use the header-only C namespaces and allocators, avoid new global state in src, avoid per-cycle allocation, maintain deterministic observations and commit order. Run `make test` (GCC/Clang matrix, core, integration and tuner). When changing engine or browser code also run `./rebuild && node tests/wasm.js`; GitHub Pages builds from the same source. Test behavior on an isolated copy before modifying the primary roster. See [bench/tuning.md](bench/tuning.md) for MVP calibration evidence.


### ISA change review

Before proposing or implementing a language extension, check the current spec
and assembler for an equivalent operation. If existing syntax already provides
the same behavior at the same cycle/fee cost, show that syntax and challenge
the proposal instead of adding an alias. Only reconsider with an explicit
author-approved, concrete semantic or execution-cost benefit. In particular,
use `food[0,0]` for current-tile energy; no additional operand is needed.

### Tutorial maintenance

`tutorial.html` uses `web/tutorial-lessons.js` (parallel English and Brazilian
Portuguese prose; one shared assembly example), `web/tutorial.js` (navigation
and spotlight layout) and `web/tutorial-demo.js` (recorded native sample).
The app's #tutorial-demo fragment uses a read-only memory-backed demonstration;
it must not initialize Wasm, call native APIs, or access a player's workspace
storage. It may read the global language preference, like every other page. `node tests/tutorial.js` validates the sample against the actual
engine and compiles/runs every language lesson. If campaign fixtures or ISA
semantics change, update the tutorial data and translations together.

### UI localization

`web/i18n.js` owns the English / pt-BR browser preference and workspace/launcher
copy. Only the starting menu writes `ant-language`; the old
`ant-tutorial-language` key is a read-only fallback. Mark static labels with
`data-tr` (and `data-tr-title`, `data-tr-aria-label`, `data-tr-placeholder`),
use `t(key, ...values)` for dynamic copy, and keep technical IDs and values
independent of the selected language. `web/docs.js` shares all syntax and
examples across its two localized references, and tutorial prose is kept with
its lesson data. Run `node tests/i18n.js` when adding UI copy.
