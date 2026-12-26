<!-- MIT License — Copyright 2025 Artur Iure Vianna Fernandes -->
# MVP colony tuning (historical Ant 1.0)

These figures precede the Ant 2.0 rule and language revision. They are not current balance results, and the old tunable grids need not match the migrated policies.

The eight stage-26 policies were mechanically ported without changing behavior, then parameterized and retuned. No archived roster or original-source duplicate is shipped. Each colony trained against a frozen copy of its own original policy on its campaign grid at the original cycle cap. Both seats were evaluated for each seed; six training seeds were mvp-train-1, mvp-train-2, mvp-holdout-1, mvp-holdout-2, mvp-train-3, mvp-train-4 (the first two holdout names belong to an earlier exploratory pass and are now training data). Final independent holdout seeds: mvp-check-1 through mvp-check-4.

All finals have zero candidate faults. Each local maximum was verified by exhaustive one-step neighbors at the final vector. Baseline self-play = 6/12 points and quality 6 on training, 4/8 and quality 4 on holdout. Quality is summed energy share.

| Colony | Campaign map | Train points / 12 | Train quality | Holdout points / 8 | Holdout quality | Evaluations |
|---|---:|---:|---:|---:|---:|---:|
| bloodhounds | 07 | 9 | 6.112 | 4 | 4.009 | 40 |
| engineers | 08 | 11 | 10.019 | 5 | 4.636 | 16 |
| federation | 09 | 9 | 7.885 | 4 | 3.835 | 12 |
| champion-3 | 10 | 7 | 7.872 | 4 | 4.362 | 16 |
| champion-1 | 11 | 8 | 7.872 | 5 | 4.636 | 19 |
| watchers | 12 | 7 | 6.061 | 4 | 4.005 | 28 |
| champion-2 | 13 | 8 | 6.828 | 7 | 5.777 | 16 |
| empire | 14 | 9 | 7.511 | 7 | 5.005 | 12 |

Total: 68/96 training points, 40/64 final holdout points, 159 scored parameter vectors (1908 training matches). No claim of global optimality or unchanged original campaign difficulty; Federation lost a small amount of holdout energy share despite equal points.

## Parameter changes

Only changed initial values are listed below; all bounds/steps are in the shipped .ant declarations. To reconstruct the frozen baseline, copy a shipped colony and reverse these changes. Then tune the copy against itself, with the map and training seeds above.
- bloodhounds: `TUNE_SEARCH_SPAN` 4 → 2; `TUNE_SCOUT_RETURN` 970 → 1070
- engineers: `TUNE_QUEEN_TARGET` 15960 → 16000; `TUNE_BIRTH_RESERVE` 8011 → 8761
- federation: `TUNE_BIRTH_RESERVE` 7415 → 6665
- champion-3: `TUNE_BIRTH_RESERVE` 8119 → 8869; `TUNE_WORKER_TARGET` 810 → 850
- champion-1: `TUNE_QUEEN_TARGET` 15960 → 16000; `TUNE_BIRTH_RESERVE` 8419 → 9169; `TUNE_WORKER_TARGET` 1110 → 1070
- watchers: `TUNE_WORKER_RESERVE` 7008 → 7758
- champion-2: `TUNE_BIRTH_RESERVE` 10669 → 9919; `TUNE_WORKER_TARGET` 2360 → 2320
- empire: `TUNE_WORKER_TARGET` 1110 → 1150

## Final roster round robin

Full default presets (rich-cave, desert, maze), two fresh seeds mvp-check-1,mvp-check-2, both seats, 336 games. All ran successfully, with zero VM faults.

```text
# colony                games     W     D     L  points energy%   mil   res
  1 empire                   84    55     0    29    55.0    62.3     3    52
  2 champion-2               84    55     0    29    55.0    59.6     7    48
  3 champion-1               84    49     0    35    49.0    53.5     0    49
  4 watchers                 84    47     0    37    47.0    55.1     1    46
  5 federation               84    43     0    41    43.0    51.7    10    33
  6 champion-3               84    39     0    45    39.0    46.8     3    36
  7 engineers                84    35     0    49    35.0    42.0     2    33
  8 bloodhounds              84    13     0    71    13.0    29.1     0    13
```
