#ifndef ANT_ANTASM_H
#define ANT_ANTASM_H
#include "antConfig.h"
#include "alloc/stdAlloc.h"
#include "alloc/linearAlloc.h"
#include <ctype.h>

typedef enum {
  antAsm_V_IMM, antAsm_V_REG, antAsm_V_MEM, antAsm_V_NENERGY, antAsm_V_NTAGS, antAsm_V_NMARK, antAsm_V_NTTL,
  antAsm_V_NOBSTACLE, antAsm_V_NFRIEND, antAsm_V_NENEMY, antAsm_V_ENERGY, antAsm_V_POSX, antAsm_V_POSY, antAsm_V_TILEENERGY
} Kind;

typedef enum { antAsm_C_TRUTH, antAsm_C_EQ, antAsm_C_NE, antAsm_C_LT, antAsm_C_LE, antAsm_C_GT, antAsm_C_GE } AntComparison;
typedef struct { uint8_t kind, akind, index, mkind, ykind, yakind, yindex; double value, yvalue; } Operand;
typedef struct {
  uint8_t op, nargs, cmp, field, filter;
  int line, target;
  Operand a[6];
  char *ref;
} Instr;
typedef struct {
  char *name, *file, *source;
  int size, memory, radius, ncode;
  Instr *code;
} Class;
typedef struct { const char *file, *source; } SourceFile;
#define antAsm_MAX_TUNABLES 128
typedef struct {
  char name[64];
  double initial, min, max, step;
  int file, line, index, last;
} AntTunable;
typedef struct {
  char *id, *name;
  int nclasses, queen;
  Class *classes;
  IAllocator allocator;
  void *storage;
} Colony;

typedef struct { const char *name; double value; } i_AntSym;
typedef struct { char *op, *rest; int line; } i_AntLine;
typedef struct {
  const char *file;
  char *error;
  size_t errorSize;
  int line, memory, radius;
  i_AntSym *symbols, *labels;
  size_t nsymbols, nlabels, capacity;
  LinearAlloc *arena;
  const Config *cfg; const Colony *colony; const Class *cls;
  i_AntLine *pending;
} i_AntAsm;

static inline int i_antAsm_error(const i_AntAsm *a, const char *message) {
  snprintf(a->error, a->errorSize, "%s:%d: %s", a->file, a->line, message);
  return 0;
}

static inline char *i_antAsm_copy(LinearAlloc *arena, const char *s) {
  size_t n = strlen(s) + 1;
  char *out = linearAlloc_alloc(arena, n);
  if (out) memcpy(out, s, n);
  return out;
}

static inline char *i_antAsm_trim(char *text) {
  char *s = text;
  while (isspace((unsigned char)*s)) s++;
  char *end = s + strlen(s);
  while (end > s && isspace((unsigned char)end[-1])) *--end = 0;
  return s;
}

static inline int i_antAsm_eq(const char *a, const char *b) {
  const char *x = a, *y = b;
  while (*x && *y && tolower((unsigned char)*x) == tolower((unsigned char)*y)) {
    x++; y++;
  }
  return !*x && !*y;
}

static inline size_t i_antAsm_ident(const char *s) {
  if (!isalpha((unsigned char)*s) && *s != '_') return 0;
  size_t n = 1;
  while (isalnum((unsigned char)s[n]) || s[n] == '_' || s[n] == '-') n++;
  return n;
}

static inline int i_antAsm_find(const i_AntSym *syms, size_t n, const char *name) {
  size_t i = 0;
  while (i < n) {
    if (!strcmp(syms[i].name, name)) return (int)i;
    i++;
  }
  return -1;
}
static inline int i_antAsm_register(const char *s) {
  if (tolower((unsigned char)*s) == 'r' && s[1] >= '0' &&
      s[1] <= '7' && !s[2]) return s[1] - '0';
  return -1;
}
static inline int i_antAsm_special(const char *s) {
  if(i_antAsm_eq(s,"energy")) return antAsm_V_ENERGY;
  if(i_antAsm_eq(s,"pos-x")) return antAsm_V_POSX;
  if(i_antAsm_eq(s,"pos-y")) return antAsm_V_POSY;
  if(i_antAsm_eq(s,"tile-energy")) return antAsm_V_TILEENERGY;
  return 0;
}
static inline int i_antAsm_reserved(const char *s) {
  return i_antAsm_special(s) || !strcmp(s,"CAPACITY") || !strcmp(s,"CONSTRUCTION_COST") ||
    !strcmp(s,"SPAWN_COST") || !strncmp(s,"FEE_",4);
}
static inline double antAsm_constructionCost(const Class *k,const Config *c) {
  double r=k->radius,m=k->memory,n=k->ncode;
  return ceil(c->alpha*k->size+c->memoryCoeff*(m*m)+c->codeCoeff*(n*n)+c->radiusCoeff*(r*r*r));
}
static inline double antAsm_spawnCost(const Class *k,const Config *c) {
  return c->costs[antConfig_OP_SPAWN]+antAsm_constructionCost(k,c);
}

