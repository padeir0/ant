# Colony design notes

Evidence comes from stage 18–26 under the rules then in force; use current benchmarks to confirm any transfer.

- **Measured:** retained energy, survival and opponent denial matter more than gross harvest. Preserve a movement reserve; check that the next tile is open. Stage 18 successful movement rose from 49% to 99.6% when checked. Avoid tiny harvests and long blind strides.
- **Measured:** spawn price includes size, memory squared, code squared and sensing radius cubed. Re-estimate thresholds after changing code or rules. Stage 24 bounded movement motivated solo retuning: 17/28 → 21/28 after rule change → 28/28 after retune.
- **Measured:** scaling reproduction matters in Rich Cave. Bloodhounds' lifetime four-worker limit won 0/28 in one stage-26 map schedule. Avoid a global cap without evidence.
- **Measured, context-specific:** adjacent attack/recheck pressure beat scan-heavy alternatives in stage 18. Deposit-before-attack may open capacity but costs time and can feed rivals. Other ants can move after your observation. Big ants steal/hold more; small ants win contests.
- **Single observation:** memory-backed heading and revisit detection helped slightly in a limited Empire ablation. Don't infer global superiority.
- **Historical (Ant 1.x):** Watchers overflowed 84% of movement sightings. Ant 2.0 removes the event queue and makes sensing live; radius 0 sees only the current tile. Buy a larger radius only when the policy actually reads it.
- **Measured:** more information can hurt. Bloodhounds' stage-26 neighbour marks increased harvest yet wins fell 30→27/84. Marks and messages are unauthenticated. Check TTL, owner code and consistency; stronger TTL is not a guarantee of provenance.
- **Measured:** 80/84 stage-20 Maze matches had no enemy contact. Prefer efficient foraging there; expensive classes hurt in sparse Desert. Build moves only one existing sand tile and does not guarantee a useful path.
- **Method:** calibrate solo survival and net depletion; run both seats, all presets, hand-built extremes and unseen seed holdouts. Inspect fees, deaths, energy, fault records, and blocked moves; ablate one change at a time. No early ranking is comparable under a different rule set.
- **New, unmeasured:** offset pairs permit variable-distance scans; summaries may reduce code cost and runtime cycles. Measure both effects independently. Strongest mark ranks remaining lifetime, not mark value. Its fixed tie-break favors the row-major offsets.

- **Ant 2.1:** Prefer `argmax food where tags == GROUND within 1` or
  `find enemies within 1` over unrolled adjacent scans. Queries are snapshots;
  actions can still lose contests. `spawn ... -> result` reports the actual
  outcome. Use live energy when intended, and save energy with `mov` when
  an earlier sample is necessary. Fewer instructions change construction
  overhead and decision latency; rerun controlled matches after migration.
