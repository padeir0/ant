# Ant Game history (to stage 26)

Format: stage: change. Later stages override earlier rules.

## Foundation
- 0: MVP spec and plan.
- 1: deterministic engine, assembly VM, browser UI.
- 2: two-generation, 16-colony tournaments; winners became defaults.
- 3: 64×64 map; victory by active ants; replayed tournament.
- 4: four generations of artificial selection.
- 5: resumable 38-parameter local optimizer.
- 6: tuned champions released as defaults.

## New colonies and world
- 7: cheaper spawning; Federation (5 classes).
- 8: memory coefficient .03; Empire (uses private memory).
- 9: round robin of five colonies.
- 10: Rich Cave/Desert/Maze maps, movable sand and `build`, separate energy/tag reads, expiring marks, cap 24,000.
- 11: Engineers (builder, priority refueling).

## Interface, economy, VM
- 12–13: split editor/preview, camera, ant debugger, syntax highlighting, opcode stats; free arithmetic, `mov`, `set-g`, `goto`; opcode fees may be 0.
- 14–15: all-sand Maze; free comparisons, `rand`, `position`, `energy`; solo retuning.
- 16: movement-only `sense`, `.eyesight`, visual broadcasts; Watchers.
- 17: queens 16,000; repriced actions; free vector ops; free `load`/`store`.
- 18: `dirTo`, `vecSub`, `clamp`; all seven colonies retuned.
- 19: cap 32,000.
- 20: military victory, else resource victory (most energy held) at cap.

## Campaign and balance
- 21: 13-level campaign (browser and CLI), Grazer opponent.
- 22: direct literal and `[mem]` operands; colonies migrated.
- 23: move fee proportional to size; Bloodhounds added.
- 24: move fee `clamp(ceil(10·size/8000), 2, 20)`; seven colonies retuned; campaign ranked, 14 levels.
- 25: Bloodhounds rewritten (single food hub, trails).
- 26: all ants read marks and TTL in the 3×3 neighborhood; Bloodhounds follows adjacent trails.

## Evidence and migration

- Stages 2–5: 480-match baseline and tuned replay; four guided generations (960 games plus 246 holdout); 38-parameter local search (432 training + 72 holdout). The released pilot remained provisional (only 2/106, 6/102 and 3/92 audited neighbouring policies for respective champions); holdout energy deteriorated for two. Not a new ranking.
- Stage 7: cheaper spawning, five specialized classes; 48 standard holdout draws, +30,677 mean final energy. Extended matches 15 W/33 D. Stage 8: memory coefficient .03; Empire's 32-game standard holdout all draws, +25,458 mean energy; extended 13 W/3 D. Different victory/cap makes these incomparable to current results.
- Stage 10: 36 sampled maps all had connected food-proximate starts; terrain and sand construction added. Maze corridors all connected in sample.
- Stage 18: checking destination before move raised observed success from 49% to 99.6%. Stage 20: 80/84 Maze games had no contact (energy efficiency dominates).
- Stage 24: bounded movement cut queen fee from 160 to 20. Seven policies cleared 17/28 solo cases with stage-23 fees, 21/28 after bounded movement, 28/28 after retuning.
- Stage 25: Bloodhounds settled a food hub, lifetime four-worker cap and owner-coded trails. Stage 26 adjacent mark perception increased harvest but wins fell from 30 to 27/84; rich cave brood restriction won 0/28.
- Migration from stage 26 commit 065eac3 and the existing C port: root header library, in-memory assembly, ANT allocator headers, array operands, unconditional goto, summaries (TTL ranking), native machine and human interfaces. The eight stage-26 colonies are retained and retuned with shared .tune constants; older archival colonies are excluded. Campaign fixtures and live opponent order are restored. Grazer is campaign-only. Historical state parity was verified before tuning, not asserted afterward.
- Temporary mechanical conversion of the historical eight colonies verified all 336 golden match rows and all per-game hashes of state sampled every 1,000 cycles. State hash sequence digest for both ports: c022758e58dbe1ab78681eb317b801278b4f187b60d202b6c1abd7e4849441ea. Historical programs not retained.

## Ant 2.0

- Removed movement event sensing; live square sensing with class radius (including blind ants). Offset-pair assembly and receiver-radius broadcasts. Starting-class construction budget 16,000, excluding the spawn fee.

## Ant 2.1

- One-cycle spatial queries, random directions, live read-only state registers,
  unified comparison syntax and boolean operations; true committed spawn
  results and rule-aware economic constants.
- Migrated the 31-colony roster, campaign opponent, examples and browser
  reference. No subroutines/imports; snapshot format 3, engine 2.1.0.
- See the ISA comparison report for controlled before/after measurements;
  historical rankings are not transferable to revised strategies.