static inline int i_antAsm_symbol(i_AntAsm *a, char *name, double value, int label) {
  size_t n = i_antAsm_ident(name);
  if (!n || name[n] || i_antAsm_register(name) >= 0 || i_antAsm_reserved(name) ||
      i_antAsm_find(a->symbols, a->nsymbols, name) >= 0 ||
      i_antAsm_find(a->labels, a->nlabels, name) >= 0 ||
      a->nsymbols + a->nlabels >= a->capacity)
    return i_antAsm_error(a, "invalid, duplicate or excess symbol");
  if (label) a->labels[a->nlabels++] = (i_AntSym){name, value};
  else a->symbols[a->nsymbols++] = (i_AntSym){name, value};
  return 1;
}
static inline int i_antAsm_number(const char *s, double *out) {
  const char *p = s;
  if (*p == '+' || *p == '-') p++;
  int digits = 0;
  while (isdigit((unsigned char)*p)) { p++; digits++; }
  if (*p == '.') {
    p++;
    while (isdigit((unsigned char)*p)) { p++; digits++; }
  }
  if (!digits) return 0;
  if (*p == 'e' || *p == 'E') {
    p++;
    if (*p == '+' || *p == '-') p++;
    if (!isdigit((unsigned char)*p)) return 0;
    while (isdigit((unsigned char)*p)) p++;
  }
  if (*p) return 0;
  *out = strtod(s, NULL);
  return isfinite(*out);
}
/* .tune values are constants shared by every class; a finite grid permits
   reproducible discrete coordinate search. */
