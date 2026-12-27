# Myrmidon

A locally controlled colony, migrated to Ant 2.0. A blind vault class is available; the colonist uses `.tune TUNE_VAULT_PERCENT 0 0 100 25` to choose its birth fraction. The default 0 retains the stronger sighted-only strategy; set it to 25 to experiment with 25% blind vault births. Vaults save construction energy but cannot defend or navigate. The historical validation below refers to Ant 1.0.0 and is not a claim about the new rules. Its objective is to maximize retained team energy while winning adjacent fights and expanding into accessible resource patches.

## Policy

- **Queen (budget-constrained):** mobile breeder; spawns 6,000-energy colonists on the highest-food available adjacent tile when local resources and energy reserve justify birth.
- **Colonist (6,000):** mobile breeder and sand clearer; spawns 3,000-energy storage/foraging workers on the lowest-food available adjacent tile, leaving rich tiles for active gatherers.
- **Forager (3,000):** normally remains stationary at high energy, gathers nearby food when depleted, and defends the colony.
- **Exploration:** persistent heading plus a 31-slot hashed coordinate cache, greedy accessible local food, occasional sand relocation, and dry-step budgets with periodic retries. Failed births trigger backoff.
- **Combat:** adjacent targets are repeatedly attacked in two-instruction bursts, then rechecked. Uses radius-1 live sensing, no movement event queues or external inputs, changes to the engine, or special handling of specific rivals.

## Independent validation

Engine: Ant 1.0.0, repository commit `9180fbc`. Built with `make -j2`. The final policy was frozen before running these holdouts. Both seats, full map durations, default rules.

| Opponent | Presets (wins / 48) | Fixed maps (wins / 56) | Combined (wins / 104) |
|---|---:|---:|---:|
| bloodhounds | 48/48 | 54/56 | 102/104 |
| champion-1 | 48/48 | 50/56 | 98/104 |
| champion-2 | 46/48 | 47/56 | 93/104 |
| champion-3 | 47/48 | 52/56 | 99/104 |
| empire | 47/48 | 48/56 | 95/104 |
| engineers | 48/48 | 55/56 | 103/104 |
| federation | 46/48 | 48/56 | 94/104 |
| watchers | 47/48 | 48/56 | 95/104 |
| **Total** | **377/384** | **402/448** | **779/832** |

**832 holdout matches, 0 Myrmidon VM faults, 0 draws.** Myrmidon won the head-to-head series against every existing colony.

| Map | Wins / matches |
|---|---:|
| desert | 126/128 |
| maps/chokepoint.antmap | 49/64 |
| maps/close-contact.antmap | 64/64 |
| maps/maze.antmap | 50/64 |
| maps/open-harvest.antmap | 60/64 |
| maps/rich-scaling.antmap | 61/64 |
| maps/sand-gate.antmap | 59/64 |
| maps/scarce.antmap | 59/64 |
| maze | 126/128 |
| rich-cave | 125/128 |

**Campaign:** all 14 levels passed (including all eight roster duels), zero VM faults. Campaign fixtures were evaluated during development; they are not independent holdouts.

| Level | Outcome |
|---:|---|
| 1 | PASS |
| 2 | PASS |
| 3 | PASS |
| 4 | PASS |
| 5 | PASS |
| 6 | PASS |
| 7 | PASS |
| 8 | PASS |
| 9 | PASS |
| 10 | PASS |
| 11 | PASS |
| 12 | PASS |
| 13 | PASS |
| 14 | PASS |

## Reproduce

Extract the archive into the repository’s `colonies/` directory (creating `colonies/myrmidon`). From the repo root run:

```sh
make
./ant check colonies/myrmidon
./ant exaustive-tournament --focus myrmidon --maps rich-cave,desert,maze \
  --seeds myrmidon-final-01,myrmidon-final-02,myrmidon-final-03,myrmidon-final-04,myrmidon-final-05,myrmidon-final-06,myrmidon-final-07,myrmidon-final-08
./ant exaustive-tournament --focus myrmidon \
  --maps maps/chokepoint.antmap,maps/close-contact.antmap,maps/maze.antmap,maps/open-harvest.antmap,maps/rich-scaling.antmap,maps/sand-gate.antmap,maps/scarce.antmap \
  --seeds myrmidon-final-01,myrmidon-final-02,myrmidon-final-03,myrmidon-final-04
for i in $(seq 1 14); do ./ant campaign run "$i" colonies/myrmidon; done
```

## Limitations

The holdout does not prove optimality or invincibility: Myrmidon lost 53 of 832 matches. The policy accepts a small risk of a wasted or friendly second attack when the world changes between the first attack and the recheck; combat and sand relocation are deliberately local heuristics. The memory cache is approximate and can forget older visits through hash collisions. The colony was optimized for the repository’s stock rules; other rule overrides were not evaluated.
