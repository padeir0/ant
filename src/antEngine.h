#ifndef ANT_ANTENGINE_H
#define ANT_ANTENGINE_H
#include "antAsm.h"
#include "antWorld.h"
#include "antSense.h"
#include "alloc/pool.h"
/* ---- engine ---- */
typedef struct {
  double spawns, kills, moves, harvested, transferred, stolen, fees, spawnOverhead,
         buildAttempts, builds;
} Metrics;
typedef struct {
  uint64_t opCounts[antConfig_OP_COUNT];
  double opFees[antConfig_OP_COUNT];
  int births[64], deaths, peak, faults, population;
  Metrics metrics;
} TeamStats;
typedef enum { antEngine_DEBUG_EXEC, antEngine_DEBUG_BIRTH, antEngine_DEBUG_DEATH, antEngine_DEBUG_MOVE, antEngine_DEBUG_SAND,
  antEngine_DEBUG_HARVEST, antEngine_DEBUG_DEPOSIT, antEngine_DEBUG_STEAL, antEngine_DEBUG_MARK, antEngine_DEBUG_SEND, antEngine_DEBUG_RECV,
  antEngine_DEBUG_DROP, antEngine_DEBUG_COMA, antEngine_DEBUG_REVIVE, antEngine_DEBUG_VISIT } DebugKind;
typedef struct { int kind,cycle,id,team,line,a,b; double value,extra; } DebugEvent;
typedef void (*DebugSink)(void *context,DebugEvent event);
typedef struct {
  int winner;              /* 0, 1 or -1 for draw */
  int cycles;
  const char *victory;     /* "military", "resource" or "draw" */
  int count[2], awake[2];
  double energy[2], initialGround, finalGround, startEnergy;
  Metrics metrics;
  TeamStats teams[2];
  long faults;
  char firstFault[200];
} Result;
typedef struct Sim Sim;
typedef struct { double v[3]; } Event;
typedef struct { int head, len, cap; Event *items; } Queue;
typedef struct {
  int id, team, tile, birth, ip, alive, slot;
  const Class *cls;
  double energy, reg[8], *mem;
  Queue inbox;
} Ant;
typedef struct {
  Ant *ant;
  double fee;
  int affordable, ip, nw, popInbox;
  struct { uint8_t mem; int index; double v; } w[3];          /* recv and mark summaries write three */
  int act;                 /* opcode of the world action, or -1 */
  int x, y, toX, toY, classIndex, resultDest, resultMem;
  double value, ttl;
  const char *fault;
} Pending;
typedef struct { int id, x, y; double value; } Broadcast;
struct Sim {
  Config c;
  IAllocator allocator; Pool *pool; void *poolBuffer; size_t chunkSize;
  int solo, failed;
  const Colony *colony[2];
  World w;
  Ant **ants;              /* id order; dead entries are compacted each cycle */
  Ant **slots;             /* occupancy handle -> ant */
  int *freeSlots, nfree, nants, live, cap, nextId, cycle, over, winner;
  const char *victory;
  Pending *pending, **order;
  Broadcast *casts; int ncasts;
  int *marked, nmarked; uint8_t *isMarked;
  uint32_t seedHash;
  Metrics m; TeamStats teamStats[2];
  DebugSink debug; void *debugContext;
  double initialGround, startEnergy;
  long faults; char firstFault[200];
};

static inline void i_antEngine_debug(const Sim *s,int kind,const Ant *ant,int line,int a,int b,double value,double extra) {
  if(s->debug) s->debug(s->debugContext,(DebugEvent){kind,s->cycle+1,ant->id,ant->team,line,a,b,value,extra});
}
static inline void antEngine_debug(Sim *s,DebugSink sink,void *context) {
  s->debug=sink; s->debugContext=context;
  if(sink) {
    int i=0;
    while(i<s->nants) {
      Ant *a=s->ants[i++];
      sink(context,(DebugEvent){antEngine_DEBUG_BIRTH,s->cycle,a->id,a->team,0,a->tile,(int)(a->cls-s->colony[a->team]->classes),a->energy,0});
    }
  }
}
static inline void i_antEngine_queuePush(Queue *q, Event e) { q->items[(q->head + q->len++) % q->cap] = e; }
static inline void i_antEngine_queuePop(Queue *q) { q->head = (q->head + 1) % q->cap; q->len--; }

static inline Ant *i_antEngine_addAnt(Sim *s, int team, int classIndex, int tile, int birth) {
  if (tile < 0 || s->w.blocked[tile] || s->w.occupied[tile] != -1 || s->live >= s->cap) return NULL;
  const Class *k = &s->colony[team]->classes[classIndex];
  int in = (int)s->c.inboxCapacity;
  Ant *a = pool_alloc(s->pool);
  if (!a) { s->failed=1; return NULL; }
  memset(a,0,sizeof *a+(size_t)in*sizeof(Event)+(size_t)k->memory*sizeof(double));
  a->inbox.items = (Event *)(a + 1); a->inbox.cap = in;
  a->mem = (double *)(a->inbox.items + in);
  a->id = s->nextId++; a->team = team; a->cls = k; a->energy = k->size; a->tile = tile; a->birth = birth; a->alive = 1;
  a->slot = s->freeSlots[--s->nfree];
  s->slots[a->slot] = a;
  s->ants[s->nants++] = a;
  s->live++;
  s->w.occupied[tile] = a->slot;
  TeamStats *stats=&s->teamStats[team];
  stats->births[classIndex]++; stats->population++;
  if(stats->population>stats->peak) stats->peak=stats->population;
  i_antEngine_debug(s,antEngine_DEBUG_BIRTH,a,0,tile,classIndex,a->energy,0);
  return a;
}

