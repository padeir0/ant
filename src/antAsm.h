/*
MIT License
Copyright 2025 Artur Iure Vianna Fernandes
See the LICENSE file for more information.
*/
#ifndef ANT_ANTASM_H
#define ANT_ANTASM_H
#include "antConfig.h"
#include "alloc/stdAlloc.h"
#include "alloc/linearAlloc.h"
#include <ctype.h>

typedef enum {
  antAsm_V_IMM, antAsm_V_REG, antAsm_V_MEM, antAsm_V_NENERGY, antAsm_V_NTAGS, antAsm_V_NMARK, antAsm_V_NTTL,
  antAsm_V_NOBSTACLE, antAsm_V_NFRIEND, antAsm_V_NENEMY
} Kind;

typedef struct { uint8_t kind, akind, index, mkind, ykind, yakind, yindex; double value, yvalue; } Operand;
typedef struct {
  uint8_t op, nargs;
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
static inline int i_antAsm_symbol(i_AntAsm *a, char *name, double value, int label) {
  size_t n = i_antAsm_ident(name);
  if (!n || name[n] || i_antAsm_register(name) >= 0 ||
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
            i_antAsm_ident(parts[0])!=strlen(parts[0]) || i_antAsm_register(parts[0])>=0) goto invalid;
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
static inline int i_antAsm_scalar(i_AntAsm *a, const char *s, Operand *out) {
  *out = (Operand){0};
  int reg = i_antAsm_register(s);
  if (reg >= 0) {
    out->kind = antAsm_V_REG; out->index = (uint8_t)reg; return 1;
  }
  int sym = i_antAsm_find(a->symbols, a->nsymbols, s);
  if (sym >= 0) out->value = a->symbols[sym].value;
  else if (!i_antAsm_number(s, &out->value))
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
static inline int i_antAsm_value(i_AntAsm *a, char *s, Operand *out) {
  if (*s == '[') return i_antAsm_mem(a, s, out);
  char *open = strchr(s, '[');
  if (!open) return i_antAsm_scalar(a, s, out);
  size_t n = strlen(open);
  if (n < 5 || open[n-1] != ']')
    return i_antAsm_error(a, "expected tile array[dx, dy]");
  const char *names[] = {"food","tags","marks","ttls","obstacles","friends","enemies"};
  int k = 0;
  *open = 0;
  while (k < 7 && !i_antAsm_eq(names[k], s)) k++;
  *open = '[';
  if (k == 7) return i_antAsm_error(a, "unknown tile array");
  open[n-1] = 0;
  char *parts[2]; Operand x,y;
  if(i_antAsm_split(open+1,parts,2)!=2) return i_antAsm_error(a,"expected tile array[dx, dy]");
  if(!i_antAsm_offset(a,parts[0],&x,a->radius) || !i_antAsm_offset(a,parts[1],&y,a->radius)) return 0;
  *out=(Operand){.kind=(uint8_t)(antAsm_V_NENERGY+k),.akind=x.kind,.mkind=x.akind,.index=x.index,.value=x.value,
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
static inline int i_antAsm_encode(i_AntAsm *a, Instr *in, char *rest, int ncode) {
  char *x[8], *y[8];
  int ni=-1,no=0;
  switch(in->op) {
    case antConfig_OP_ADD: case antConfig_OP_SUB: case antConfig_OP_MUL: case antConfig_OP_DIV: case antConfig_OP_MOD:
    case antConfig_OP_ATAN2: case antConfig_OP_SETG: case antConfig_OP_SETL: case antConfig_OP_SETGE: case antConfig_OP_SETLE:
    case antConfig_OP_SETE: case antConfig_OP_SETNE: ni=2; no=1; break;
    case antConfig_OP_MOV: case antConfig_OP_FLOOR: case antConfig_OP_CEIL: case antConfig_OP_ABS: case antConfig_OP_SQRT:
    case antConfig_OP_SIN: case antConfig_OP_COS: case antConfig_OP_RAND: ni=1; no=1; break;
    case antConfig_OP_DIST: case antConfig_OP_INNER: ni=4; no=1; break;
    case antConfig_OP_DIRTO: ni=4; no=2; break;
    case antConfig_OP_VECSUM: case antConfig_OP_VECSUB: ni=4; no=2; break;
    case antConfig_OP_SCALE: ni=3; no=2; break;
    case antConfig_OP_COLINEAR: ni=5; no=1; break;
    case antConfig_OP_CLAMP: ni=3; no=1; break;
    case antConfig_OP_ENERGY: case antConfig_OP_OBSTACLECOUNT: case antConfig_OP_FRIENDCOUNT:
    case antConfig_OP_ENEMYCOUNT: case antConfig_OP_TOTALENERGY: case antConfig_OP_TOTALMARKS: ni=0; no=1; break;
    case antConfig_OP_POSITION: ni=0; no=2; break;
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
    i=0;
    while(i<no) {
      Operand *o=&in->a[ni+i];
      if(!i_antAsm_dest(a,y[i],o)) return 0;
      int j=0;
      while(j<i) {
        Operand *p=&in->a[ni+j];
        if(p->kind==o->kind && p->akind==o->akind &&
           p->index==o->index && p->value==o->value)
          return i_antAsm_error(a,"output destinations must be distinct");
        j++;
      }
      i++;
    }
    in->nargs=(uint8_t)(ni+no);
    return 1;
  }
  if(in->op==antConfig_OP_GOTO) {
    char *p=rest;
    while(*p && !isspace((unsigned char)*p)) p++;
    char *condition=NULL;
    if(*p) {
      *p++=0;
      p=i_antAsm_trim(p);
      if(tolower((unsigned char)p[0])!='i' || tolower((unsigned char)p[1])!='f' ||
         !isspace((unsigned char)p[2])) return i_antAsm_error(a,"expected goto LABEL [if VALUE]");
      condition=i_antAsm_trim(p+2);
    }
    int label=i_antAsm_find(a->labels,a->nlabels,rest);
    if(label<0 || a->labels[label].value>=ncode) return i_antAsm_error(a,"unknown or empty label");
    in->target=(int)a->labels[label].value;
    in->nargs=(uint8_t)(condition!=NULL);
    return condition ? i_antAsm_value(a,condition,&in->a[0]) : 1;
  }
  int count=i_antAsm_split(rest,x,8);
  switch(in->op) {
    case antConfig_OP_HARVEST: if(count==0) return 1; break;
    case antConfig_OP_MOVE: case antConfig_OP_ATTACK:
      if(count==2) { in->nargs=2; return i_antAsm_step(a,x[0],&in->a[0]) && i_antAsm_step(a,x[1],&in->a[1]); } break;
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
        in->ref=i_antAsm_copy(a->arena,x[0]); in->nargs=2;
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
    const AntTunable *params,int nparams,const int *indices) {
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
  int k=0;
  while(k<npending) {
    Instr *in=&cls->code[k];
    a.line=in->line=pending[k].line;
    int op=0;
    while(op<antConfig_OP_COUNT && !i_antAsm_eq(pending[k].op,antConfig_opName(op))) op++;
    if(op==antConfig_OP_COUNT) return i_antAsm_error(&a,"unknown instruction");
    in->op=(uint8_t)op;
    if(!i_antAsm_encode(&a,in,pending[k].rest,npending)) return 0;
    k++;
  }
  return 1;
}
static inline void antAsm_free(Colony *colony) {
  if(colony->storage) colony->allocator.free(colony->allocator.heap,colony->storage);
  memset(colony,0,sizeof *colony);
}

static inline double antAsm_constructionCost(const Class *k,const Config *c) {
  double r=k->radius,m=k->memory,n=k->ncode;
  return ceil(c->alpha*k->size+c->memoryCoeff*(m*m)+c->codeCoeff*(n*n)+c->radiusCoeff*(r*r*r));
}
static inline double antAsm_spawnCost(const Class *k,const Config *c) {
  return c->costs[antConfig_OP_SPAWN]+antAsm_constructionCost(k,c);
}

/* No file access. Sources are copied; call antAsm_free on successful output. */
static inline Status antAsm_compileTuned(IAllocator allocator,const Config *cfg,
    const char *id,const char *name,const char *queen, const SourceFile *files,int count,
    char *error,size_t errorSize,Colony *out,const int *indices) {
  memset(out,0,sizeof *out);
  if(errorSize) snprintf(error,errorSize,"assembly allocation failed");
  if(!id || !name || !queen || count<1 || count>cfg->maxClasses) return status_BADSIZE;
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
  i=0;
  while(i<count) {
    Class *cls=&out->classes[i];
    if(!i_antAsm_class(arena,&files[i],cfg,error,errorSize,cls,params,nparams,indices)) { antAsm_free(out); return status_UNEXPECTEDTOKEN; }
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
