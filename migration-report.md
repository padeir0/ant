<!-- MIT License — Copyright 2025 Artur Iure Vianna Fernandes -->
# Migration verification

Baseline: stage-26 commit 065eac3 and the supplied C port. The new Ant repository has a fresh history and retains only the current eight competitors plus Grazer (campaign-only) and two small examples. All fourteen campaign grids, seeds and live opponent IDs are restored. The MIT license is reused; header guards use ANT. Old load/store instructions are rejected; strongest mark means longest remaining TTL, weakest means shortest TTL, lowest direction breaks ties.

## Validation

- Before retuning, the native migration matched all 336 stage-26 golden tournament rows and full state hashes at cycle 0, every 1,000 cycles and final cycle. Ordered state digest: c022758e58dbe1ab78681eb317b801278b4f187b60d202b6c1abd7e4849441ea. No parity claim is made for the retuned policies.
- Previous benchmark: 12 matches on three presets, single worker, 24.6–24.8× speedup over original JS (bench/results.md).
- GCC 14.2 strict flags C99/C17 O0/O2 and native O3; ASan/UBSan with leak detection disabled; core, integration, snapshot/replay and tuner tests passed. Clang not installed; LeakSanitizer is unsupported in this environment. CLI and JS syntax tested.
- All eight tunings converged to one-step grid local maxima in six training seeds, both seats, on their campaign boards. Fresh holdout and full 336-game final round robin are in bench/tuning.md. The final tournament had zero VM faults. All 14 campaign levels ran with the restored opponent IDs; champion-1 passed 9 of 14.
- Root static index and local POSIX run script; generated asset bundle contains the current colonies, examples, Grazer and maps. The Pages workflow builds and deploys a complete site with the same C engine compiled to embedded Wasm.

## Limitations

- Emscripten, Clang and usable Chromium are absent in the execution environment. The archive has no compiled web/engine.js; `./rebuild` generates it, and GitHub Pages Actions builds it automatically when configured. Native/wasm parity and real browser viewport tests are supplied but could not be executed here. This means branch-root publishing cannot play until the engine has been generated and added, or Pages is configured to use the workflow.
- Retuning is deterministic local coordinate ascent on bounded discrete grids, not a global optimization or campaign difficulty guarantee. The new example colonies are not optimized.
- Snapshot queries use JSON and raw/recorded replay; incomplete fuzzing and exhaustive coverage of rule combinations remain. No older archived colonies or historical tournament outputs are included.