/* ---- VM evaluation: reads only; produces a delta in *p ---- */
typedef struct { const Sim *s; const Ant *a; Pending *p; int x, y; } Vm;

static inline double i_antEngine_get(Vm *v, const Operand *o);
static inline int i_antEngine_address(Vm *v, const Operand *o) {
  Operand inner = {.kind=o->akind,.index=o->index,.value=o->value};
  double i = i_antEngine_get(v, &inner);
  if (v->p->fault) return 0;
  if (i != floor(i) || i < 0 || i >= v->a->cls->memory) { v->p->fault = "Memory address out of bounds"; return 0; }
  return (int)i;
}
static inline double i_antEngine_get(Vm *v, const Operand *o) {
  const World *w = &v->s->w;
  switch (o->kind) {
    case antAsm_V_IMM: return o->value;
    case antAsm_V_REG: return v->a->reg[o->index];
    case antAsm_V_ENERGY: return v->a->energy;
    case antAsm_V_POSX: return v->x;
    case antAsm_V_POSY: return v->y;
    case antAsm_V_TILEENERGY: return w->energy[v->a->tile];
    case antAsm_V_MEM: { int i = i_antEngine_address(v, o); return v->p->fault ? 0 : v->a->mem[i]; }
    default: break;
  }
  Operand xo={.kind=o->akind,.akind=o->mkind,.index=o->index,.value=o->value};
  Operand yo={.kind=o->ykind,.akind=o->yakind,.index=o->yindex,.value=o->yvalue};
  double dx=i_antEngine_get(v,&xo),dy=i_antEngine_get(v,&yo);
  if(v->p->fault) return 0;
  if(dx!=floor(dx) || dy!=floor(dy) || fabs(dx)>v->a->cls->radius || fabs(dy)>v->a->cls->radius) {
    v->p->fault="Tile offset out of sensing radius"; return 0;
  }
  int i=antWorld_index(w,v->x+(int)dx,v->y+(int)dy);
  int team=i<0 || w->occupied[i]<0 ? -1 : v->s->slots[w->occupied[i]]->team;
  return antSense_value(antSense_tile(w,i,v->a->team,team,v->s->cycle),o->kind);
}
static inline void i_antEngine_writeTo(Vm *v, const Operand *dst, double value) {
  Pending *p = v->p;
  if (p->fault) return;
  if (!isfinite(value)) { p->fault = "Nonfinite numerical result"; return; }
  int mem = dst->kind == antAsm_V_MEM, index = mem ? i_antEngine_address(v, dst) : dst->index;
  if (p->fault) return;
  {
    int i = 0;
    while (i < p->nw) {
      if (p->w[i].mem == mem && p->w[i].index == index) { p->fault = "Output destinations must be distinct"; return; }
      i++;
    }
  }
  p->w[p->nw].mem = (uint8_t)mem; p->w[p->nw].index = index; p->w[p->nw++].v = value;
}
static inline int i_antEngine_getStep(Vm *v, const Operand *o) {
  double d = i_antEngine_get(v, o);
  if (v->p->fault) return 0;
  if (d != floor(d) || fabs(d)>1) { v->p->fault = "Invalid physical offset"; return 0; }
  return (int)d;
}
/* Math.min / Math.max / Math.hypot exactly as V8 does them (signed zeros matter). */
static inline double i_antEngine_jsMax(double a, double b) { return a > b ? a : b > a ? b : signbit(a) ? b : a; }
static inline double i_antEngine_jsMin(double a, double b) { return a < b ? a : b < a ? b : signbit(a) ? a : b; }
static inline double i_antEngine_jsHypot(double a, double b) {
  double x[2] = { fabs(a), fabs(b) }, max = x[0] > x[1] ? x[0] : x[1], sum = 0, comp = 0;
  if (isinf(max)) return INFINITY;
  if (max == 0) return 0;
  {
    int i = 0;
    while (i < 2) {
      double n = x[i] / max, summand = n * n - comp, pre = sum + summand;
      comp = (pre - sum) - summand;
      sum = pre;
      i++;
    }
  }
  return sqrt(sum) * max;
}
static inline int i_antEngine_compare(int cmp,double a,double b) {
  switch(cmp) {
    case antAsm_C_EQ: return a==b;
    case antAsm_C_NE: return a!=b;
    case antAsm_C_LT: return a<b;
    case antAsm_C_LE: return a<=b;
    case antAsm_C_GT: return a>b;
    case antAsm_C_GE: return a>=b;
    default: return a!=0;
  }
}
static inline int i_antEngine_condition(Vm *v,const Instr *in) {
  double a=i_antEngine_get(v,&in->a[0]),b=0;
  if(in->cmp!=antAsm_C_TRUTH) b=i_antEngine_get(v,&in->a[1]);
  return !v->p->fault && i_antEngine_compare(in->cmp,a,b);
}
static inline void i_antEngine_query(Vm *v,const Instr *in) {
  const Sim *s=v->s;
  double r=i_antEngine_get(v,&in->a[0]),rhs=0;
  if(in->filter && in->cmp!=antAsm_C_TRUTH) rhs=i_antEngine_get(v,&in->a[1]);
  if(v->p->fault) return;
  if(r!=floor(r) || r<0 || r>v->a->cls->radius) { v->p->fault="Query radius out of bounds"; return; }
  int x=-(int)r,y=x,found=0,bestX=0,bestY=0,find=in->op==antConfig_OP_FIND;
  double best=antConfig_EMPTY;
  while(y<=(int)r && !(find && found)) {
    int tile=antWorld_index(&s->w,v->x+x,v->y+y);
    if((x || y) && tile>=0) {
      int team=s->w.occupied[tile]<0?-1:s->slots[s->w.occupied[tile]]->team;
      TileSense t=antSense_tile(&s->w,tile,v->a->team,team,s->cycle);
      if(!in->filter || i_antEngine_compare(in->cmp,antSense_value(t,in->filter),rhs)) {
        double value=antSense_value(t,in->field);
        if(!found || (in->op==antConfig_OP_ARGMAX?value>best:value<best)) {
          best=value; bestX=x; bestY=y; found=1;
        }
      }
    }
    if(++x>(int)r) { x=-(int)r; y++; }
  }
  i_antEngine_writeTo(v,&in->a[2],bestX);
  i_antEngine_writeTo(v,&in->a[3],bestY);
  if(!find) i_antEngine_writeTo(v,&in->a[4],best);
}
#define A(i) i_antEngine_get(&v, &in->a[i])
#define OUT(i, val) i_antEngine_writeTo(&v, &in->a[i], val)
static inline void i_antEngine_evaluate(const Sim *s, const Ant *ant, Pending *p) {
  const Instr *in = &ant->cls->code[ant->ip];
  const Config *c = &s->c;
  Vm v = { s, ant, p, ant->tile % s->w.width, ant->tile / s->w.width };
  p->fault = NULL; p->nw = 0; p->popInbox = 0; p->act = -1; p->resultDest=-1;
  double ttl = 0, fee;
  int validTtl = 1;
  const char *ttlFault = NULL;
  if (in->op == antConfig_OP_MARK) {
    ttl = A(1);
    ttlFault = p->fault; p->fault = NULL;
    validTtl = !ttlFault && ttl == floor(ttl) && ttl >= 1 && ttl <= c->maxTtl;
  }
  fee = in->op == antConfig_OP_MOVE ? antConfig_moveCost(ant->cls->size, c) : c->costs[in->op];
  if (in->op == antConfig_OP_MARK && validTtl) fee += ceil(ttl * c->costPerCycle);
  if (ant->energy < fee) { p->fee = ant->energy; p->affordable = 0; p->ip = ant->ip; return; }
  p->fee = fee; p->affordable = 1; p->ip = (ant->ip + 1) % ant->cls->ncode;
  int action = 0, dx=0, dy=0, tx=0, ty=0;
  double value = 0;
  switch (in->op) {
    case antConfig_OP_ADD: OUT(2, A(0) + A(1)); break;
    case antConfig_OP_SUB: OUT(2, A(0) - A(1)); break;
    case antConfig_OP_MUL: OUT(2, A(0) * A(1)); break;
    case antConfig_OP_DIV: OUT(2, A(0) / A(1)); break;
    case antConfig_OP_MOD: OUT(2, fmod(A(0), A(1))); break;
    case antConfig_OP_ATAN2: { double y = A(0), x = A(1); OUT(2, atan2(y, x)); break; }
    case antConfig_OP_SET: { int result=i_antEngine_condition(&v,in); OUT(2,result); break; }
    case antConfig_OP_AND: case antConfig_OP_OR: {
      double a=A(0), b=A(1);
      OUT(2,in->op==antConfig_OP_AND?(a!=0 && b!=0):(a!=0 || b!=0)); break;
    }
    case antConfig_OP_FLOOR: OUT(1, floor(A(0))); break;
    case antConfig_OP_CEIL: OUT(1, ceil(A(0))); break;
    case antConfig_OP_ABS: OUT(1, fabs(A(0))); break;
    case antConfig_OP_SQRT: OUT(1, sqrt(A(0))); break;
    case antConfig_OP_SIN: OUT(1, sin(A(0))); break;
    case antConfig_OP_COS: OUT(1, cos(A(0))); break;
    case antConfig_OP_DIST: OUT(4, i_antEngine_jsHypot(A(0) - A(2), A(1) - A(3))); break;
    case antConfig_OP_SCALE: { double k = A(2); OUT(3, A(0) * k); OUT(4, A(1) * k); break; }
    case antConfig_OP_INNER: OUT(4, A(0) * A(2) + A(1) * A(3)); break;
    case antConfig_OP_VECSUM: OUT(4, A(0) + A(2)); OUT(5, A(1) + A(3)); break;
    case antConfig_OP_VECSUB: OUT(4, A(0) - A(2)); OUT(5, A(1) - A(3)); break;
    case antConfig_OP_DIRTO: {
      double x1 = A(0), y1 = A(1), x2 = A(2), y2 = A(3);
      OUT(4, (x2 > x1) - (x2 < x1)); OUT(5, (y2 > y1) - (y2 < y1)); break;
    }
    case antConfig_OP_CLAMP: {
      double x = A(0), lo = A(1), hi = A(2);
      if (!p->fault && lo > hi) p->fault = "Clamp lower bound exceeds upper bound";
      OUT(3, i_antEngine_jsMin(hi, i_antEngine_jsMax(lo, x))); break;
    }
    case antConfig_OP_COLINEAR: {
      double tol = A(4);
      if (!p->fault && (!isfinite(tol) || tol < 0)) p->fault = "Colinearity tolerance must be finite and nonnegative";
      double cross = A(0) * A(3) - A(1) * A(2);
      if (!p->fault && !isfinite(cross)) p->fault = "Nonfinite numerical result";
      OUT(5, fabs(cross) <= tol); break;
    }
    case antConfig_OP_MOV: OUT(1, A(0)); break;
    case antConfig_OP_GOTO: if ((!in->nargs || i_antEngine_condition(&v,in)) && !p->fault) p->ip = in->target; break;
    case antConfig_OP_ARGMAX: case antConfig_OP_ARGMIN: case antConfig_OP_FIND: i_antEngine_query(&v,in); break;
    case antConfig_OP_OBSTACLECOUNT: case antConfig_OP_FRIENDCOUNT: case antConfig_OP_ENEMYCOUNT:
    case antConfig_OP_TOTALENERGY: case antConfig_OP_TOTALMARKS: case antConfig_OP_STRONGESTMARK: case antConfig_OP_WEAKESTMARK: {
      int r=ant->cls->radius, x=-r, y=-r, bestX=0,bestY=0;
      double sum=0,bestTtl=0,bestMark=antConfig_EMPTY;
      while(y<=r) {
        int tile=antWorld_index(&s->w,v.x+x,v.y+y);
        int team=tile<0 || s->w.occupied[tile]<0?-1:s->slots[s->w.occupied[tile]]->team;
        TileSense t=antSense_tile(&s->w,tile,ant->team,team,s->cycle);
        if(in->op==antConfig_OP_TOTALENERGY) sum+=t.food;
        else if(in->op==antConfig_OP_TOTALMARKS) sum+=t.ttl>0;
        else if(in->op==antConfig_OP_STRONGESTMARK || in->op==antConfig_OP_WEAKESTMARK) {
          if(t.ttl>0 && (!bestTtl || (in->op==antConfig_OP_STRONGESTMARK?t.ttl>bestTtl:t.ttl<bestTtl))) {
            bestX=x; bestY=y; bestTtl=t.ttl; bestMark=t.mark;
          }
        } else if(x || y) {
          sum+=in->op==antConfig_OP_OBSTACLECOUNT?t.tag>=3:in->op==antConfig_OP_FRIENDCOUNT?t.tag==1:t.tag==2;
        }
        if(++x>r) { x=-r; y++; }
      }
      if(in->op==antConfig_OP_STRONGESTMARK || in->op==antConfig_OP_WEAKESTMARK) { OUT(0,bestX); OUT(1,bestY); OUT(2,bestMark); }
      else OUT(0,sum);
      break;
    }
    case antConfig_OP_RECV: {
      const Queue *q = &ant->inbox;
      Event e = { { -1, -1, antConfig_EMPTY } };
      if (q->len) e = q->items[q->head];
      {
        int i = 0;
        while (i < in->nargs) {
          OUT(i, e.v[i]);
          i++;
        }
      }
      p->popInbox = q->len > 0;
      break;
    }
    case antConfig_OP_READ: {
      int here = ant->tile;
      OUT(0, s->w.marks[here]);
      if (in->nargs == 2) OUT(1, fmax(0, s->w.expiry[here] - s->cycle));
      break;
    }
    case antConfig_OP_RAND: case antConfig_OP_RANDDIR: {
      double bound = in->op==antConfig_OP_RANDDIR?8:A(0);
      if (!p->fault && (bound != floor(bound) || bound <= 0 || bound > antConfig_MAXSAFE)) p->fault = "rand bound must be a positive safe integer";
      if (p->fault) break;
      char text[48];
      snprintf(text, sizeof text, "%d|%d", s->cycle, ant->id);
      Rng r = { antConfig_hash(s->seedHash, text) };
      double valueRand=floor(antConfig_random(&r)*bound);
      if(in->op==antConfig_OP_RANDDIR) {
        int index=(int)valueRand; if(index>=4) index++;
        OUT(0,index%3-1); OUT(1,index/3-1);
      } else OUT(1,valueRand);
      break;
    }
    case antConfig_OP_ATTACK: dx=i_antEngine_getStep(&v,&in->a[0]); dy=i_antEngine_getStep(&v,&in->a[1]); action = 1; break;
    case antConfig_OP_HARVEST: action = 1; break;
    case antConfig_OP_MARK:
      if (ttlFault) p->fault = ttlFault;
      else if (!validTtl) p->fault = "Mark duration out of range";
      else { value = A(0); action = 1; }
      break;
    case antConfig_OP_BUILD: dx=i_antEngine_getStep(&v,&in->a[0]); dy=i_antEngine_getStep(&v,&in->a[1]); tx=i_antEngine_getStep(&v,&in->a[2]); ty=i_antEngine_getStep(&v,&in->a[3]); action = 1; break;
    case antConfig_OP_SEND:
      value = A(0);
      if (!p->fault && value == antConfig_EMPTY) p->fault = "EMPTY is reserved for the empty inbox";
      action = 1; break;
    case antConfig_OP_DEPOSIT:
      value = A(2);
      if (!p->fault && (value != floor(value) || value < 0 || value > antConfig_MAXSAFE)) p->fault = "Deposit amount must be a nonnegative safe integer";
      dx=i_antEngine_getStep(&v,&in->a[0]); dy=i_antEngine_getStep(&v,&in->a[1]); action = 1; break;
    case antConfig_OP_MOVE: case antConfig_OP_SPAWN:
      dx=i_antEngine_getStep(&v,&in->a[0]); dy=i_antEngine_getStep(&v,&in->a[1]);
      if(in->nargs==3) {
        p->resultMem=in->a[2].kind==antAsm_V_MEM;
        p->resultDest=p->resultMem?i_antEngine_address(&v,&in->a[2]):in->a[2].index;
      }
      action=1; break;
    default: break;
  }
  if (p->fault) { p->nw = 0; p->popInbox = 0; return; }
  if (action) {
    p->act = in->op; p->toX=v.x+tx; p->toY=v.y+ty; p->value = value; p->ttl = ttl; p->classIndex = in->target;
    p->x = v.x + dx; p->y = v.y + dy;
  }
}
#undef A
#undef OUT

