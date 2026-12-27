'use strict';
// Ant 2.1 ISA reference. Each example is a single instruction, not a full program.
const AntDocs = (() => {
  const groups=[
    ['Data and arithmetic',[
      ['mov','mov a -> d','mov tile-energy -> r0','Copy a value. tile-energy is the live ground energy here. Read or write private memory with [address], e.g. mov r0 -> [0].'],
      ['add','add a, b -> d','add r0, 1 -> r0','Sum two values.'],
      ['sub','sub a, b -> d','sub energy, FEE_MOVE -> r0','Subtract b from a.'],
      ['mul','mul a, b -> d','mul r0, 2 -> r1','Multiply.'],
      ['div','div a, b -> d','div r0, 2 -> r1','Floating-point division; zero divisor faults.'],
      ['mod','mod a, b -> d','mod r0, 8 -> r1','Remainder; zero divisor faults.'],
      ['floor','floor a -> d','floor r0 -> r1','Round down. Use integer values for offsets and addresses.'],
      ['ceil','ceil a -> d','ceil r0 -> r1','Round up.'],
      ['abs','abs a -> d','abs r0 -> r1','Absolute value.'],
      ['sqrt','sqrt a -> d','sqrt 16 -> r0','Square root; negative input faults.'],
      ['sin','sin a -> d','sin r0 -> r1','Sine in radians.'],
      ['cos','cos a -> d','cos r0 -> r1','Cosine in radians.'],
      ['atan2','atan2 y, x -> d','atan2 r1, r0 -> r2','Angle of vector (x,y) in radians.'],
      ['clamp','clamp v, lo, hi -> d','clamp r0, -1, 1 -> r0','Bound to the interval; faults if lo > hi.'],
    ]],
    ['Control flow and randomness',[
      ['set','set d if CONDITION','set r0 if energy < 500','Writes 1 when true, 0 otherwise.'],
      ['and','and a, b -> d','and r0, r1 -> r2','1 iff both values are nonzero; both operands evaluated.'],
      ['or','or a, b -> d','or r0, r1 -> r2','1 iff either value is nonzero; both operands evaluated.'],
      ['goto','goto LABEL [if CONDITION]','goto loop if r0 == 0','Jump to a label, optionally on a true condition.'],
      ['rand','rand n -> d','rand 8 -> r0','Seeded integer in [0,n); n must be a positive integer.'],
      ['rand-dir','rand-dir -> dx, dy','rand-dir -> r0, r1','Uniform seeded adjacent offset, never (0,0); ignores terrain.'],
    ]],
    ['Perception',[
      ['argmax','argmax FIELD [where PREDICATE] [within R] -> dx, dy, value','argmax food where tags == GROUND within 1 -> r0, r1, r2','Find largest field value among matching sensed tiles. No match: (0,0,EMPTY).'],
      ['argmin','argmin FIELD [where PREDICATE] [within R] -> dx, dy, value','argmin food where tags == GROUND within 1 -> r0, r1, r2','Find smallest field value; same filtering and no-match convention.'],
      ['find','find PREDICATE [within R] -> dx, dy','find enemies within 1 -> r0, r1','Find first matching sensed tile; no match: (0,0).'],
      ['obstacle-count','obstacle-count -> d','obstacle-count -> r0','Count obstacles, including outside, excluding self.'],
      ['friend-count','friend-count -> d','friend-count -> r0','Count friends excluding self.'],
      ['enemy-count','enemy-count -> d','enemy-count -> r0','Count enemies excluding self.'],
      ['total-energy','total-energy -> d','total-energy -> r0','Sum ground energy over the sensing square, including self.'],
      ['total-marks','total-marks -> d','total-marks -> r0','Count marked tiles, including self.'],
      ['strongest-mark','strongest-mark -> dx, dy, value','strongest-mark -> r0, r1, r2','Locate the mark with longest remaining TTL, including here; returns its mark value. None: (0,0,EMPTY).'],
      ['weakest-mark','weakest-mark -> dx, dy, value','weakest-mark -> r0, r1, r2','Locate the mark with shortest remaining TTL; same outputs and no-mark convention.'],
    ]],
    ['Vectors',[
      ['dist','dist x1, y1, x2, y2 -> d','dist pos-x, pos-y, 0, 0 -> r0','Euclidean distance.'],
      ['inner','inner x1, y1, x2, y2 -> d','inner r0, r1, r2, r3 -> r4','Dot product.'],
      ['scale','scale x, y, k -> dx, dy','scale r0, r1, 2 -> r2, r3','Multiply both components by k.'],
      ['vecsum','vecsum x1, y1, x2, y2 -> dx, dy','vecSum r0, r1, 1, 0 -> r2, r3','Add vectors componentwise.'],
      ['vecsub','vecsub x1, y1, x2, y2 -> dx, dy','vecSub r0, r1, 1, 0 -> r2, r3','Subtract second vector from first.'],
      ['dirto','dirto x1, y1, x2, y2 -> dx, dy','dirTo pos-x, pos-y, 5, 5 -> r0, r1','Sign of target minus source, a one-tile step; not pathfinding.'],
      ['colinear','colinear x1, y1, x2, y2, tol -> d','colinear r0, r1, r2, r3, 0.1 -> r4','1 if absolute determinant ≤ nonnegative tolerance, otherwise 0.'],
    ]],
    ['Actions',[
      ['move','move dx, dy [-> d]','move r0, r1 -> r2','Move to an empty, unblocked adjacent tile. Optional result: 1 on actual movement, 0 on blocked, occupied, outside, self (0,0), or lost contest. No write on fault, unaffordability or removal. Destination can be a register or private memory. Default size-dependent fee: 2–20.'],
      ['harvest','harvest','harvest','Take ground energy under the ant, capped by free capacity and floor(0.30 × size). Default fee 5.'],
      ['deposit','deposit dx, dy, amount','deposit 1, 0, 50','Give nonnegative integer energy to an ant there, or to the ground if empty or here. Cap floor(0.70 × size); fee 5.'],
      ['attack','attack dx, dy','attack -1, 0','Steal up to floor(0.65 × size) from an adjacent ant, friend or foe, within free capacity; remove a comatose ant. Fee 15.'],
      ['spawn','spawn CLASS, dx, dy [-> d]','spawn worker, 1, 0 -> r0','Attempt birth on a free adjacent tile. Fee 50 even on failure; successful birth also pays construction cost. Optional output 1 on actual commit success, 0 on valid failed attempt; no write on fault, unaffordability or removed parent.'],
      ['build','build fx, fy, tx, ty','build 1, 0, 0, 1','Move nearby sand to an empty unblocked adjacent tile. Neither offset may be (0,0); size ≥ 2200 by default. Fee 30.'],
    ]],
    ['Communication',[
      ['mark','mark a, ttl','mark 42, 100','Write a value at the current tile for ttl cycles (default 1–1200). EMPTY clears; fee 1 + ceil(0.04 × TTL).'],
      ['read','read -> d [, t]','read -> r0, r1','Read current tile mark value and optionally remaining TTL; absent mark gives EMPTY, 0. Fee 1.'],
      ['send','send a','send energy','Broadcast a number other than EMPTY. Receivers must have the sender within their own radius after movement. Fee 1.'],
      ['recv','recv -> x, y, a','recv -> r0, r1, r2','Pop a FIFO message containing sender absolute position and value; empty gives (-1,-1,EMPTY). Fee 1.'],
    ]]
  ];
  const intro=`<h2>Assembly language · Ant 2.1</h2>
<p>Every active ant evaluates one instruction per cycle against a start-of-cycle snapshot. Code is shared by class, but registers, private memory and instruction pointer belong to each ant. Actions compete at commit; a valid observation is not a reservation.</p>
<h3>Registers and operands</h3>
<table><tbody><tr><th>r0–r7</th><td>Eight read/write binary64 registers, initialized to zero.</td></tr><tr><th>energy</th><td>Read-only live energy at start of cycle.</td></tr><tr><th>tile-energy</th><td>Read-only ground energy under the ant at the start of the cycle; equivalent to food[0,0], even at radius 0. Not a compile-time constant.</td></tr><tr><th>pos-x, pos-y</th><td>Read-only absolute coordinates, x right, y down.</td></tr><tr><th>[address]</th><td>Private memory; address is an integer in [0, memory size). Use mov to transfer.</td></tr><tr><th>Literal / constant</th><td>Numeric read-only operand. Outputs must be r0–r7 or [address], and multiple outputs must be distinct.</td></tr></tbody></table>
<p>Example: <code>mov energy -&gt; r0</code> saves a sample; <code>mov r0 -&gt; energy</code> is invalid. Inputs and addresses are evaluated before writes. Conditions are one value (nonzero is true) or two values compared using ==, !=, &lt;, &lt;=, &gt;, &gt;=. No compound expressions.</p>
<h3>Class declarations</h3><pre>.class scout
.size 250
.memory 4
.radius 1
.const LIMIT 100
.tune REFUEL 900 700 1100 100
.enum SEEK, RETURN
loop:
    goto refuel if energy &lt; LIMIT
    rand-dir -&gt; r1, r2
    goto loop if tags[r1,r2] != GROUND
    move r1, r2
    goto loop
refuel:
    harvest
    goto loop</pre>
<p>One instruction per line; ; and # start comments. Labels and names are case-sensitive; registers and instruction names are not. Falling off the end wraps. .radius defaults to 0; .memory defines private cells; .tune is a colony-wide constant on a tuner grid; .enum assigns successive values from 0.</p>
<h3>Offsets and sensing</h3><p>Physical actions use integral relative offsets from −1 to 1. Sensing arrays use pairs within the class radius (0–8 by default), e.g. <code>food[r0,r1]</code>; (0,0) is here. Walls do not occlude. Arrays are read-only. Computed invalid offsets or addresses fault; nonfinite results fault.</p>
<h3>Spatial query FIELD names</h3><p>All seven case-insensitive fields below can be used bare (without indices) by argmax, argmin and as the left side of find/where predicates. The same fields can be read as arrays with two offsets.</p><table><tbody><tr><th>food</th><td>Ground energy (0 outside).</td></tr><tr><th>tags</th><td>GROUND=0, FRIEND=1, ENEMY=2, ROCK/OBSTACLE=3, OUTSIDE=4, SAND=5.</td></tr><tr><th>obstacles</th><td>0 for non-obstacles; ROCK=3, OUTSIDE=4, or SAND=5.</td></tr><tr><th>friends</th><td>1 if occupied by a friendly ant (including self); 0 otherwise.</td></tr><tr><th>enemies</th><td>1 if occupied by an enemy ant; 0 otherwise.</td></tr><tr><th>marks</th><td>Mark value (EMPTY = −2147483648 if absent).</td></tr><tr><th>ttls</th><td>Remaining mark lifetime; 0 if absent.</td></tr></tbody></table>
<p>Queries examine in-world tiles except self, using row-major tie breaks (dy, then dx). Within 0 always finds nothing; read tile-energy for food here. Outside tiles cannot match. PREDICATE is FIELD (nonzero) or FIELD comparison VALUE. Use ttls &gt; 0 or marks != EMPTY to find marks; a bare marks predicate also matches EMPTY. Example: <code>argmin ttls where ttls &gt; 0 -&gt; r0, r1, r2</code>. R defaults to the class radius, is integral and cannot exceed it. A query can return distant offsets: use dirTo before a physical action or search within 1. Summary operations use the full radius. Marks are not authenticated.</p>
<h3>Economy</h3><p>Construction = ceil(size + 0.03×memory² + 0.005×instructions² + 100×radius³) under default rules. Starting class cost must be ≤ 16,000 before spawn fee. Use CAPACITY, CAPACITY(CLASS), CONSTRUCTION_COST, CONSTRUCTION_COST(CLASS), SPAWN_COST(CLASS), FEE_MOVE, FEE_HARVEST, FEE_DEPOSIT, FEE_ATTACK, FEE_BUILD, FEE_SPAWN, FEE_SEND, FEE_RECV, FEE_READ, FEE_MARK_BASE, FEE_MARK_TTL_RATE and FEE_MARK(TTL) to obtain actual rule-specific values. Failed actions still pay; ants at zero energy stop executing until revived.</p>`;
  const tips=[
    'Start with a simple loop: harvest when there is food here, then look for nearby food. Reserve enough energy to move again.',
    'Check tags or obstacles before moving; move dx, dy -> r0 reports actual movement. Even failed moves consume energy. Use a radius of at least 1 to inspect neighbors.',
    'Sand blocks movement but can be relocated with build by a sufficiently large ant. Sometimes a detour is cheaper.',
    'You must outscore or eliminate the rival. Compare retained energy, not just total harvested energy.',
    'Food is scarce here. Avoid expensive failed actions and excessive spawns.',
    'Walls and corridors make direct headings unreliable. Check an adjacent tile before moving; consider remembering turns.',
    'A larger radius improves information but increases construction cost cubically. Choose radius intentionally.',
    'Only sand can be built; the destination must be free. Inspect terrain and consider an alternative route.',
    'Check the actual result of spawn using -> r0. Successful reproduction needs both energy and free tiles.',
    'In corridors, adjacent scans can avoid wasting cycles on blocked moves. Use within 1 for legal action offsets.',
    'Movement consumes energy. Keep a reserve, and compare the cost of chasing to the benefit of gathering food.',
    'Marks and messages are not authenticated. Inspect TTL and verify sensed terrain rather than trusting a signal blindly.',
    'If your colony loses at the cycle cap, inspect per-team retained energy, deaths, births, and fees in Stats.',
    'Use Debug to inspect an ant’s registers and next instruction; test small policy changes rather than increasing complexity blindly.'
  ];
  return {groups,intro,tips};
})();
if(typeof module!=='undefined')module.exports=AntDocs;
