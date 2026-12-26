# Reaver

A counter-colony for Ant 2.0's energy-storage meta, specialized for the long
Rich Cave matches in which Honeypot and Myrmidon excel. It uses only stock
instructions and rules.

## Strategy

| Class | Size | Radius | Role |
|---|---:|---:|---|
| queen | 14,500 | 2 | Expands into new territory, breeds Reavers |
| reaver | 10,700 | 2 | Pursues enemy stockpiles and breeds Marauders |
| marauder | 6,500 | 1 | Reserves energy, gathers when depleted, defends and attacks |

An ordinary attack is limited by the attacker's unused capacity. Against a
born-full storage ant, a full attacker mostly exchanges fees. Reaver's breeders
instead spawn when they have enough energy and detect a rival (even without
ground food), creating capacity to take enemy energy. A successful attack can
then finance the next birth. Radius-two breeders can approach an enemy before
its radius-one guards detect them. The larger reserve ants need fewer population
slots than the 3,000–4,000-size storage ants commonly used by the targets.

Outside combat, the breeders reproduce in resource patches; all classes take
accessible local energy and conserve a movement reserve during dry exploration.
The Marauder parks when nearly full. All births use a bounded scan of the eight
adjacent tiles, with cooldown after failed attempts. The queen's construction
cost is 15,632 (budget 16,000).

The policy has no access to opponent IDs, class names, hidden state or engine
internals. It counters the behavior rather than hard-coding a particular rival.

## Validation

Both seats, default rules, 24 unseen Rich Cave seeds, 100,000 cycles:

| Opponent | W | D | L |
|---|---:|---:|---:|
| Honeypot | 44 | 0 | 4 |
| Myrmidon | 46 | 0 | 2 |
| Total | 90 | 0 | 6 |

Reproduce from the repository root:

```sh
make
./ant check colonies/reaver
./ant tournament --maps rich-cave --cycles 100000 \
  --rounds 24 --prefix reaver-holdout --focus reaver \
  colonies/reaver colonies/honeypot colonies/myrmidon
./ant tournament --maps rich-cave --cycles 100000 --focus reaver
```

Reaver is not invincible. At the default 32,000 cycles it won 30/32 against
these two rivals in Rich Cave, 25/32 in Desert and 12/32 in Maze (eight distinct
transfer seeds, both seats). Its greedy movement has no sand clearing or global
pathfinding; walls can obstruct radius-two pursuit. Combat bursts intentionally
trade responsiveness for pressure: the second attack can hit a different ant
if occupancy changes; birth success is inferred from the energy change, which
can also be affected by concurrent attacks. The policy was selected for Rich
Cave, not for Maze or alternate rule overrides.