static inline int antAsm_tunables(const SourceFile *files,int count,AntTunable *params,
    char *error,size_t errorSize) {
  int n=0,f=0;
  while(f<count) {
    const char *p=files[f].source; int line=0;
    while(*p) {
      const char *end=strchr(p,'\n'); if(!end) end=p+strlen(p);
      line++;
      const char *a=p; while(a<end && isspace((unsigned char)*a)) a++;
      if(end-a>=5 && a[0]=='.' && tolower((unsigned char)a[1])=='t' &&
          tolower((unsigned char)a[2])=='u' && tolower((unsigned char)a[3])=='n' &&
          tolower((unsigned char)a[4])=='e' && (a+5==end || isspace((unsigned char)a[5]) || a[5]==';' || a[5]=='#')) {
        char buf[512],*parts[5]; int k=0; const char *q=a+5;
        while(q<end && *q!=';' && *q!='#') q++;
        size_t len=(size_t)(q-a-5);
        if(len>=sizeof buf || n>=antAsm_MAX_TUNABLES) goto invalid;
        memcpy(buf,a+5,len); buf[len]=0; char *v=i_antAsm_trim(buf);
        while(*v && k<5) {
          parts[k++]=v;
          while(*v && !isspace((unsigned char)*v)) v++;
          if(*v) *v++=0;
          v=i_antAsm_trim(v);
        }
        if(k!=5 || *v || strlen(parts[0])>=sizeof params[n].name ||
            i_antAsm_ident(parts[0])!=strlen(parts[0]) || i_antAsm_register(parts[0])>=0 || i_antAsm_reserved(parts[0])) goto invalid;
        AntTunable t={0}; strcpy(t.name,parts[0]); t.file=f; t.line=line;
        if(!i_antAsm_number(parts[1],&t.initial) || !i_antAsm_number(parts[2],&t.min) ||
           !i_antAsm_number(parts[3],&t.max) || !i_antAsm_number(parts[4],&t.step) ||
           t.step<=0 || t.min>t.initial || t.initial>t.max) goto invalid;
        double last=(t.max-t.min)/t.step,index=(t.initial-t.min)/t.step;
        if(!isfinite(last)||!isfinite(index)||last>1000000 ||
           fabs(last-round(last))>1e-7 || fabs(index-round(index))>1e-7 ||
           (last>0 && t.min+t.step==t.min)) goto invalid;
        t.last=(int)round(last); t.index=(int)round(index);
        int j=0; while(j<n) { if(!strcmp(params[j++].name,t.name)) goto invalid; }
        params[n++]=t;
      }
      p=*end?end+1:end;
      continue;
invalid:
      snprintf(error,errorSize,"%s:%d: expected unique .tune NAME INITIAL MIN MAX STEP on a finite grid",files[f].file,line);
      return -1;
    }
    f++;
  }
  return n;
}
static inline double antAsm_tuneValue(const AntTunable *param,int index) {
  if(index==param->index) return param->initial;
  if(index==param->last) return param->max;
  return param->min+param->step*index;
}
/* Class sizes are known before any instruction is encoded. */
static inline int i_antAsm_builtin(i_AntAsm *a,const char *s,double *out) {
  const Config *cfg=a->cfg;
  const Class *cls=a->cls;
  const char *open=strchr(s,'(');
  const char *close=open?strchr(open+1,')'):NULL;
  char name[64],arg[128];
  size_t len=open?(size_t)(open-s):strlen(s);
  if(len>=sizeof name) return 0;
  memcpy(name,s,len); name[len]=0;
  if(open) {
    if(!close || close[1] || close==open+1 || (size_t)(close-open-1)>=sizeof arg) return 0;
    size_t n=(size_t)(close-open-1);
    memcpy(arg,open+1,n); arg[n]=0;
  }
  if(!strcmp(name,"CAPACITY") || !strcmp(name,"CONSTRUCTION_COST") || !strcmp(name,"SPAWN_COST")) {
    if(open) {
      int k=0;
      while(k<a->colony->nclasses && strcmp(a->colony->classes[k].name,arg)) k++;
      if(k==a->colony->nclasses) return 0;
      cls=&a->colony->classes[k];
    } else if(!strcmp(name,"SPAWN_COST")) return 0;
    *out=!strcmp(name,"CAPACITY")?cls->size:!strcmp(name,"SPAWN_COST")?
      antAsm_spawnCost(cls,cfg):antAsm_constructionCost(cls,cfg);
    return 1;
  }
  if(!strcmp(name,"FEE_MARK") && open) {
    double ttl;
    int k=i_antAsm_find(a->symbols,a->nsymbols,arg);
    if(k>=0) ttl=a->symbols[k].value;
    else if(!i_antAsm_number(arg,&ttl)) return 0;
    if(ttl!=floor(ttl) || ttl<1 || ttl>cfg->maxTtl) return 0;
    *out=cfg->costs[antConfig_OP_MARK]+ceil(ttl*cfg->costPerCycle); return 1;
  }
  if(open) return 0;
  if(!strcmp(name,"FEE_MOVE")) { *out=antConfig_moveCost(cls->size,cfg); return 1; }
  if(!strcmp(name,"FEE_MARK_BASE")) { *out=cfg->costs[antConfig_OP_MARK]; return 1; }
  if(!strcmp(name,"FEE_MARK_TTL_RATE")) { *out=cfg->costPerCycle; return 1; }
  const char *names[]={"FEE_HARVEST","FEE_DEPOSIT","FEE_ATTACK","FEE_BUILD","FEE_SPAWN","FEE_SEND","FEE_RECV","FEE_READ"};
  const int ops[]={antConfig_OP_HARVEST,antConfig_OP_DEPOSIT,antConfig_OP_ATTACK,antConfig_OP_BUILD,antConfig_OP_SPAWN,antConfig_OP_SEND,antConfig_OP_RECV,antConfig_OP_READ};
  size_t k=0;
  while(k<sizeof ops/sizeof *ops) {
    if(!strcmp(name,names[k])) { *out=cfg->costs[ops[k]]; return 1; }
    k++;
  }
  return 0;
}
static inline int i_antAsm_scalar(i_AntAsm *a, const char *s, Operand *out) {
  *out = (Operand){0};
  int reg = i_antAsm_register(s);
  if (reg >= 0) {
    out->kind = antAsm_V_REG; out->index = (uint8_t)reg; return 1;
  }
  int special=i_antAsm_special(s);
  if(special) { out->kind=(uint8_t)special; return 1; }
  int sym = i_antAsm_find(a->symbols, a->nsymbols, s);
  if (sym >= 0) out->value = a->symbols[sym].value;
  else if (!i_antAsm_number(s, &out->value) && !i_antAsm_builtin(a,s,&out->value))
    return i_antAsm_error(a, "unknown operand or invalid number");
  return 1;
}