static inline void i_antEngine_setEnergy(Sim *s,Ant *a,double value) {
  if(a->energy>0 && value==0) i_antEngine_debug(s,antEngine_DEBUG_COMA,a,0,0,0,0,0);
  if(a->energy==0 && value>0) i_antEngine_debug(s,antEngine_DEBUG_REVIVE,a,0,0,0,value,0);
  a->energy=value;
  if(value==0) a->ip=0;
}

static inline void i_antEngine_unmark(Sim *s) {
  {
    int k = 0;
    while (k < s->nmarked) {
      int i = s->marked[k];
      if (s->w.expiry[i] <= s->cycle) {
        s->w.marks[i] = antConfig_EMPTY; s->w.expiry[i] = 0; s->isMarked[i] = 0;
        s->marked[k] = s->marked[--s->nmarked];
      } else k++;
    }
  }
}

/* Contest priority: smaller, then younger, then lower id. */
static inline int i_antEngine_byPriority(const void *x, const void *y) {
  const Ant *a = (*(Pending *const *)x)->ant, *b = (*(Pending *const *)y)->ant;
  if (a->cls->size != b->cls->size) return a->cls->size - b->cls->size;
  if (a->birth != b->birth) return b->birth - a->birth;
  return a->id - b->id;
}
static inline int i_antEngine_byBuildPriority(const void *x, const void *y) {
  const Ant *a = (*(Pending *const *)x)->ant, *b = (*(Pending *const *)y)->ant;
  if (a->cls->size != b->cls->size) return b->cls->size - a->cls->size;
  if (a->birth != b->birth) return b->birth - a->birth;
  return a->id - b->id;
}

