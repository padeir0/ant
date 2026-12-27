# Ant — proposed language and assembler modifications

> Status: **Implemented in Ant 2.1.**
> This document records the approved scope and design; see spec.md for the authoritative ISA and the implementation report for verification.
> Baseline: Ant 2.0 (`spec.md`, `vibe-readme.md`), main at
> `82938c5897dc60cb1a95312c5767fc5876e938b7` (uploaded repository).
> Objective: make the campaign playable by people writing assembly by hand.

The language should remain assembly. Players should decide how ants allocate
energy, cooperate, fight, navigate and reproduce, rather than repeatedly
implementing eight-direction scans, managing temporary registers for trivial
branches, or copying live state into temporary registers.

## 1. Scope and decisions

| ID | Requirement or decision | Status |
|---|---|---|
| M01 | Add `argmax`, `argmin` and `find` spatial queries. | Confirmed |
| M02 | Add `rand-dir`. | Confirmed |
| M03 | Support comparisons directly in conditional `goto`. | Confirmed |
| M04 | Allow `spawn` to return a success flag. | Confirmed |
| M05 | Expose capacity, construction costs and action fees as built-in constants. | Confirmed |
| M06 | Stackless subroutines. | Deferred |
| M07 | Selective library imports and code reuse. | Deferred |
| M08 | Optional navigation standard library. | Deferred |
| M09 | Remove the `energy` and `position` instructions; expose read-only registers `energy`, `pos-x` and `pos-y`. | Confirmed |
| M10 | Add native logical `or` and `and` instructions. | Confirmed |
| M11 | Replace `set-g`, `set-l`, `set-ge`, `set-le`, `set-e` and `set-ne` with `set DESTINATION if CONDITION`. | Confirmed |
| D01 | Each native operation executes in exactly one cycle and counts as one emitted instruction. | Confirmed |
| D02–D04 | Subroutines, return slots, selective imports and code reuse are removed from the current scope. | Deferred; previous proposals superseded |

The confirmed requirements supersede the previous draft. Detailed operand
semantics and constant names below are proposed where not explicitly specified
by the author. Implementation was subsequently authorized by the author.

## 2. Spatial queries

### Syntax

```asm
argmax food where tags == GROUND within 1 -> r0, r1, r2
argmin food where tags == GROUND within 1 -> r0, r1, r2
find enemies within 1 -> r0, r1
find tags == SAND within 2 -> r0, r1
```

- `argmax FIELD [where PREDICATE] [within R] -> dx, dy, value`
- `argmin FIELD [where PREDICATE] [within R] -> dx, dy, value`
- `find PREDICATE [within R] -> dx, dy`

A field is one of the existing tile arrays: `food`, `tags`, `obstacles`,
`friends`, `enemies`, `marks`, or `ttls`. Inside a predicate, a bare field
denotes its value at the candidate tile rather than an explicitly indexed tile.

A predicate is either a nonzero test (`enemies`) or a comparison of a tile
field against an ordinary scalar value operand (`food >= MIN_FOOD`,
`tags == GROUND`). The initial comparison operators are
`==`, `!=`, `<`, `<=`, `>`, `>=`. General expressions, nested queries and
compound predicates are deliberately deferred; use separate logical
instructions when combining computed conditions.

### Semantics

1. Enumerate the square of integer relative offsets within radius R; if omitted,
   use the class radius. Explicit R may be a value operand and must be an integer
   between zero and the class radius; otherwise reject at assembly time when
   statically known, or fault at runtime.
2. Exclude (0,0) and coordinates outside the world. A radius of zero therefore
   yields no candidates. Rock, sand and occupied tiles are not automatically
   excluded: use a predicate when needed.
3. Read the same start-of-cycle observation snapshot as existing tile reads.
   Evaluate scalar predicate operands once, before the search.
4. `find` returns the first matching candidate. `argmax`/`argmin` select the
   maximum/minimum value among matching candidates. Traverse row-major
   (ascending dy, then dx); retain the first candidate on a tie.
5. A missing result is (0,0) for `find`, and (0,0,EMPTY) for the other
   instructions. A successful coordinate pair is never (0,0). Field values
   are compared numerically, including EMPTY; do not assume EMPTY alone
   distinguishes a missing result when querying marks.
6. Destinations follow current rules: resolve addresses before writing and
   reject aliased destinations. A fault produces no partial result.

Example: choose the richest accessible adjacent tile, then fall back to
exploration if no useful food exists.

```asm
seek:
    argmax food where tags == GROUND within 1 -> r0, r1, r2
    goto wander if r2 < MIN_FOOD
    move r0, r1
```

Example: seek an enemy without expanding eight branches.