/* The only writable memory syntax is [literal/constant/register]. */
static inline int i_antAsm_mem(i_AntAsm *a, char *s, Operand *out) {
  size_t n = strlen(s);
  if (n < 3 || s[0] != '[' || s[n-1] != ']')
    return i_antAsm_error(a, "expected [address]");
  s[n-1] = 0;
  int ok = i_antAsm_scalar(a, i_antAsm_trim(s+1), out);
  s[n-1] = ']';
  if (!ok) return 0;
  if (out->kind == antAsm_V_IMM && (out->value != floor(out->value) ||
      out->value < 0 || out->value >= a->memory))
    return i_antAsm_error(a, "memory address out of bounds");
  out->akind = out->kind; out->kind = antAsm_V_MEM;
  return 1;
}
/* Commas within brackets belong to the array operand, not the instruction. */
static inline int i_antAsm_split(char *s, char **out, int max) {
  char *p=i_antAsm_trim(s); int n=0;
  if(!*p) return 0;
  while(p) {
    char *next=p; int depth=0;
    while(*next) {
      if(*next=='[') depth++;
      else if(*next==']') { if(--depth<0) return -1; }
      else if(*next==',' && !depth) break;
      next++;
    }
    if(depth || n>=max) return -1;
    if(*next) *next++=0; else next=NULL;
    p=i_antAsm_trim(p);
    if(!*p) return -1;
    out[n++]=p; p=next;
  }
  return n;
}
static inline int i_antAsm_offset(i_AntAsm *a,char *s,Operand *out,int radius) {
  if(!(*s=='['?i_antAsm_mem(a,s,out):i_antAsm_scalar(a,s,out))) return 0;
  if(out->kind==antAsm_V_IMM && (out->value!=floor(out->value) || fabs(out->value)>radius))
    return i_antAsm_error(a,"tile offset out of sensing radius");
  return 1;
}
static inline int i_antAsm_field(const char *s) {
  const char *names[]={"food","tags","marks","ttls","obstacles","friends","enemies"};
  int k=0;
  while(k<7 && !i_antAsm_eq(names[k],s)) k++;
  return k==7?0:antAsm_V_NENERGY+k;
}
static inline int i_antAsm_value(i_AntAsm *a, char *s, Operand *out) {
  if (*s == '[') return i_antAsm_mem(a, s, out);
  char *open = strchr(s, '[');
  if (!open) return i_antAsm_scalar(a, s, out);
  size_t n = strlen(open);
  if (n < 5 || open[n-1] != ']')
    return i_antAsm_error(a, "expected tile array[dx, dy]");
  *open=0;
  int k=i_antAsm_field(s);
  *open='[';
  if(!k) return i_antAsm_error(a,"unknown tile array");
  open[n-1] = 0;
  char *parts[2]; Operand x,y;
  if(i_antAsm_split(open+1,parts,2)!=2) return i_antAsm_error(a,"expected tile array[dx, dy]");
  if(!i_antAsm_offset(a,parts[0],&x,a->radius) || !i_antAsm_offset(a,parts[1],&y,a->radius)) return 0;
  *out=(Operand){.kind=(uint8_t)k,.akind=x.kind,.mkind=x.akind,.index=x.index,.value=x.value,
    .ykind=y.kind,.yakind=y.akind,.yindex=y.index,.yvalue=y.value};
  return 1;
}
static inline int i_antAsm_dest(i_AntAsm *a, char *s, Operand *out) {
  if (*s == '[') return i_antAsm_mem(a, s, out);
  if (i_antAsm_register(s) < 0) return i_antAsm_error(a, "expected writable register or memory");
  return i_antAsm_scalar(a, s, out);
}
static inline int i_antAsm_step(i_AntAsm *a,char *s,Operand *out) {
  if(!i_antAsm_value(a,s,out)) return 0;
  if(out->kind==antAsm_V_IMM && (out->value!=floor(out->value) || fabs(out->value)>1))
    return i_antAsm_error(a,"physical action offset must be -1, 0 or 1");
  return 1;
}
/* A keyword must be a complete top-level whitespace-delimited token. */
static inline char *i_antAsm_keyword(char *s,const char *key) {
  size_t n=strlen(key); char *p=s; int depth=0;
  while(*p) {
    if(*p=='[' || *p=='(') depth++;
    else if(*p==']' || *p==')') depth--;
    if(!depth && (p==s || isspace((unsigned char)p[-1]))) {
      size_t k=0;
      while(k<n && p[k] && tolower((unsigned char)p[k])==key[k]) k++;
      if(k==n && (!p[k] || isspace((unsigned char)p[k]))) return p;
    }
    p++;
  }
  return NULL;
}
static inline int i_antAsm_condition(i_AntAsm *a,char *s,Instr *in,int spatial) {
  char *p=s; int depth=0,cmp=antAsm_C_TRUTH,width=0;
  while(*p) {
    if(*p=='[' || *p=='(') depth++;
    else if(*p==']' || *p==')') depth--;
    if(!depth && strchr("=!<>",*p)) {
      if(*p=='=' && p[1]=='=') { cmp=antAsm_C_EQ; width=2; }
      else if(*p=='!' && p[1]=='=') { cmp=antAsm_C_NE; width=2; }
      else if(*p=='<') { cmp=p[1]=='='?antAsm_C_LE:antAsm_C_LT; width=p[1]=='='?2:1; }
      else if(*p=='>') { cmp=p[1]=='='?antAsm_C_GE:antAsm_C_GT; width=p[1]=='='?2:1; }
      else return i_antAsm_error(a,"invalid comparison");
      break;
    }
    p++;
  }
  in->cmp=(uint8_t)cmp;
  char *rhs=NULL;
  if(width) { *p=0; rhs=i_antAsm_trim(p+width); }
  char *left=i_antAsm_trim(s);
  if(spatial) {
    int f=i_antAsm_field(left);
    if(!f) return i_antAsm_error(a,"expected tile field in spatial predicate");
    in->filter=(uint8_t)f;
  } else if(!i_antAsm_value(a,left,&in->a[0])) return 0;
  return !rhs || i_antAsm_value(a,rhs,&in->a[1]);
}
static inline int i_antAsm_outputs(i_AntAsm *a,Instr *in,char **names,int start,int n) {
  int i=0;
  while(i<n) {
    Operand *o=&in->a[start+i];
    if(!i_antAsm_dest(a,names[i],o)) return 0;
    int j=0;
    while(j<i) {
      Operand *p=&in->a[start+j];
      if(p->kind==o->kind && p->akind==o->akind && p->index==o->index && p->value==o->value)
        return i_antAsm_error(a,"output destinations must be distinct");
      j++;
    }
    i++;
  }
  return 1;
}
static inline int i_antAsm_query(i_AntAsm *a,Instr *in,char *rest) {
  char *arrow=strstr(rest,"->"),*outputs[3];
  int find=in->op==antConfig_OP_FIND,n=find?2:3;
  if(!arrow || strstr(arrow+2,"->")) return i_antAsm_error(a,"expected one ->");
  *arrow=0;
  if(i_antAsm_split(arrow+2,outputs,3)!=n || !i_antAsm_outputs(a,in,outputs,2,n))
    return i_antAsm_error(a,"invalid spatial query destinations");
  char *within=i_antAsm_keyword(rest,"within");
  in->a[0]=(Operand){.value=a->radius};
  if(within) {
    *within=0;
    if(!i_antAsm_value(a,i_antAsm_trim(within+6),&in->a[0])) return 0;
    double r=in->a[0].value;
    if(in->a[0].kind==antAsm_V_IMM && (r!=floor(r) || r<0 || r>a->radius))
      return i_antAsm_error(a,"query radius out of bounds");
  }
  char *predicate=find?rest:i_antAsm_keyword(rest,"where");
  if(!find) {
    if(predicate) { *predicate=0; predicate+=5; }
    int f=i_antAsm_field(i_antAsm_trim(rest));
    if(!f) return i_antAsm_error(a,"expected tile field");
    in->field=(uint8_t)f;
  }
  return !predicate || i_antAsm_condition(a,i_antAsm_trim(predicate),in,1);
}