static inline void i_antEngine_commitBuilds(Sim *s, int n) {
  int m = 0;
  World *w = &s->w;
  {
    int i = 0;
    while (i < n) {
      Pending *p = &s->pending[i];
      if(p->act==antConfig_OP_BUILD) {
      s->m.buildAttempts++; s->teamStats[p->ant->team].metrics.buildAttempts++;
      int from = antWorld_index(w, p->x, p->y), to = antWorld_index(w,p->toX,p->toY);
      if (!(p->ant->cls->size < s->c.buildMinSize || from == p->ant->tile || to == p->ant->tile || from < 0 || to < 0 || from == to
          || w->blocked[from] != 2 || w->blocked[to] || w->occupied[to] != -1)) s->order[m++] = p;
      }
      i++;
    }
  }
  if (!m) return;
  qsort(s->order, (size_t)m, sizeof *s->order, i_antEngine_byBuildPriority);
  uint8_t taken[96 * 96] = {0}; /* bit 1: source used, bit 2: destination used */
  {
    int i = 0;
    while (i < m) {
      Pending *p = s->order[i];
      int from = antWorld_index(w, p->x, p->y), to = antWorld_index(w,p->toX,p->toY);
      if(!((taken[from] & 1) || (taken[to] & 2))) {
      taken[from] |= 1; taken[to] |= 2;
      w->blocked[from] = 0; w->blocked[to] = 2; s->m.builds++; s->teamStats[p->ant->team].metrics.builds++;
      i_antEngine_debug(s,antEngine_DEBUG_SAND,p->ant,0,from,to,0,0);
      }
      i++;
    }
  }
}