```asm
    find enemies within 1 -> r0, r1
    or r0, r1 -> r2
    goto forage if r2 == 0
    attack r0, r1
    goto loop
```

Alternatively, a maximum query can detect any adjacent enemy and return
a success value of 1:

```asm
    argmax enemies within 1 -> r0, r1, r2
    goto forage if r2 != 1
    attack r0, r1
```

A query does not move, attack, reserve a tile, or guarantee a clear path. A
target at radius greater than one must be converted to an adjacent step
(e.g. using `dirTo`); a sensed target may change before an action commits.
Radius cost, limits and occlusion rules remain unchanged.

**Cost:** one emitted VM instruction, one cycle, with a proposed zero default
energy fee (configurable like other opcodes). A radius-R query examines at most
`(2R+1)^2 - 1` offsets. This is deliberately a stronger primitive, not
syntactic sugar for an unrolled scan; test the effect on larger sensing radii.

## 3. Random direction

```asm
rand-dir -> r0, r1
```

Return one of the eight adjacent offsets uniformly, using the existing
deterministic random-number mechanism. Use the row-major direction list
excluding (0,0), equivalent to drawing one integer in [0,8).

It does not inspect terrain or choose a free tile. In particular, it works
with radius zero. Destination rules remain unchanged. One instruction, one
cycle, with a proposed zero default fee.

```asm
    rand-dir -> r0, r1
    goto loop if tags[r0,r1]
    move r0, r1
```

## 4. Read-only special registers

Remove the `energy -> DESTINATION` and `position -> X, Y` instructions
entirely. Replace them with three read-only special registers:

| Register | Value |
|---|---|
| `energy` | Current energy of the executing ant. |
| `pos-x` | Current absolute x-coordinate of the executing ant. |
| `pos-y` | Current absolute y-coordinate of the executing ant. |

These are live, derived values read from the same start-of-cycle state used
by existing observations. They are available wherever a register is legal
as a value operand, including arithmetic, comparison, action operands and
computed addresses (subject to the normal bounds and integer checks). They
are not additional writable general-purpose registers, private-memory cells,
or compile-time constants. Reading them as part of another instruction
requires no additional cycle or fee.

```asm
goto recover if energy < 900
sub CAPACITY, energy -> r0
dirTo pos-x, pos-y, [0], [1] -> r1, r2
mov energy -> r3
mov pos-x -> [2]
mov pos-y -> [3]
```

Reject writes to any of the special registers at assembly time, including
the destination of `mov`, `set`, `rand`, `spawn` or any multi-output
instruction. Reserve their names against conflicting declarations.
No new persistent state or memory charge is needed: the values already
exist on each ant. There is no special `position` register.

## 5. Conditional branching and boolean assignment

### Shared condition syntax

Keep `goto LABEL` and `goto LABEL if VALUE`. Replace the six existing
comparison/assignment instructions with a single `set` instruction that
uses the same conditions as `goto`.

```text
CONDITION := VALUE | VALUE COMPARISON VALUE
COMPARISON := == | != | < | <= | > | >=

goto LABEL [if CONDITION]
set DESTINATION if CONDITION
```

VALUE is an ordinary value operand, including the new read-only registers.
A single value is true if nonzero; a comparison is true exactly when its
relation holds. Inputs are read from the start-of-cycle state before any
write. No temporary register is implicitly allocated or clobbered.

```asm
goto recover if energy < 900
goto blocked if tags[r0,r1] != GROUND
goto eat if food[0,0] >= MIN_FOOD
set r0 if energy >= SPAWN_COST(worker)
set [0] if tags[r1,r2] == SAND
set r1 if enemies[-1,0]
```

- `goto` transfers control if the condition is true; otherwise it advances.
- `set` **always writes** 1 if true or 0 if false; it is a boolean
  assignment, not a conditional write that leaves the old value unchanged.
- The old `set-g`, `set-l`, `set-ge`, `set-le`, `set-e` and `set-ne`
  mnemonics are removed, not retained as aliases.
- A fault leaves the destination unchanged and follows the existing fault
  rule. No general arithmetic expression syntax, compound conditions or
  implicit actions are introduced.

Each branch and boolean assignment is a native one-cycle, one-instruction
operation. `goto` retains its configured fee. The proposed default fee for
`set` is zero, independently configurable.

## 6. Logical operations

```asm
and r0, r1 -> r2
or r0, r1 -> r2
```

`and A, B -> DESTINATION` writes 1 if both operands are nonzero and 0 otherwise.
`or A, B -> DESTINATION` writes 1 if at least one operand is nonzero and 0
otherwise. These are logical operations, not bitwise operations. All scalar
values follow the same truthiness rule as conditional `goto` and `set`:
zero is false; any nonzero value, including a negative value, is true.