static inline int i_antAsm_encode(i_AntAsm *a, Instr *in, char *rest, int ncode) {
  char *x[8], *y[8];
  int ni=-1,no=0;
  switch(in->op) {
    case antConfig_OP_ADD: case antConfig_OP_SUB: case antConfig_OP_MUL: case antConfig_OP_DIV: case antConfig_OP_MOD:
    case antConfig_OP_ATAN2: case antConfig_OP_AND: case antConfig_OP_OR: ni=2; no=1; break;
    case antConfig_OP_MOV: case antConfig_OP_FLOOR: case antConfig_OP_CEIL: case antConfig_OP_ABS: case antConfig_OP_SQRT:
    case antConfig_OP_SIN: case antConfig_OP_COS: case antConfig_OP_RAND: ni=1; no=1; break;
    case antConfig_OP_DIST: case antConfig_OP_INNER: ni=4; no=1; break;
    case antConfig_OP_DIRTO: ni=4; no=2; break;
    case antConfig_OP_VECSUM: case antConfig_OP_VECSUB: ni=4; no=2; break;
    case antConfig_OP_SCALE: ni=3; no=2; break;
    case antConfig_OP_COLINEAR: ni=5; no=1; break;
    case antConfig_OP_CLAMP: ni=3; no=1; break;
    case antConfig_OP_OBSTACLECOUNT: case antConfig_OP_FRIENDCOUNT:
    case antConfig_OP_ENEMYCOUNT: case antConfig_OP_TOTALENERGY: case antConfig_OP_TOTALMARKS: ni=0; no=1; break;
    case antConfig_OP_RANDDIR: ni=0; no=2; break;
    case antConfig_OP_STRONGESTMARK: case antConfig_OP_WEAKESTMARK: case antConfig_OP_RECV: ni=0; no=3; break;
    case antConfig_OP_READ: ni=0; no=strchr(rest,',')?2:1; break;
    default: break;
  }
  if (ni>=0) {
    char *arrow=strstr(rest,"->");
    if (!arrow || strstr(arrow+2,"->")) return i_antAsm_error(a,"expected one ->");
    *arrow=0;
    if (i_antAsm_split(rest,x,8)!=ni || i_antAsm_split(arrow+2,y,8)!=no)
      return i_antAsm_error(a,"wrong operand count");
    int i=0;
    while(i<ni) {
      if(!i_antAsm_value(a,x[i],&in->a[i])) return 0;
      i++;
    }
    if(!i_antAsm_outputs(a,in,y,ni,no)) return 0;
    in->nargs=(uint8_t)(ni+no);
    return 1;
  }
  if(in->op==antConfig_OP_ARGMAX || in->op==antConfig_OP_ARGMIN || in->op==antConfig_OP_FIND)
    return i_antAsm_query(a,in,rest);
  if(in->op==antConfig_OP_GOTO || in->op==antConfig_OP_SET) {
    char *condition=NULL,*left=rest;
    if(in->op==antConfig_OP_SET) {
      condition=i_antAsm_keyword(rest,"if");
      if(condition) { *condition=0; condition=i_antAsm_trim(condition+2); }
      if(!condition || !i_antAsm_dest(a,i_antAsm_trim(left),&in->a[2]))
        return i_antAsm_error(a,"expected set DESTINATION if CONDITION");
    } else {
      char *end=rest;
      while(*end && !isspace((unsigned char)*end)) end++;
      if(*end) {
        *end++=0; end=i_antAsm_trim(end);
        if(i_antAsm_keyword(end,"if")!=end) return i_antAsm_error(a,"expected goto LABEL [if CONDITION]");
        condition=i_antAsm_trim(end+2);
      }
      int label=i_antAsm_find(a->labels,a->nlabels,left);
      if(label<0 || a->labels[label].value>=ncode) return i_antAsm_error(a,"unknown or empty label");
      in->target=(int)a->labels[label].value;
    }
    in->nargs=(uint8_t)(condition!=NULL);
    return !condition || i_antAsm_condition(a,condition,in,0);
  }
  if(in->op==antConfig_OP_SPAWN || in->op==antConfig_OP_MOVE) {
    char *arrow=strstr(rest,"->");
    if(arrow) {
      *arrow=0;
      if(strstr(arrow+2,"->")) return i_antAsm_error(a,"expected at most one ->");
      if(!i_antAsm_dest(a,i_antAsm_trim(arrow+2),&in->a[2])) return 0;
      in->nargs=3;
    } else in->nargs=2;
  }
  int count=i_antAsm_split(rest,x,8);
  switch(in->op) {
    case antConfig_OP_HARVEST: if(count==0) return 1; break;
    case antConfig_OP_MOVE: case antConfig_OP_ATTACK:
      if(count==2) { if(in->op==antConfig_OP_ATTACK) in->nargs=2; return i_antAsm_step(a,x[0],&in->a[0]) && i_antAsm_step(a,x[1],&in->a[1]); } break;
    case antConfig_OP_SEND:
      if(count==1) { in->nargs=1; return i_antAsm_value(a,x[0],&in->a[0]); } break;
    case antConfig_OP_MARK:
      if(count==2) { in->nargs=2; return i_antAsm_value(a,x[0],&in->a[0]) && i_antAsm_value(a,x[1],&in->a[1]); } break;
    case antConfig_OP_BUILD:
      if(count==4) { in->nargs=4; int i=0; while(i<4) { if(!i_antAsm_step(a,x[i],&in->a[i])) return 0; i++; } return 1; } break;
    case antConfig_OP_DEPOSIT:
      if(count==3) { in->nargs=3; return i_antAsm_step(a,x[0],&in->a[0]) && i_antAsm_step(a,x[1],&in->a[1]) && i_antAsm_value(a,x[2],&in->a[2]); } break;
    case antConfig_OP_SPAWN:
      if(count==3 && i_antAsm_ident(x[0])==strlen(x[0])) {
        in->ref=i_antAsm_copy(a->arena,x[0]);
        return in->ref && i_antAsm_step(a,x[1],&in->a[0]) && i_antAsm_step(a,x[2],&in->a[1]);
      }
      break;
    default: break;
  }
  return i_antAsm_error(a,"wrong operands");
}