static inline void i_antEngine_transfer(Sim *s,Ant *from, Ant *to, double n) {
  if (n <= 0) return;
  i_antEngine_setEnergy(s,from, from->energy - n); i_antEngine_setEnergy(s,to, to->energy + n);
}

/* Result addresses are resolved against the start-of-cycle state.
   Report the actual outcome only for an affordable, valid, surviving action. */
static inline void i_antEngine_actionResult(const Pending *p, double value) {
  if(p->resultDest>=0) {
    if(p->resultMem) p->ant->mem[p->resultDest]=value;
    else p->ant->reg[p->resultDest]=value;
  }
}
static inline void i_antEngine_commitAction(Sim *s, const Pending *p) {
  World *w = &s->w;
  Ant *a = p->ant;
  if(p->act==antConfig_OP_SPAWN || p->act==antConfig_OP_MOVE) i_antEngine_actionResult(p,0);
  int i = antWorld_index(w, p->x, p->y);
  if(p->act==antConfig_OP_MOVE) i_antEngine_debug(s,antEngine_DEBUG_MOVE,a,0,a->tile,i,
      i>=0 && !w->blocked[i] && w->occupied[i]<0 && i!=a->tile,0);
  if (i < 0 || w->blocked[i]) return;
  Ant *target = w->occupied[i] < 0 ? NULL : s->slots[w->occupied[i]];
  double size = a->cls->size, amount;
  switch (p->act) {
    case antConfig_OP_MOVE:
      if (i == a->tile || target) return;
      w->occupied[a->tile] = -1; w->occupied[i] = a->slot; a->tile = i; s->m.moves++; s->teamStats[a->team].metrics.moves++;
      i_antEngine_actionResult(p,1);
      break;
    case antConfig_OP_HARVEST:
      amount = fmin(fmin(floor(s->c.harvest * size), w->energy[i]), size - a->energy);
      w->energy[i] -= amount; i_antEngine_setEnergy(s,a, a->energy + amount); s->m.harvested += amount; s->teamStats[a->team].metrics.harvested+=amount;
      i_antEngine_debug(s,antEngine_DEBUG_HARVEST,a,0,i,0,amount,0);
      break;
    case antConfig_OP_DEPOSIT: {
      double budget = fmin(fmin(p->value, floor(s->c.deposit * size)), a->energy);
      if (target && target != a) {
        amount = fmin(budget, target->cls->size - target->energy);
        i_antEngine_transfer(s,a, target, amount);
      } else {
        amount = fmin(budget, antConfig_MAXSAFE - w->energy[i]);
        i_antEngine_setEnergy(s,a, a->energy - amount); w->energy[i] += amount;
      }
      s->m.transferred += amount; s->teamStats[a->team].metrics.transferred+=amount;
      i_antEngine_debug(s,antEngine_DEBUG_DEPOSIT,a,0,target && target!=a?target->id:0,i,amount,0);
      break;
    }
    case antConfig_OP_ATTACK:
      if (!target || target == a) return;
      if (target->energy == 0) {
        target->alive = 0; w->occupied[target->tile] = -1; s->live--; s->m.kills++; s->teamStats[a->team].metrics.kills++;
        s->teamStats[target->team].deaths++; s->teamStats[target->team].population--;
        i_antEngine_debug(s,antEngine_DEBUG_DEATH,target,0,a->id,target->tile,0,0);
        return;
      }
      amount = fmin(fmin(floor(s->c.attack * size), target->energy), size - a->energy);
      i_antEngine_transfer(s,target, a, amount); s->m.stolen += amount; s->teamStats[a->team].metrics.stolen+=amount;
      i_antEngine_debug(s,antEngine_DEBUG_STEAL,a,0,target->id,i,amount,0);
      break;
    case antConfig_OP_SPAWN: {
      if (target || i == a->tile || s->live >= s->c.maxAnts) return;
      double extra = antAsm_constructionCost(&s->colony[a->team]->classes[p->classIndex], &s->c);
      if (a->energy < extra) return;
      Ant *child = i_antEngine_addAnt(s, a->team, p->classIndex, i, s->cycle + 1);
      if (child) {
        i_antEngine_actionResult(p,1);
        i_antEngine_setEnergy(s,a, a->energy - extra);
        s->m.spawns++; s->m.spawnOverhead += extra - child->cls->size;
        s->teamStats[a->team].metrics.spawns++; s->teamStats[a->team].metrics.spawnOverhead+=extra-child->cls->size;
        i_antEngine_debug(s,antEngine_DEBUG_BIRTH,a,0,child->id,-1,extra-child->cls->size,extra);
      }
      break;
    }
    case antConfig_OP_SEND:
      s->casts[s->ncasts++] = (Broadcast){ a->id, p->x, p->y, p->value };
      i_antEngine_debug(s,antEngine_DEBUG_SEND,a,0,i,0,p->value,0);
      break;
    case antConfig_OP_MARK:
      w->marks[i] = p->value;
      i_antEngine_debug(s,antEngine_DEBUG_MARK,a,0,i,0,p->value,p->ttl);
      if (p->value == antConfig_EMPTY) w->expiry[i] = 0; /* unmark() drops it from the list */
      else {
        w->expiry[i] = s->cycle + 1 + p->ttl;
        if (!s->isMarked[i]) { s->isMarked[i] = 1; s->marked[s->nmarked++] = i; }
      }
      break;
    default: break;
  }
}

