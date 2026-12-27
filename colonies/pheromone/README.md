# Pheromone

Food-directed moves encode their one-step direction in expiring public marks. Later explorers that cannot see useful food may probabilistically follow a valid local trail.

**Intended niche:** Orchard, Maze, rich pockets

**Counterplay:** Stale or hostile trails waste movement; marks are public and unauthenticated.

Tunables are declared in queen.ant; see competition.md for independent promotion criteria. This is a prototype, not a promoted champion.

## Evidence

Final 8,000-cycle training panel: 5/0/11 W/D/L; signature-disabled ablation: 6/0/10. Frozen holdout: 24/0/0 W/D/L over 24 games, 83.9% mean energy share, 0 VM faults.

See ant-ideas-report.md and ant-ideas-evidence/ for maps, seeds, opponents, source changes, and all per-game records.
