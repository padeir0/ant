# Homeostat

Exponential moving estimates of local resources, enemy pressure and congestion select defenders, foragers or stationary reserves. Failed births trigger a backoff.

**Intended niche:** Mixed terrains; resource patches with changing danger

**Counterplay:** Attack before local estimates react, or force false local congestion.

Tunables are declared in queen.ant; see competition.md for independent promotion criteria. This is a prototype, not a promoted champion.

## Evidence

Final 8,000-cycle training panel: 15/0/1 W/D/L; signature-disabled ablation: 15/0/1. Frozen holdout: 13/0/11 W/D/L over 24 games, 44.9% mean energy share, 0 VM faults.

See ant-ideas-report.md and ant-ideas-evidence/ for maps, seeds, opponents, source changes, and all per-game records.