/* Deliver broadcasts to receivers within their own radius after movement. */
static inline void i_antEngine_flushMessages(Sim *s) {
  if (!s->ncasts) return;
  {
    int k = 0;
    while (k < s->nants) {
      Ant *a = s->ants[k];
      int range = a->cls->radius;
      if(a->alive && range && a->birth<=s->cycle) {
      int x = a->tile % s->w.width, y = a->tile / s->w.width;
      {
        int i = 0;
        while (i < s->ncasts) {
          const Broadcast *e = &s->casts[i];
          if(e->id!=a->id && abs(e->x-x)<=range && abs(e->y-y)<=range) {
          if (a->inbox.len < a->inbox.cap) {
            i_antEngine_queuePush(&a->inbox, (Event){ { e->x, e->y, e->value } });
            i_antEngine_debug(s,antEngine_DEBUG_RECV,a,0,e->id,0,e->value,0);
          } else i_antEngine_debug(s,antEngine_DEBUG_DROP,a,0,e->id,0,e->value,0);
          }
          i++;
        }
      }
      }
      k++;
    }
  }
}

static inline void i_antEngine_finishIfNeeded(Sim *s) {
  double e[2] = {0, 0};
  {
    int k = 0;
    while (k < s->nants) {
      e[s->ants[k]->team] += s->ants[k]->energy;
      k++;
    }
  }
  if(s->solo) {
    if(s->faults || !e[0]) { s->over=1; s->winner=-1; s->victory="failed"; }
    else if(s->cycle>=s->c.maxCycles) {
      double remaining=0; int i=0;
      while(i<s->w.n) remaining+=s->w.energy[i++];
      s->over=1; s->winner=remaining*2<=s->initialGround?0:-1;
      s->victory=s->winner==0?"depletion":"failed";
    }
    return;
  }
  if (!e[0] && !e[1]) { s->over = 1; s->winner = -1; s->victory = "draw"; }
  else if (!e[1] || !e[0]) { s->over = 1; s->winner = e[1] ? 1 : 0; s->victory = "military"; }
  else if (s->cycle >= s->c.maxCycles) {
    s->over = 1;
    s->winner = e[0] == e[1] ? -1 : e[0] > e[1] ? 0 : 1;
    s->victory = s->winner < 0 ? "draw" : "resource";
  }
}

