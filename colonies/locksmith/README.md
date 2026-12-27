# Locksmith

A terrain-driven, excavating colony. No map identifiers, starting
coordinates, stored destinations, or map-specific routes enter the policy.

- **Queen:** size 14,500, radius 2. Hatches one independent miner and creates
  7,500-capacity caches when food exceeds her remaining capacity.
- **Miner:** size 6,000, radius 2. Forages and excavates independently and
  stores its surplus in 3,400-capacity reserves.
- **Navigation:** persistent eight-way headings; choose an inward heading
  if an edge is sensed, follow local food, seek unvisited sand, and follow
  obstacles clockwise. Short-lived trail marks reduce immediate revisits.
  After a bounded contour segment, resume straight exploration. Excavation
  parks sand behind the ant or on low-value vacant ground.
- **Economy:** keep an exploration reserve instead of spending all energy
  on movement. Idle reservoirs defend themselves and move off valuable
  food tiles when possible.

The policy uses the same instructions and parameters on every map. It is
not an exhaustive pathfinder; short-lived trails may expire, narrow
passages may become crowded, and sparse maps can exhaust its exploration
budget.

## Run

From the repository root:

```sh
./ant check colonies/locksmith
sh tests/locksmith.sh
sh tests/locksmith.sh --competitive
```

The default test checks both original challenge maps in solo mode, using
the native engine and both starting orientations. The optional
competitive test evaluates both seats against the current roster on all
five maps, with a minimum 60% win rate on each procedural preset.

In Sandbox, choose Locksmith and the map. Select None as the opponent for
a solo depletion victory. For static assets run `make assets`; for an
offline WebAssembly distribution run `./rebuild`.
