/*
MIT License
Copyright 2025 Artur Iure Vianna Fernandes
See the LICENSE file for more information.
*/
#ifndef ANT_ANTCONFIG_H
#define ANT_ANTCONFIG_H
#include <stddef.h>
#include <stdint.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define antConfig_EMPTY (-2147483648.0)
#define antConfig_MAXSAFE 9007199254740991.0

/* ---- config ---- */
#define antConfig_OPS(X) \
  X(MOV,"mov",0) X(ADD,"add",0) X(SUB,"sub",0) X(MUL,"mul",0) \
  X(DIV,"div",0) X(MOD,"mod",0) X(FLOOR,"floor",0) X(CEIL,"ceil",0) X(ABS,"abs",0) X(SQRT,"sqrt",0) \
  X(SIN,"sin",0) X(COS,"cos",0) X(ATAN2,"atan2",0) X(SETG,"set-g",0) X(SETL,"set-l",0) X(SETGE,"set-ge",0) \
  X(SETLE,"set-le",0) X(SETE,"set-e",0) X(SETNE,"set-ne",0) X(GOTO,"goto",0) X(ENERGY,"energy",0) \
  X(POSITION,"position",0) X(SENSE,"sense",1) X(SEND,"send",1) X(RECV,"recv",1) X(MARK,"mark",1) \
  X(READ,"read",1) X(MOVE,"move",10) X(HARVEST,"harvest",5) X(DEPOSIT,"deposit",5) X(ATTACK,"attack",15) \
  X(SPAWN,"spawn",50) X(RAND,"rand",0) X(BUILD,"build",30) X(DIST,"dist",0) X(SCALE,"scale",0) \
  X(INNER,"inner",0) X(VECSUM,"vecsum",0) X(COLINEAR,"colinear",0) X(DIRTO,"dirto",0) \
  X(VECSUB,"vecsub",0) X(CLAMP,"clamp",0) \
  X(OBSTACLECOUNT,"obstacle-count",0) X(FRIENDCOUNT,"friend-count",0) X(ENEMYCOUNT,"enemy-count",0) \
  X(TOTALENERGY,"total-energy",0) X(TOTALMARKS,"total-marks",0) X(STRONGESTMARK,"strongest-mark",0) X(WEAKESTMARK,"weakest-mark",0)
typedef enum {
#define X(e,n,c) antConfig_OP_##e,
  antConfig_OPS(X)
#undef X
  antConfig_OP_COUNT
} Op;
typedef enum { antConfig_MAP_RICH_CAVE, antConfig_MAP_DESERT, antConfig_MAP_MAZE, antConfig_MAP_COUNT } MapType;


typedef struct {
  double width, height, obstacleScale, resourceScale, obstacleThreshold, resourceThreshold,
         resourceMin, resourceMax, resourceDistance, queenDistance, retries, sandFraction;
  double alpha, memoryCoeff, codeCoeff, eyesightCoeff;
  double harvest, attack, deposit;
  double capacity, inboxCapacity, maxRange;
  double maxCycles, maxAnts, maxSize, maxMemory, maxInstructions, maxClasses;
  double buildMinSize, maxTtl, costPerCycle;
  double referenceSize, minCost, maxCost;
  double costs[antConfig_OP_COUNT];
} Config;

/* "--set key=value" overrides are applied on top of defaults and map presets. */
#define antConfig_MAXOVERRIDES 128
typedef struct { size_t offset; double value; char key[64]; } Override;
typedef struct { Override items[antConfig_MAXOVERRIDES]; int count; } Overrides;
#define antConfig_HASHINIT 2166136261u
typedef struct { uint32_t a; } Rng;
static inline const char *antConfig_opName(int op) {
  const char *const names[antConfig_OP_COUNT] = {
#define X(e,n,c) n,
  antConfig_OPS(X)
#undef X
};
  return names[op];
}
static inline const char *antConfig_mapName(int map) {
  const char *const names[antConfig_MAP_COUNT] = {"rich-cave", "desert", "maze"};
  return names[map];
}

typedef struct { const char *name; size_t offset; double def, lo, hi; int integer; } Field;
#define F(group,key,member,def,lo,hi,i) { group "." key, offsetof(Config, member), def, lo, hi, i }