static inline int antEngine_tick(Sim *s) {
  if (s->over || s->failed) return 0;
  s->ncasts = 0;
  i_antEngine_unmark(s);
  int n = 0, hasBuild=0;
  {
    int k = 0;
    while (k < s->nants) {
      Ant *a = s->ants[k];
      if(a->energy>0) {
      s->pending[n].ant = a;
      i_antEngine_evaluate(s, a, &s->pending[n]);
      hasBuild |= s->pending[n++].act==antConfig_OP_BUILD;
      }
      k++;
    }
  }
  {
    int i = 0;
    while (i < n) {
      Pending *p = &s->pending[i];
      Ant *a = p->ant;
      const Instr *instruction=&a->cls->code[a->ip];
      TeamStats *stats=&s->teamStats[a->team];
      stats->opCounts[instruction->op]++; stats->opFees[instruction->op]+=p->fee;
      stats->metrics.fees+=p->fee;
      i_antEngine_debug(s,antEngine_DEBUG_EXEC,a,instruction->line,instruction->op,
          p->fault?2:p->affordable?0:1,p->fee,0);
      if (p->fault) {
        stats->faults++;
        if (!s->faults++)
          snprintf(s->firstFault, sizeof s->firstFault, "cycle %d, %s #%d %s:%d %s", s->cycle,
                   s->colony[a->team]->name, a->id, a->cls->name, a->cls->code[a->ip].line, p->fault);
      }
      if (p->affordable) {
        {
          int k = 0;
          while (k < p->nw) {
            if (p->w[k].mem) a->mem[p->w[k].index] = p->w[k].v; else a->reg[p->w[k].index] = p->w[k].v;
            k++;
          }
        }
        if (p->popInbox) {
          i_antEngine_debug(s,antEngine_DEBUG_RECV,a,instruction->line,-1,0,a->inbox.items[a->inbox.head].v[2],0);
          i_antEngine_queuePop(&a->inbox);
        }
        a->ip = p->ip;
      } else p->act = -1;
      s->m.fees += p->fee;
      
      i_antEngine_setEnergy(s,a, a->energy - p->fee);
      i++;
    }
  }
  if(hasBuild) i_antEngine_commitBuilds(s, n);
  int m = 0;
  {
    int i = 0;
    while (i < n) {
      if (s->pending[i].act >= 0 && s->pending[i].act != antConfig_OP_BUILD) s->order[m++] = &s->pending[i];
      i++;
    }
  }
  if (m > 1) qsort(s->order, (size_t)m, sizeof *s->order, i_antEngine_byPriority);
  {
    int i = 0;
    while (i < m) {
      if (s->order[i]->ant->alive) i_antEngine_commitAction(s, s->order[i]);
      i++;
    }
  }
  i_antEngine_flushMessages(s);
  int out = 0;
  {
    int k = 0;
    while (k < s->nants) {
      Ant *a = s->ants[k];
      if (a->alive) { s->ants[out++] = a; i_antEngine_debug(s,antEngine_DEBUG_VISIT,a,0,a->tile,0,1,0); }
      else { s->freeSlots[s->nfree++] = a->slot; pool_free(s->pool,a); }
      k++;
    }
  }
  s->nants = out;
  s->cycle++;
  i_antEngine_unmark(s);
  i_antEngine_finishIfNeeded(s);
  return 1;
}

static inline double i_antEngine_ground(const Sim *s) {
  double e = 0;
  {
    int i = 0;
    while (i < s->w.n) {
      e += s->w.energy[i];
      i++;
    }
  }
  return e;
}

static inline void antEngine_free(Sim *s);
static inline void *i_antEngine_alloc(Sim *s,size_t n) {
  return s->allocator.alloc(s->allocator.heap,n,__func__);
}