static inline int i_antAsm_directive(i_AntAsm *a, Class *cls, char *line, double *meta, int *seen) {
  char *arg=line;
  while(*arg && !isspace((unsigned char)*arg)) arg++;
  if(*arg) *arg++=0;
  arg=i_antAsm_trim(arg);
  const char *names[]={"size","memory","radius"};
  int m=0;
  while(m<3 && !i_antAsm_eq(names[m],line)) m++;
  if(m<3) {
    if(seen[m] || !i_antAsm_number(arg,&meta[m]) || meta[m]!=floor(meta[m]))
      return i_antAsm_error(a,"invalid or duplicate class metadata");
    seen[m]=1; return 1;
  }
  if(i_antAsm_eq(line,"class")) {
    if(cls->name || !*arg || i_antAsm_ident(arg)!=strlen(arg))
      return i_antAsm_error(a,"invalid or duplicate .class");
    cls->name=i_antAsm_copy(a->arena,arg);
    return cls->name!=NULL;
  }
  if(i_antAsm_eq(line,"tune")) return 1; /* validated before class assembly */
  if(i_antAsm_eq(line,"const")) {
    char *v=arg;
    while(*v && !isspace((unsigned char)*v)) v++;
    if(!*v) return i_antAsm_error(a,"expected .const NAME VALUE");
    *v++=0;
    double number;
    if(!i_antAsm_number(i_antAsm_trim(v),&number)) return i_antAsm_error(a,"invalid constant");
    return i_antAsm_symbol(a,arg,number,0);
  }
  if(i_antAsm_eq(line,"enum")) {
    char *namesList[256];
    int n=i_antAsm_split(arg,namesList,256),i=0;
    if(n<=0) return i_antAsm_error(a,"invalid enum");
    while(i<n) {
      if(!i_antAsm_symbol(a,namesList[i],i,0)) return 0;
      i++;
    }
    return 1;
  }
  return i_antAsm_error(a,"unknown directive");
}