Both operands are evaluated before any write (no short-circuit evaluation).
A fault produces no output. Inputs may be ordinary value operands, and
the destination must be a writable register or private-memory cell; it may
alias an input because all reads precede the write. Both operations take
one cycle, emit one instruction, and have proposed zero default fees.

```asm
; Eat only when there is food and available capacity.
set r0 if energy < CAPACITY
set r1 if food[0,0] > 0
and r0, r1 -> r2
goto eat if r2
```

```asm
; A successful find returns a nonzero coordinate pair.
find enemies within 1 -> r0, r1
or r0, r1 -> r2
goto forage if r2 == 0
attack r0, r1
```

Logical negation requires no new instruction: `set r0 if r0 == 0`.
For now, use explicit instructions to combine boolean results rather than
introducing `&&` or `||` into the condition grammar.

## 7. Spawn result

```asm
spawn worker, r0, r1
spawn worker, r0, r1 -> r2
```

The optional destination receives 1 if a child is actually created and 0
if the valid attempted spawn fails. Preserve the old form and all existing
spawn rules, costs, priorities and contest order.

The result must reflect **commit**, not predicted success at evaluation.

- Resolve and validate the destination address along with the input operands
  during evaluation; retain the resolved address in the pending action.
- A valid, affordable attempt that reaches commit writes 0 for an occupied,
  blocked, outside or self tile, exhausted population cap, insufficient
  construction energy at commit, or other ordinary spawn rejection.
- Write 1 only after successfully adding the child and charging construction
  cost. The flag is observable by the ant on its next executed instruction.
- Unaffordable attempt fees and operand faults retain existing behavior:
  no result write, no spawn. Invalid destination addresses must prevent the
  action, not merely suppress its result.
- If the parent is removed before its action, it does not commit. If it
  survives at zero energy, normal action commit still applies; any result
  can survive in its registers/memory through coma.

Example:

```asm
    spawn worker, r0, r1 -> r2
    goto failed if r2 == 0
    add [0], 1 -> [0]
```

One instruction, one cycle, unchanged attempt and construction charges.
The new result must not be another action, a second cycle or an energy-delta
heuristic.

## 8. Built-in constants

These are read-only values substituted using the actual class definitions and
active match configuration, not numbers hardcoded to default rules.

| Proposed name | Meaning |
|---|---|
| `CAPACITY` | Current class body size / maximum energy. |
| `CAPACITY(worker)` | Named class body size. |
| `CONSTRUCTION_COST` | Current class construction cost, excluding attempt fee. |
| `CONSTRUCTION_COST(worker)` | Named class construction cost, excluding attempt fee. |
| `SPAWN_COST(worker)` | Construction cost plus the configured spawn attempt fee. |
| `FEE_MOVE` | Actual movement fee for the current class size. |
| `FEE_HARVEST`, `FEE_DEPOSIT`, `FEE_ATTACK`, `FEE_BUILD`, `FEE_SPAWN` | Configured fees; spawn is attempt fee only. |
| `FEE_SEND`, `FEE_RECV`, `FEE_READ` | Configured communication fees. |
| `FEE_MARK_BASE`, `FEE_MARK_TTL_RATE` | Base marking fee and configured cost per TTL cycle. |
| `FEE_MARK(TTL)` | Total valid mark fee for a compile-time TTL: base + ceil(TTL × rate). |

```asm
    goto full if energy >= CAPACITY
    goto forage if energy < SPAWN_COST(worker)
    spawn worker, r0, r1 -> r2
```

For actual spawn decisions, a player may still want a discretionary reserve.
The constant reflects the nominal total charge, not a promise that a spawn
will succeed. For dynamically computed mark TTL, use the base and rate
constants with existing arithmetic.

Resolve class costs after assembling and sizing **all** classes, including
forward references. Then substitute immediate operands without changing
instruction counts. Avoid circular size/cost dependencies: these cost
expressions must not control code generation or class layout.

## 9. Migration to the new syntax

These are deliberate breaking changes to the assembly language. All affected
source must be migrated, not silently accepted through compatibility aliases.

| Before | After |
|---|---|
| `energy -> r0` | `mov energy -> r0`, or use `energy` directly |
| `position -> r0, r1` | Use `pos-x` and `pos-y` directly, or copy them separately with `mov` |
| `set-g a, b -> r0` | `set r0 if a > b` |
| `set-l a, b -> r0` | `set r0 if a < b` |
| `set-ge a, b -> r0` | `set r0 if a >= b` |
| `set-le a, b -> r0` | `set r0 if a <= b` |
| `set-e a, b -> r0` | `set r0 if a == b` |
| `set-ne a, b -> r0` | `set r0 if a != b` |

A comparison followed immediately by a conditional jump can often be fused:

```asm
; Before:
energy -> r7
set-l r7, LIMIT -> r0
goto refuel if r0

; After:
goto refuel if energy < LIMIT
```

Only apply this simplification when the eliminated values are not needed later
and the intended timing/observation semantics permit it. Replacing a stored
energy or position sample with a live register can change behavior if the ant
has moved or gained/lost energy in the meantime; preserve explicit copies
where the old program relies on saved observations. Copying both position
coordinates now takes two `mov` instructions when copies are necessary.

Migrate the affected colonies, examples, campaign opponents, assembly test
fixtures, generated assets and documentation. Update configuration fees,
opcode tables, profiling/debugging and snapshot/replay handling for removed
and added operations. Distinct custom fees for the removed comparisons cannot
all be preserved by one `set` opcode; expose the new fee key and diagnose
obsolete keys rather than silently changing user-configured rules. Old
snapshots that use incompatible opcode IDs or instruction syntax must not be
silently interpreted under the revised format.

## 10. Illustrative handwritten worker

```asm
.class worker
.size 3000
.memory 0
.radius 1
.const MIN_FOOD 20

loop:
    set r0 if energy < CAPACITY
    set r1 if food[0,0] >= MIN_FOOD
    and r0, r1 -> r2
    goto eat if r2
    argmax food where tags == GROUND within 1 -> r0, r1, r2
    goto wander if r2 < MIN_FOOD
    move r0, r1
    goto loop
wander:
    rand-dir -> r0, r1
    goto loop if tags[r0,r1]
    move r0, r1
    goto loop
eat:
    harvest
    goto loop
```

This is an illustration of the revised syntax, not a tested campaign
strategy. It uses only native instructions and ordinary labels: there are
no subroutines, imports, macros or implicit library dependencies.

## 11. Suggested implementation order and acceptance criteria

Implementation sequence and acceptance criteria.

| Phase | Deliverable | Acceptance |
|---|---|---|
| P1 | Special registers; comparison branches; new `set`, `and` and `or` | Correct live reads, read-only enforcement, six comparisons, truthiness, false assignment, non-short-circuit evaluation and one-cycle semantics; old mnemonics rejected; affected sources migrated. |
| P2 | Spatial queries and random directions | Correct snapshots, bounds, ties, missing results, seeded randomness, alias faults and single-cycle semantics. |
| P3 | Spawn status and capacity/fee/cost constants | Success/failure matches committed births, including contested tiles and insufficient funds. Faults and unaffordable instructions do not write. Costs match runtime under rule overrides. |
| P4 | Campaign/editor integration and validation | All migrated colony, example and campaign sources assemble in native and browser builds; documented syntax, cost diagnostics, deterministic snapshots/replay, and handwritten example verified. |

The current engine has one C implementation shared by CLI and Wasm. Keep that
architecture. New instructions and special registers must be exposed
consistently in the reference, assembler diagnostics, tuner, editor,
snapshots, profiling and Wasm build. Preserve deterministic observation
and commit order. Do not change victory, movement, resource transfer,
sensing radius or the existing construction pricing formula to compensate
implicitly for the convenience instructions.

Run `make test`, followed by `./rebuild && node tests/wasm.js` when engine
or browser code changes. Benchmark old versus migrated strategies on
campaign levels and held-out seeds, measuring faults, executed instruction
counts, fees, construction cost, births and final score. The confirmed
one-cycle operations can change performance and construction prices; measure
those effects rather than assuming that the new language is balanced.

## 12. Deferred work and non-goals

Subroutines (including stackless calls, return slots and recursion rules),
code reuse, includes, selective library imports and the navigation standard
library are deferred. Do not implement them or add infrastructure for them
in the current revision. Compound predicates, macros, named register and
memory aliases, advanced navigation and additional spatial reducers also
remain outside the current scope. Do not add automatic pathfinding or a
general-purpose expression language.

The previous return-slot, linking and subroutine-syntax confirmation
questions no longer apply. The one-cycle rule is confirmed for every native
operation in scope.

The ISA and colony migration are implemented. See the implementation report for tests, results and limitations.


## Follow-up: move status and current-tile sensing

The later author-approved ISA extension retains `move dx, dy` and adds
`move dx, dy -> d`, mirroring `spawn`'s optional commit-time result (1 on
actual movement, 0 on a valid unsuccessful attempt; no write on fault,
unaffordability or removal). The briefly introduced `tile-energy` operand
was removed by author decision: `food[0,0]` already reads the current tile
with no extra instruction or fee. No `curr-tile` instruction or new opcode
is introduced. The authoritative
syntax, all seven query FIELD names, and the updated action-result rules
are in spec.md §§5–6. Stock colony sources use the existing sensing arrays and compact
loops; their instruction timing and construction costs can differ.
