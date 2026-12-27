# Xenomorph

An adaptive Ant 2.0 generalist. Xenomorph uses local live sensing only; it never
reads map names, absolute map boundaries, rival identities, or public signals.
Its success criterion is retained team energy or military victory, not raw
harvest or population alone.

## Castes

| Class | Size | Radius | Function |
|---|---:|---:|---|
| queen | 14,200 | 2 | Mobile reproductive hub; chooses rich/medium/lean offspring |
| warrior | 10,700 | 2 | Heavy mobile breeder and combat reinforcement |
| worker | 7,200 | 2 | Mobile collector, excavator and reserve printer |
| scout | 3,200 | 1 | Cheaper mobile collector and larva printer in lean terrain |
| sentry | 5,000 | 1 | High-capacity defended reserve; refills when damaged |
| larva | 1,200 | 1 | Low-cost stationary reserve for the lean branch |

The queen's peaceful production uses local ground energy and congestion:
warriors in rich patches, workers at intermediate richness and scouts below
850 visible energy. Contact overrides resource gates. A near-full queen
produces a warrior to open attack capacity; a near-full warrior produces a
worker, while smaller breeders create their reserves. When injured, breeders
attack adjacent enemies in short bursts and refresh the target and energy.
Sighted heavy castes can approach enemies two cells away.

Foragers harvest their own tile first, then accessible neighbors, and finally
scan a bounded radius-two square. A blocked approach may use a different
one-cell step or relocate sand to an empty food-free tile. Dry exploration
persists along a heading, rejects immediate reversals when alternatives exist,
and alternates bounded search with randomized fee-free observation periods.
Enemy/food detection interrupts rest. Construction cost, spawn failures, and
local crowding are explicitly accounted for. Peaceful stationary reserve
births avoid food-bearing tiles (up to the 20-energy placement cutoff).

## Evidence basis

The strongest transferable mechanisms are Reaver's capacity-opening combat,
Myrmidon's mobile breeding and energy conservation, Honeypot/Silo's stored
energy, Dredger/Sapper's excavation, Budding's distributed reproduction,
Miser/Pulse's restraint, and Levy/Frontier's persistent exploration. Local
resource-driven caste allocation incorporates Homeostat/Ecologist's idea
without maintaining expensive ecological estimates. The reserve and small
lean caste use the useful part of the storage/cap experiments without
deliberately saturating the population cap.

Pheromone's strong holdout motivates effective food seeking, **not** mandatory
trail marks: its disabled-signature variant did better in training. Public
marks/messages, specialized SOS medics, leech pipelines, harassment and
blind slot flooding are excluded because the supplied evidence does not
establish a broadly useful benefit. A private hashed-visit cache was also
tested and rejected on the joint training panels.

## Reproduce the original stage-01 evaluation

Use the original stage-01 frozen assembly, rather than the tuned files in this directory. From the repository root (engine 2.0, Git base
`06a207a64a39eddd4cd592de91cec651f7769e75`):

```sh
make
./ant check colonies/xenomorph
maps=$(printf '%s\n' rich-cave desert maze maps/*.antmap maps/diagnostics/*.antmap | paste -sd, -)
./ant exaustive-tournament --focus xenomorph --maps "$maps" \
  --seeds xeno-frozen-all-v1 --jobs 8 --json xenomorph-all.json colonies/*
./ant tournament --focus xenomorph --opponents 6 --maps "$maps" \
  --seeds xeno-frozen-strong-v1 --jobs 8 --json xenomorph-strong.json \
  colonies/{xenomorph,reaver,sapper,honeypot,myrmidon,pheromone,pulse}
./ant tournament --focus xenomorph --opponents 6 --maps rich-cave,desert,maze \
  --cycles 100000 --rounds 2 --prefix xeno-frozen-long --jobs 8 \
  --json xenomorph-long.json \
  colonies/{xenomorph,reaver,sapper,honeypot,myrmidon,pheromone,pulse}
for i in $(seq 1 14); do ./ant campaign run "$i" colonies/xenomorph; done
```

The 55 non-campaign map scenarios include the three procedural presets, 46
top-level fixed boards and six small diagnostic boards. At the original stage-01 frozen
parameters, Xenomorph won 2,652/3,300 games (80.4%) against all 30 original rivals,
429/660 (65.0%) against six strong rivals on a separate seed, and 57/72 (79.2%)
at 100,000 cycles. Every campaign level passed; zero VM faults were recorded
across those matches. Xenomorph won a majority of the full-roster games on
every tested map, but it still lost individual matches and some strong-panel
map series. Sapper and Reaver are the hardest overall competitors. See the
accompanying report and evidence for breakdowns and limitations.

## Stage 02: tuned profile

The assembly's instructions, six caste sizes, radii, and construction costs
are unchanged. Tuned policy values (original → tuned):

- `RICH`: 3400 → 2200; `DRY`: 60 → 200.
- Queen's peaceful lean birth threshold: 12000 → 13000; scout richness
  cutoff: 1100 → 850.
- Warrior's lean birth threshold: 8700 → 9600.
- Worker's rich/lean birth thresholds: 6700/6600 → 6400/6300.

The original stage-01 evaluation above is retained as historical evidence.
The fresh, seat-paired, frozen stage-02 evaluation compares directly against
the stage-01 original at identical seeds/maps/opponents. The tuned version
won 2738/3300 (83.0%) versus 2699/3300 (81.8%) for the original, 632/880
(71.8%) versus 600/880 (68.2%) against eight strong rivals, and 76/96
(79.2%) versus 75/96 (78.1%) at 100,000 cycles. Direct tuned vs original:
116/220 wins. All 14 campaign levels passed and zero VM faults occurred.
The tuned profile is an overall improvement, not a strict improvement on
every map: Parallel Worlds and Serpentine are substantial regressions.
See the accompanying stage-02 report and evidence for details.

For exact stage-02 reproduction, use the stage-02 archive's Python scripts
(`evidence/scripts/search.py`, `robust.py`, and `compare.py`) with a
separate checkout holding the stage-01 original; see the report for setup.