/* Takes ownership of an initialized world, including on allocation failure. */
static inline Sim *antEngine_new(IAllocator allocator,const Colony *a,const Colony *b,
    const Config *cfg,World world,const char *seed,char *err,size_t errsz) {
  if(antAsm_constructionCost(&a->classes[a->queen],cfg)>antConfig_QUEENBUDGET ||
      (b && antAsm_constructionCost(&b->classes[b->queen],cfg)>antConfig_QUEENBUDGET)) {
    antWorld_free(&world); snprintf(err,errsz,"starting class exceeds construction budget"); return NULL;
  }
  Sim *s=allocator.alloc(allocator.heap,sizeof *s,__func__);
  if(!s) { antWorld_free(&world); snprintf(err,errsz,"out of memory"); return NULL; }
  memset(s,0,sizeof *s);
  s->allocator=allocator; s->w=world;
  s->c=*cfg; s->colony[0]=a; s->colony[1]=b; s->solo=b==NULL;
  s->nextId=1; s->winner=-1; s->victory="draw";
  s->cap=(int)cfg->maxAnts;
  int room=2*s->cap,mem=0,team=0;
  while(team<(s->solo?1:2)) {
    int k=0;
    while(k<s->colony[team]->nclasses) {
      int n=s->colony[team]->classes[k++].memory;
      if(n>mem) mem=n;
    }
    team++;
  }
  s->chunkSize=sizeof(Ant)+(size_t)cfg->inboxCapacity*sizeof(Event)+(size_t)mem*sizeof(double);
  s->chunkSize=(s->chunkSize+7)/8*8;
  size_t poolSize=sizeof(Pool)+(size_t)room*s->chunkSize;
  s->poolBuffer=i_antEngine_alloc(s,poolSize);
  s->pool=s->poolBuffer;
  s->ants=i_antEngine_alloc(s,(size_t)room*sizeof *s->ants);
  s->slots=i_antEngine_alloc(s,(size_t)room*sizeof *s->slots);
  s->freeSlots=i_antEngine_alloc(s,(size_t)room*sizeof *s->freeSlots);
  s->pending=i_antEngine_alloc(s,(size_t)s->cap*sizeof *s->pending);
  s->order=i_antEngine_alloc(s,(size_t)s->cap*sizeof *s->order);
  s->casts=i_antEngine_alloc(s,(size_t)s->cap*sizeof *s->casts);
  s->marked=i_antEngine_alloc(s,(size_t)s->w.n*sizeof *s->marked);
  s->isMarked=i_antEngine_alloc(s,(size_t)s->w.n);
  if(!s->poolBuffer || pool_new(poolSize,s->chunkSize,s->poolBuffer)!=status_OK ||
      !s->ants || !s->slots || !s->freeSlots || !s->pending || !s->order ||
      !s->casts || !s->marked || !s->isMarked) {
    snprintf(err,errsz,"out of memory"); antEngine_free(s); return NULL;
  }
  memset(s->isMarked,0,(size_t)s->w.n);
  int i=0;
  while(i<room) { s->freeSlots[s->nfree++]=room-1-i; i++; }
  s->seedHash=antConfig_hash(antConfig_hash(antConfig_HASHINIT,seed),"|");
  s->initialGround=i_antEngine_ground(s);
  team=0;
  while(team<(s->solo?1:2)) {
    Ant *q=i_antEngine_addAnt(s,team,s->colony[team]->queen,s->w.queens[team],0);
    if(!q) { snprintf(err,errsz,"invalid queen placement or allocation failure"); antEngine_free(s); return NULL; }
    s->startEnergy+=q->energy;
    team++;
  }
  return s;
}
static inline Sim *antEngine_generate(const Colony *a,const Colony *b,const Config *cfg,MapType map,
    const char *seed,char *err,size_t errsz) {
  World w;
  if(antWorld_generate(&w,cfg,map,seed)) {
    snprintf(err,errsz,"cannot generate a valid map for seed '%s'",seed); return NULL;
  }
  return antEngine_new(stdAlloc_new(),a,b,cfg,w,seed,err,errsz);
}
static inline void antEngine_result(const Sim *s, Result *r) {
  memset(r, 0, sizeof *r);
  r->winner = s->winner; r->cycles = s->cycle; r->victory = s->victory;
  {
    int k = 0;
    while (k < s->nants) {
      const Ant *a = s->ants[k];
      r->count[a->team]++; r->energy[a->team] += a->energy; r->awake[a->team] += a->energy > 0;
      k++;
    }
  }
  r->initialGround = s->initialGround; r->finalGround = i_antEngine_ground(s); r->startEnergy = s->startEnergy;
  r->metrics = s->m; r->faults = s->faults;
  memcpy(r->teams,s->teamStats,sizeof r->teams);
  memcpy(r->firstFault, s->firstFault, sizeof r->firstFault);
}

static inline void antEngine_free(Sim *s) {
  if(!s) return;
  IAllocator a=s->allocator;
  void *items[]={s->poolBuffer,s->ants,s->slots,s->freeSlots,s->pending,s->order,
    s->casts,s->marked,s->isMarked};
  size_t i=0;
  while(i<sizeof items/sizeof *items) { if(items[i]) a.free(a.heap,items[i]); i++; }
  antWorld_free(&s->w);
  a.free(a.heap,s);
}
#endif