/* Temporary parsing allocations are reclaimed together with the colony arena. */
static inline int i_antAsm_class(LinearAlloc *arena, const SourceFile *src,
    const Config *cfg, char *error, size_t errorSize, Class *cls,
    const AntTunable *params,int nparams,const int *indices,i_AntAsm *context) {
  cls->file=i_antAsm_copy(arena,src->file);
  cls->source=i_antAsm_copy(arena,src->source);
  if(!cls->file || !cls->source) return 0;
  size_t len=strlen(src->source), lines=1, i=0;
  while(i<len) { if(src->source[i++]=='\n') lines++; }
  // All permanent data is allocated before the scratch area, except short refs.
  cls->code=linearAlloc_alloc(arena,lines*sizeof(Instr));
  if(!cls->code) return 0;
  memset(cls->code,0,lines*sizeof(Instr));
  char *copy=i_antAsm_copy(arena,src->source);
  size_t cap=len/2+16+(size_t)nparams;
  i_AntSym *symbols=linearAlloc_alloc(arena,cap*sizeof(i_AntSym));
  i_AntSym *labels=linearAlloc_alloc(arena,cap*sizeof(i_AntSym));
  i_AntLine *pending=linearAlloc_alloc(arena,lines*sizeof(i_AntLine));
  if(!copy || !symbols || !labels || !pending) return 0;
  i_AntAsm a={.file=src->file,.error=error,.errorSize=errorSize,.line=0,
     .symbols=symbols,.labels=labels,.capacity=cap,.arena=arena};
  const i_AntSym builtins[]={{"EMPTY",antConfig_EMPTY},{"GROUND",0},{"FRIEND",1},{"ENEMY",2},
     {"OBSTACLE",3},{"ROCK",3},{"OUTSIDE",4},{"SAND",5}};
  memcpy(symbols,builtins,sizeof builtins); a.nsymbols=sizeof builtins/sizeof *builtins;
  int param=0;
  while(param<nparams) {
    const AntTunable *t=&params[param];
    int index=indices?indices[param]:t->index;
    if(index<0 || index>t->last || !i_antAsm_symbol(&a,(char *)t->name,antAsm_tuneValue(t,index),0)) return 0;
    param++;
  }
  double meta[3]={0}; int seen[3]={0};
  char *p=copy;
  int npending=0;
  while(p) {
    char *next=strchr(p,'\n');
    if(next) *next++=0;
    a.line++;
    p[strcspn(p,";#")]=0;
    char *line=i_antAsm_trim(p);
    if(*line=='.') {
      if(!i_antAsm_directive(&a,cls,line+1,meta,seen)) return 0;
    } else if(*line) {
      size_t n=i_antAsm_ident(line);
      if(n && line[n]==':') {
        line[n]=0;
        if(!i_antAsm_symbol(&a,line,npending,1)) return 0;
        line=i_antAsm_trim(line+n+1);
      }
      if(*line) {
        char *rest=line;
        while(*rest && !isspace((unsigned char)*rest)) rest++;
        if(*rest) *rest++=0;
        pending[npending++]=(i_AntLine){line,i_antAsm_trim(rest),a.line};
      }
    }
    p=next;
  }
  a.line=1;
  if(!cls->name || !seen[0] || !seen[1]) return i_antAsm_error(&a,"missing .class, .size or .memory");
  if(meta[0]<1 || meta[0]>cfg->maxSize || meta[1]<0 || meta[1]>cfg->maxMemory ||
      meta[2]<0 || meta[2]>cfg->maxRadius || !npending || npending>cfg->maxInstructions)
    return i_antAsm_error(&a,"class metadata or instruction count out of bounds");
  cls->size=(int)meta[0]; cls->memory=(int)meta[1]; a.memory=cls->memory;
  cls->radius=(int)meta[2]; a.radius=cls->radius; cls->ncode=npending;
  a.pending=pending; a.cfg=cfg; a.cls=cls; *context=a;
  return 1;
}
static inline int i_antAsm_encodeClass(i_AntAsm *a,const Colony *colony,Class *cls) {
  a->colony=colony;
  int k=0;
  while(k<cls->ncode) {
    Instr *in=&cls->code[k];
    a->line=in->line=a->pending[k].line;
    int op=0;
    while(op<antConfig_OP_COUNT && !i_antAsm_eq(a->pending[k].op,antConfig_opName(op))) op++;
    if(op==antConfig_OP_COUNT) return i_antAsm_error(a,"unknown instruction");
    in->op=(uint8_t)op;
    if(!i_antAsm_encode(a,in,a->pending[k].rest,cls->ncode)) return 0;
    k++;
  }
  return 1;
}
static inline void antAsm_free(Colony *colony) {
  if(colony->storage) colony->allocator.free(colony->allocator.heap,colony->storage);
  memset(colony,0,sizeof *colony);
}