static inline int antConfig_override(Overrides *o, const char *text, char *err, size_t errsz) {
  const Field fields[] = {
  F("world","width",width,64,8,96,1), F("world","height",height,64,8,96,1),
  F("world","obstacleScale",obstacleScale,5.5,.25,100,0), F("world","resourceScale",resourceScale,4,.25,100,0),
  F("world","obstacleThreshold",obstacleThreshold,.18,-.8,.8,0), F("world","resourceThreshold",resourceThreshold,-.02,-.8,.8,0),
  F("world","resourceMin",resourceMin,120,1,1000000,1), F("world","resourceMax",resourceMax,1400,1,1000000,1),
  F("world","resourceDistance",resourceDistance,4,0,96,1), F("world","queenDistance",queenDistance,10,1,9215,1),
  F("world","retries",retries,24,1,64,1), F("world","sandFraction",sandFraction,.18,0,1,0),
  F("spawn","alpha",alpha,1,1,1000,0), F("spawn","memoryCoeff",memoryCoeff,.03,.000001,1000,0),
  F("spawn","codeCoeff",codeCoeff,.005,.000001,1000,0), F("spawn","eyesightCoeff",eyesightCoeff,20,.000001,1000,0),
  F("transfer","harvest",harvest,.30,0,10,0), F("transfer","attack",attack,.65,0,10,0), F("transfer","deposit",deposit,.70,0,10,0),
  F("sensing","capacity",capacity,64,1,1024,1), F("sensing","inboxCapacity",inboxCapacity,16,1,1024,1),
  F("sensing","maxRange",maxRange,8,0,32,1),
  F("limits","maxCycles",maxCycles,32000,1,1000000,1), F("limits","maxAnts",maxAnts,256,2,2048,1),
  F("limits","maxSize",maxSize,20000,1,10000000,1), F("limits","maxMemory",maxMemory,1024,0,8192,1),
  F("limits","maxInstructions",maxInstructions,512,1,4096,1), F("limits","maxClasses",maxClasses,24,1,64,1),
  F("build","minSize",buildMinSize,2200,1,10000000,1),
  F("marking","maxTtl",maxTtl,1200,1,1000000,1), F("marking","costPerCycle",costPerCycle,.04,.000001,1000,0),
  F("movement","referenceSize",referenceSize,8000,1,10000000,1),
  F("movement","minCost",minCost,2,0,10000000,1), F("movement","maxCost",maxCost,20,0,10000000,1),
};
  const char *eq = strchr(text, '=');
  char key[64], *end;
  if (!eq || eq - text >= (long)sizeof key) { snprintf(err, errsz, "expected key=value: %s", text); return -1; }
  memcpy(key, text, (size_t)(eq - text)); key[eq - text] = 0;
  double v = strtod(eq + 1, &end), lo = 0, hi = 10000000;
  int integer = 1;
  size_t offset = 0; int found = 0;
  {
    size_t i = 0;
    while (i < (sizeof fields / sizeof *fields)) {
      if (!strcmp(key, fields[i].name)) {
        offset = fields[i].offset; lo = fields[i].lo; hi = fields[i].hi; integer = fields[i].integer; found = 1;
      }
      i++;
    }
  }
  if (!strncmp(key, "costs.", 6)) {
    int i = 0;
    while (i < antConfig_OP_COUNT) {
      if (!strcmp(key + 6, antConfig_opName(i))) {
        offset = offsetof(Config, costs) + (size_t)i * sizeof(double); found = 1;
      }
      i++;
    }
  }
  if (!found) { snprintf(err, errsz, "unknown setting %s", key); return -1; }
  if (end == eq + 1 || *end || !isfinite(v) || v < lo || v > hi || (integer && v != floor(v))) {
    snprintf(err, errsz, "%s must be %s in [%g, %g]", key, integer ? "an integer" : "a number", lo, hi); return -1;
  }
  if (o->count >= antConfig_MAXOVERRIDES) { snprintf(err, errsz, "too many overrides"); return -1; }
  o->items[o->count].offset = offset;
  memcpy(o->items[o->count].key,key,strlen(key)+1);
  o->items[o->count++].value = v;
  return 0;
}