/* No file access. Sources are copied; call antAsm_free on successful output. */
static inline Status antAsm_compileTuned(IAllocator allocator,const Config *cfg,
    const char *id,const char *name,const char *queen, const SourceFile *files,int count,
    char *error,size_t errorSize,Colony *out,const int *indices) {
  memset(out,0,sizeof *out);
  if(errorSize) snprintf(error,errorSize,"assembly allocation failed");
  if(!id || !name || !queen || count<1 || count>cfg->maxClasses || count>64) return status_BADSIZE;
  AntTunable params[antAsm_MAX_TUNABLES];
  int nparams=antAsm_tunables(files,count,params,error,errorSize);
  if(nparams<0) return status_UNEXPECTEDTOKEN;
  size_t capacity=sizeof(LinearAlloc)+4096+strlen(id)+strlen(name)+strlen(queen)+
      (size_t)count*sizeof(Class);
  int i=0;
  while(i<count) {
    size_t len=strlen(files[i].source);
    if(len>500000 || strlen(files[i].file)>4096) return status_BADSIZE;
    // SAFE: bounded source and class count; cap worst-case below SIZE_MAX on wasm32.
    size_t lines=1,j=0;
    while(j<len) { if(files[i].source[j++]=='\n') lines++; }
    size_t need=lines*(sizeof(Instr)+sizeof(i_AntLine))+2*(len/2+16+(size_t)nparams)*sizeof(i_AntSym)+
      4*len+strlen(files[i].file)+1024;
    if(need>SIZE_MAX-capacity) return status_BADSIZE;
    capacity+=need;
    i++;
  }
  out->allocator=allocator;
  out->storage=allocator.alloc(allocator.heap,capacity,__func__);
  if(!out->storage) return status_OUTOFMEMORY;
  LinearAlloc *arena=linearAlloc_create(out->storage,capacity);
  out->id=i_antAsm_copy(arena,id); out->name=i_antAsm_copy(arena,name);
  out->classes=linearAlloc_alloc(arena,(size_t)count*sizeof(Class));
  if(!out->id || !out->name || !out->classes) { antAsm_free(out); return status_OUTOFMEMORY; }
  memset(out->classes,0,(size_t)count*sizeof(Class));
  out->queen=-1; out->nclasses=count;
  i_AntAsm contexts[64];
  i=0;
  while(i<count) {
    Class *cls=&out->classes[i];
    if(!i_antAsm_class(arena,&files[i],cfg,error,errorSize,cls,params,nparams,indices,&contexts[i])) { antAsm_free(out); return status_UNEXPECTEDTOKEN; }
    int j=0;
    while(j<i) {
      if(!strcmp(cls->name,out->classes[j].name)) {
        snprintf(error,errorSize,"duplicate class %s",cls->name);
        antAsm_free(out); return status_UNEXPECTEDTOKEN;
      }
      j++;
    }
    if(!strcmp(cls->name,queen)) out->queen=i;
    i++;
  }
  if(out->queen<0) { snprintf(error,errorSize,"unknown starting class %s",queen); antAsm_free(out); return status_UNEXPECTEDTOKEN; }
  if(antAsm_constructionCost(&out->classes[out->queen],cfg)>antConfig_QUEENBUDGET) {
    snprintf(error,errorSize,"starting class construction cost %.0f exceeds %d",
      antAsm_constructionCost(&out->classes[out->queen],cfg),antConfig_QUEENBUDGET);
    antAsm_free(out); return status_UNEXPECTEDTOKEN;
  }
  i=0;
  while(i<count) {
    Class *cls=&out->classes[i];
    if(!i_antAsm_encodeClass(&contexts[i],out,cls)) { antAsm_free(out); return status_UNEXPECTEDTOKEN; }
    int k=0;
    while(k<cls->ncode) {
      Instr *in=&cls->code[k++];
      if(in->op==antConfig_OP_SPAWN) {
        int j=0;
        while(j<count && strcmp(out->classes[j].name,in->ref)) j++;
        if(j==count) {
          snprintf(error,errorSize,"%s:%d: unknown spawn class %s",cls->file,in->line,in->ref);
          antAsm_free(out); return status_UNEXPECTEDTOKEN;
        }
        in->target=j;
      }
    }
    i++;
  }
  if(errorSize) *error=0;
  return status_OK;
}
static inline Status antAsm_compile(IAllocator allocator,const Config *cfg,
    const char *id,const char *name,const char *queen,const SourceFile *files,int count,
    char *error,size_t errorSize,Colony *out) {
  return antAsm_compileTuned(allocator,cfg,id,name,queen,files,count,error,errorSize,out,NULL);
}
#endif