static inline void antConfig_init(Config *c, MapType map, const Overrides *o) {
  const Field fields[] = {
  F("world","width",width,64,8,96,1), F("world","height",height,64,8,96,1),
  F("world","obstacleScale",obstacleScale,5.5,.25,100,0), F("world","resourceScale",resourceScale,4,.25,100,0),
  F("world","obstacleThreshold",obstacleThreshold,.18,-.8,.8,0), F("world","resourceThreshold",resourceThreshold,-.02,-.8,.8,0),
  F("world","resourceMin",resourceMin,120,1,1000000,1), F("world","resourceMax",resourceMax,1400,1,1000000,1),
  F("world","resourceDistance",resourceDistance,4,0,96,1), F("world","queenDistance",queenDistance,10,1,9215,1),
  F("world","retries",retries,24,1,64,1), F("world","sandFraction",sandFraction,.18,0,1,0),
  F("spawn","alpha",alpha,1,1,1000,0), F("spawn","memoryCoeff",memoryCoeff,.03,.000001,1000,0),
  F("spawn","codeCoeff",codeCoeff,.005,.000001,1000,0), F("spawn","eyesightCoeff",eyesightCoeff,20,.000001,1000,0),
  F("transfer","harvest",harvest,.30,0,10,0), F("transfer","attack",attack,.65,0,10,0), F("transfer","deposit",deposit,.70,0,10,0),
  F("sensing","capacity",capacity,64,1,1024,1), F("sensing","inboxCapacity",inboxCapacity,16,1,1024,1),
  F("sensing","maxRange",maxRange,8,0,32,1),
  F("limits","maxCycles",maxCycles,32000,1,1000000,1), F("limits","maxAnts",maxAnts,256,2,2048,1),
  F("limits","maxSize",maxSize,20000,1,10000000,1), F("limits","maxMemory",maxMemory,1024,0,8192,1),
  F("limits","maxInstructions",maxInstructions,512,1,4096,1), F("limits","maxClasses",maxClasses,24,1,64,1),
  F("build","minSize",buildMinSize,2200,1,10000000,1),
  F("marking","maxTtl",maxTtl,1200,1,1000000,1), F("marking","costPerCycle",costPerCycle,.04,.000001,1000,0),
  F("movement","referenceSize",referenceSize,8000,1,10000000,1),
  F("movement","minCost",minCost,2,0,10000000,1), F("movement","maxCost",maxCost,20,0,10000000,1),
};
  const double costs[antConfig_OP_COUNT] = {
#define X(e,n,cost) cost,
    antConfig_OPS(X)
#undef X
  };
  {
    size_t i = 0;
    while (i < (sizeof fields / sizeof *fields)) {
      *(double *)((char *)c + fields[i].offset) = fields[i].def;
      i++;
    }
  }
  memcpy(c->costs, costs, sizeof costs);
  if (map == antConfig_MAP_DESERT) {
    c->obstacleThreshold = .43; c->resourceThreshold = .33; c->resourceMin = 45; c->resourceMax = 350; c->sandFraction = .65;
  } else if (map == antConfig_MAP_MAZE) {
    c->resourceThreshold = .08; c->resourceMin = 100; c->resourceMax = 850; c->sandFraction = 1;
  }
  {
    int i = 0;
    while (o && i < o->count) {
      *(double *)((char *)c + o->items[i].offset) = o->items[i].value;
      i++;
    }
  }
}

static inline double antConfig_moveCost(int size, const Config *c) {
  if (c->costs[antConfig_OP_MOVE] == 0) return 0;
  double raw = ceil(c->costs[antConfig_OP_MOVE] * size / c->referenceSize);
  if (raw > c->maxCost) raw = c->maxCost;
  return raw < c->minCost ? c->minCost : raw;
}
static inline uint32_t antConfig_hash(uint32_t h, const char *text) {
  /* FNV-1a over UTF-16 code units, like the JavaScript original. */
  const unsigned char *s = (const unsigned char *)text;
  while (*s) {
    uint32_t cp = *s++;
    int extra = cp >= 0xF0 ? 3 : cp >= 0xE0 ? 2 : cp >= 0xC0 ? 1 : 0;
    if (extra) cp &= 0x3F >> extra;
    while (extra-- && (*s & 0xC0) == 0x80) cp = (cp << 6) | (*s++ & 0x3F);
    if (cp > 0xFFFF) {
      cp -= 0x10000;
      h = (h ^ (0xD800 + (cp >> 10))) * 16777619u;
      cp = 0xDC00 + (cp & 0x3FF);
    }
    h = (h ^ cp) * 16777619u;
  }
  return h;
}
static inline double antConfig_random(Rng *r) {
  uint32_t t = r->a += 0x6D2B79F5u;
  t = (t ^ (t >> 15)) * (t | 1u);
  t ^= t + (t ^ (t >> 7)) * (t | 61u);
  return (double)(t ^ (t >> 14)) / 4294967296.0;
}
#endif
