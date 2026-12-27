#include "../src/antSnap.h"
#include "../src/antMap.h"
#include "../src/antCampaign.h"
#include <assert.h>

static Colony g_test_colony(const Config *cfg,const char *source) {
  Colony c; char err[512];
  SourceFile f={"queen.ant",source};
  Status st=antAsm_compile(stdAlloc_new(),cfg,"test","Test","queen",&f,1,err,sizeof err,&c);
  if(st!=status_OK) fprintf(stderr,"%s\n",err);
  assert(st==status_OK);
  return c;
}
static void g_test_reject(const Config *cfg,const char *instruction) {
  char text[512],error[512];
  snprintf(text,sizeof text,".class queen\n.size 100\n.memory 1\n%s\n",instruction);
  SourceFile f={"queen.ant",text}; Colony c;
  assert(antAsm_compile(stdAlloc_new(),cfg,"x","x","queen",&f,1,error,sizeof error,&c)!=status_OK);
  antAsm_free(&c);
}
static Sim *g_test_game(const Config *cfg,const Colony *a,const Colony *b) {
  World w; AntMapInfo info; char error[512];
  assert(antMap_parse(stdAlloc_new(),"antmap 1\nfood a 30\nmap:\n0a.%\n.#..\n..a1\n",error,sizeof error,&info,&w)==status_OK);
  Sim *s=antEngine_new(stdAlloc_new(),a,b,cfg,w,"test",error,sizeof error);
  assert(s); return s;
}
static void g_test_language(void) {
  Config cfg; antConfig_init(&cfg,antConfig_MAP_RICH_CAVE,NULL);
  g_test_reject(&cfg,"load [0] -> r0"); g_test_reject(&cfg,"store 1 -> [0]");
  g_test_reject(&cfg,"mov top-energy -> r0"); g_test_reject(&cfg,"mov food[4] -> r0");
  g_test_reject(&cfg,"mov 1 -> tags[0,0]"); g_test_reject(&cfg,"mov tags[food[0,0],0] -> r0");
  g_test_reject(&cfg,"mov food[1,0] -> r0"); /* blind */
  g_test_reject(&cfg,"mov food[0.5,0] -> r0");
  g_test_reject(&cfg,"move 0"); g_test_reject(&cfg,"move 2,0"); g_test_reject(&cfg,"attack nw");
  g_test_reject(&cfg,"sense -> r0,r1,r2"); g_test_reject(&cfg,".eyesight 1\nmov 0 -> r0");
  g_test_reject(&cfg,"dirTo 0,0,2,1 -> r0");
  g_test_reject(&cfg,"goto missing");
  Colony a=g_test_colony(&cfg,".class queen\n.size 100\n.memory 1\n.radius 3\n"
    "mov 1 -> [0]\nmov food[[0],0] -> r0\nobstacle-count -> r1\nfriend-count -> r2\n"
    "enemy-count -> r3\ntotal-energy -> r4\ntotal-marks -> r5\n"
    "strongest-mark -> r6,r7,[0]\nweakest-mark -> r0,r1,r2\n"
    "dirTo 0,0,2,-3 -> r3,r4\nmov 4 -> r5\nmov marks[r5,0] -> r6\n");
  Colony b=g_test_colony(&cfg,".class queen\n.size 100\n.memory 0\nloop: goto loop\n");
  Sim *s=g_test_game(&cfg,&a,&b);
  s->w.marks[0]=100;s->w.expiry[0]=20;s->w.marks[1]=2;s->w.expiry[1]=40;
  int i=0;while(i++<8) assert(antEngine_tick(s));
  Ant *ant=s->ants[0];
  assert(ant->reg[0]==30 && ant->reg[1]==39 && ant->reg[2]==0 && ant->reg[3]==1);
  assert(ant->reg[4]==60 && ant->reg[5]==2 && ant->reg[6]==1 && ant->reg[7]==0 && ant->mem[0]==2);
  antEngine_tick(s); assert(ant->reg[0]==0 && ant->reg[1]==0 && ant->reg[2]==100);
  antEngine_tick(s); assert(ant->reg[3]==1 && ant->reg[4]==-1);
  antEngine_tick(s); antEngine_tick(s); assert(s->faults==1 && ant->reg[6]==1);
  antEngine_free(s); antAsm_free(&a); antAsm_free(&b);
}
static void g_test_radius(void) {
  Config cfg; antConfig_init(&cfg,antConfig_MAP_RICH_CAVE,NULL);
  Colony a=g_test_colony(&cfg,".class queen\n.size 100\n.memory 0\n.radius 0\n"
    "enemy-count -> r0\ntotal-energy -> r1\nstrongest-mark -> r2,r3,r4\nmove 1,0\n"
    "mov 1 -> r5\nmov food[r5,0] -> r6\n");
  Colony b=g_test_colony(&cfg,".class queen\n.size 100\n.memory 0\n.radius 3\n"
    "enemy-count -> r0\nmov enemies[-3,-2] -> r1\nmov food[-2,-2] -> r2\n"
    "mov 2 -> r3\nmove r3,0\nloop: goto loop\n");
  Sim *s=g_test_game(&cfg,&a,&b);
  int i=0;while(i++<3) assert(antEngine_tick(s));
  Ant *q=s->ants[0],*r=s->ants[1];
  assert(q->reg[0]==0 && q->reg[1]==0 && q->reg[2]==0 && q->reg[3]==0 && q->reg[4]==antConfig_EMPTY);
  assert(r->reg[0]==1 && r->reg[1]==1 && r->reg[2]==30); /* through rock, live coordinates */
  antEngine_tick(s); assert(q->tile==1); /* blind ants can still move adjacent */
  antEngine_tick(s); antEngine_tick(s); assert(s->faults==2 && r->tile==11);
  antEngine_free(s); antAsm_free(&a); antAsm_free(&b);
}
static void g_test_messages(void) {
  Config cfg; antConfig_init(&cfg,antConfig_MAP_RICH_CAVE,NULL);
  Colony a=g_test_colony(&cfg,".class queen\n.size 100\n.memory 0\n.radius 0\n"
     "send 42\nrecv -> r0,r1,r2\nloop: goto loop\n");
  Colony b=g_test_colony(&cfg,".class queen\n.size 100\n.memory 0\n.radius 3\n"
     "send 99\nrecv -> r0,r1,r2\nrecv -> r3,r4,r5\nloop: goto loop\n");
  Sim *s=g_test_game(&cfg,&a,&b);
  antEngine_tick(s);
  assert(s->ants[0]->inbox.len==0 && s->ants[1]->inbox.len==1);
  antEngine_tick(s); assert(s->ants[0]->reg[2]==antConfig_EMPTY);
  assert(s->ants[1]->reg[0]==0 && s->ants[1]->reg[1]==0 && s->ants[1]->reg[2]==42);
  antEngine_tick(s); assert(s->ants[1]->reg[5]==antConfig_EMPTY);
  antEngine_free(s); antAsm_free(&a); antAsm_free(&b);
}
static void g_test_actions(void) {
  Config cfg; antConfig_init(&cfg,antConfig_MAP_RICH_CAVE,NULL);
  SourceFile f[]={
    {"queen.ant",".class queen\n.size 3000\n.memory 0\n.radius 1\n"
      "build 1,0,0,1\nspawn worker,1,0\ndeposit 0,0,50\nattack 1,0\nloop: goto loop\n"},
    {"worker.ant",".class worker\n.size 100\n.memory 0\n.radius 0\nloop: goto loop\n"}};
  Colony a; char err[512]; AntMapInfo info; World w;
  assert(antAsm_compile(stdAlloc_new(),&cfg,"test","Test","queen",f,2,err,sizeof err,&a)==status_OK);
  Colony b=g_test_colony(&cfg,".class queen\n.size 100\n.memory 0\nloop: goto loop\n");
  assert(antMap_parse(stdAlloc_new(),"antmap 1\nmap:\n0%.1\n....\n",err,sizeof err,&info,&w)==status_OK);
  Sim *s=antEngine_new(stdAlloc_new(),&a,&b,&cfg,w,"actions",err,sizeof err); assert(s);
  antEngine_tick(s);assert(s->w.blocked[1]==0 && s->w.blocked[4]==2);
  antEngine_tick(s);assert(s->nants==3 && s->ants[2]->tile==1 && s->ants[2]->energy==100);
  assert(s->ants[0]->energy==3000-30-50-antAsm_constructionCost(&a.classes[1],&cfg));
  antEngine_tick(s);assert(s->w.energy[0]==50);
  antEngine_tick(s);assert(s->ants[2]->energy==0 && s->faults==0);
  antEngine_free(s); antAsm_free(&a); antAsm_free(&b);
}
static void g_test_budget(void) {
  Config cfg; antConfig_init(&cfg,antConfig_MAP_RICH_CAVE,NULL);
  char error[512]; Colony c; SourceFile f={"queen.ant",".class queen\n.size 15899\n.memory 0\n.radius 1\nloop: goto loop\n"};
  assert(antAsm_compile(stdAlloc_new(),&cfg,"x","x","queen",&f,1,error,sizeof error,&c)==status_OK);
  assert(antAsm_constructionCost(&c.classes[0],&cfg)==16000);
  assert(antAsm_spawnCost(&c.classes[0],&cfg)==16050);
  antAsm_free(&c);
  f.source=".class queen\n.size 15900\n.memory 0\n.radius 1\nloop: goto loop\n";
  assert(antAsm_compile(stdAlloc_new(),&cfg,"x","x","queen",&f,1,error,sizeof error,&c)!=status_OK);
  assert(strstr(error,"construction cost"));
  f.source=".class queen\n.size 15200\n.memory 1\n.radius 2\nloop: goto loop\n";
  assert(antAsm_compile(stdAlloc_new(),&cfg,"x","x","queen",&f,1,error,sizeof error,&c)!=status_OK);
  f.source=".class queen\n.size 13299\n.memory 0\n.radius 3\nloop: goto loop\n";
  cfg.costs[antConfig_OP_SPAWN]=1000;
  assert(antAsm_compile(stdAlloc_new(),&cfg,"x","x","queen",&f,1,error,sizeof error,&c)==status_OK);
  assert(antAsm_constructionCost(&c.classes[0],&cfg)==16000 && antAsm_spawnCost(&c.classes[0],&cfg)==17000);
  antAsm_free(&c);
}
static void g_test_tunables(void) {
  Config cfg; antConfig_init(&cfg,antConfig_MAP_RICH_CAVE,NULL);
  SourceFile files[]={{"queen.ant",".class queen\n.size 100\n.memory 1\nmov RATE -> [0]\n"},
    {"worker.ant",".class worker\n.size 20\n.memory 0\n.tune RATE 0.5 0 1 0.25 ; global\nmov RATE -> r0\n"}};
  char error[512]; Colony c; AntTunable params[antAsm_MAX_TUNABLES]; int indices[]={3};
  assert(antAsm_tunables(files,2,params,error,sizeof error)==1);
  assert(params[0].index==2&&params[0].last==4&&antAsm_tuneValue(params,3)==.75);
  assert(antAsm_compile(stdAlloc_new(),&cfg,"x","x","queen",files,2,error,sizeof error,&c)==status_OK);
  assert(c.classes[0].code[0].a[0].value==.5 && c.classes[1].code[0].a[0].value==.5);
  antAsm_free(&c);
  assert(antAsm_compileTuned(stdAlloc_new(),&cfg,"x","x","queen",files,2,error,sizeof error,&c,indices)==status_OK);
  assert(c.classes[0].code[0].a[0].value==.75 && c.classes[1].code[0].a[0].value==.75);
  antAsm_free(&c);
  g_test_reject(&cfg,".tune RATE 1 0 2 0\nmov RATE -> r0");
  g_test_reject(&cfg,".tune RATE 0.3 0 1 0.2\nmov RATE -> r0");
  g_test_reject(&cfg,".tune RATE 0 0 2 1\n.tune RATE 0 0 2 1\nmov RATE -> r0");
  g_test_reject(&cfg,".tune; incomplete\nmov 0 -> r0");
  g_test_reject(&cfg,".tune EMPTY 1 0 2 1\nmov EMPTY -> r0");
}
static uint32_t g_test_hash(const Sim *s) {
  AntBuffer b={0}; AntRecordConfig c={antSnap_STATE|antSnap_QUEUES,1,0,1000000,0,""};
  antSnap_state(&b,s,&c); assert(!b.failed);
  uint32_t h=antReport_hashBytes(antConfig_HASHINIT,b.data,b.size);
  antJson_free(&b); return h;
}
static void g_test_sink(void *context,DebugEvent e) {
  unsigned *n=context; (void)e; (*n)++;
}
static void g_test_engine(void) {
  Config cfg; antConfig_init(&cfg,antConfig_MAP_RICH_CAVE,NULL); cfg.maxCycles=100;
  Colony a=g_test_colony(&cfg,".class queen\n.size 100\n.memory 1\nloop: harvest\nrand 3 -> r0\nsub r0, 1 -> r0\nmove r0, 0\nmark 3,2\ngoto loop\n");
  Colony b=g_test_colony(&cfg,".class queen\n.size 100\n.memory 0\nloop: attack -1, -1\nrand 3 -> r0\nsub r0, 1 -> r0\nmove r0, 0\ngoto loop\n");
  Sim *s=g_test_game(&cfg,&a,&b),*t=g_test_game(&cfg,&a,&b);
  unsigned events=0;antEngine_debug(t,g_test_sink,&events);
  while(antEngine_tick(s)){assert(antEngine_tick(t));assert(g_test_hash(s)==g_test_hash(t));}
  assert(events>0);
  Result r; antEngine_result(s,&r);
  assert(r.startEnergy+r.initialGround-r.finalGround==r.energy[0]+r.energy[1]+r.metrics.fees+r.metrics.spawnOverhead);
  double fees=0;int i=0;while(i<antConfig_OP_COUNT){fees+=r.teams[0].opFees[i]+r.teams[1].opFees[i];i++;}
  assert(fees==r.metrics.fees);
  antEngine_free(s); antEngine_free(t); antAsm_free(&a); antAsm_free(&b);
}
static void g_test_snapshot(void) {
  Config cfg;antConfig_init(&cfg,antConfig_MAP_RICH_CAVE,NULL);
  Colony a=g_test_colony(&cfg,".class queen\n.size 100\n.memory 0\nloop: goto loop\n");
  Sim *s=g_test_game(&cfg,&a,&a);
  AntRecordConfig c={antSnap_STATE|antSnap_QUEUES,1,0,1000000,0,""};
  AntBuffer data={0}; antSnap_header(&data,s,"map","seed",0,&c);
  AntReader r={data.data,data.size,0,0}; AntSnapHeader h; char err[512];
  assert(antSnap_readHeader(&r,&h,err,sizeof err));antJson_free(&data);
  antEngine_tick(s);antSnap_state(&data,s,&c);
  r=(AntReader){data.data,data.size,0,0}; AntSnapshot snap;
  assert(antSnap_readState(&r,&h,&snap));assert(snap.cycle==1&&snap.count==2);
  antSnap_freeState(&snap);
  r=(AntReader){data.data,data.size-1,0,0}; assert(!antSnap_readState(&r,&h,&snap));
  antJson_free(&data);antSnap_freeHeader(&h);antEngine_free(s);antAsm_free(&a);
}
static void g_test_isa21(void) {
  Config cfg; antConfig_init(&cfg,antConfig_MAP_RICH_CAVE,NULL);
  cfg.costs[antConfig_OP_ATTACK]=19; cfg.costs[antConfig_OP_MOVE]=12;
  g_test_reject(&cfg,"energy -> r0"); g_test_reject(&cfg,"position -> r0,r1");
  g_test_reject(&cfg,"set-g 1,0 -> r0"); g_test_reject(&cfg,"mov 1 -> energy");
  g_test_reject(&cfg,"set pos-x if 1"); g_test_reject(&cfg,"rand-dir -> r0,pos-y");
  g_test_reject(&cfg,".const energy 5\nmov 1 -> r0");
  g_test_reject(&cfg,".tune pos-x 1 0 2 1\nmov 1 -> r0");
  g_test_reject(&cfg,".const FEE_MOVE 1\nmov 1 -> r0");
  g_test_reject(&cfg,"mov SPAWN_COST(missing) -> r0");
  g_test_reject(&cfg,"mov FEE_MARK(0) -> r0");
  g_test_reject(&cfg,"set r0 if 2 = 2");
  g_test_reject(&cfg,"find enemies within 1 -> r0,r1");
  g_test_reject(&cfg,"find enemies within 0 -> r0,r0");
  g_test_reject(&cfg,"argmax food where missing within 0 -> r0,r1,r2");
  Colony a=g_test_colony(&cfg,".class queen\n.size 100\n.memory 2\n.radius 3\n"
    "mov energy -> r0\nmov pos-x -> r1\nmov pos-y -> r2\n"
    "set r3 if energy == CAPACITY\nset r3 if energy < CAPACITY\n"
    "and -1, 2 -> r4\nor 0, -1 -> r5\nand 0, 3 -> r6\nor 0, 0 -> r7\n"
    "goto next if pos-x == 0\nmov 999 -> r1\nnext: argmax food where tags == GROUND within 3 -> r0,r1,r2\n"
    "argmin food where tags == GROUND within 3 -> r0,r1,r2\n"
    "find enemies within 3 -> r0,r1\nfind tags == OUTSIDE -> r0,r1\n"
    "argmax marks within 0 -> r0,r1,r2\n"
    "mov 4 -> r4\nargmax food within r4 -> r0,r1,r2\n"
    "mov 0 -> r4\nfind friends -> [0],[r4]\n"
    "rand-dir -> r0,r1\nmove 1,0\nmov pos-x -> r0\nmov pos-y -> r1\n"
    "mov FEE_ATTACK -> r2\nmov FEE_MOVE -> r3\nmov FEE_MARK(25) -> r4\n"
    "loop: goto loop\n");
  Colony b=g_test_colony(&cfg,".class queen\n.size 100\n.memory 0\nloop: goto loop\n");
  Sim *s=g_test_game(&cfg,&a,&b); Ant *q=s->ants[0];
  int n=0; while(n++<4) antEngine_tick(s);
  assert(q->reg[0]==100 && q->reg[1]==0 && q->reg[2]==0 && q->reg[3]==1);
  antEngine_tick(s); assert(q->reg[3]==0);
  n=0; while(n++<4) antEngine_tick(s);
  assert(q->reg[4]==1 && q->reg[5]==1 && q->reg[6]==0 && q->reg[7]==0);
  antEngine_tick(s); antEngine_tick(s);
  assert(q->reg[0]==1 && q->reg[1]==0 && q->reg[2]==30);
  antEngine_tick(s); assert(q->reg[0]==2 && q->reg[1]==0 && q->reg[2]==0);
  antEngine_tick(s); assert(q->reg[0]==3 && q->reg[1]==2);
  antEngine_tick(s); assert(q->reg[0]==0 && q->reg[1]==0);
  antEngine_tick(s); assert(q->reg[2]==antConfig_EMPTY);
  antEngine_tick(s); antEngine_tick(s); assert(s->faults==1 && q->reg[2]==antConfig_EMPTY);
  antEngine_tick(s); antEngine_tick(s); assert(s->faults==2);
  antEngine_tick(s); assert(fabs(q->reg[0])<=1 && fabs(q->reg[1])<=1 && (q->reg[0] || q->reg[1]));
  n=0; while(n++<6) antEngine_tick(s);
  assert(q->reg[0]==1 && q->reg[1]==0 && q->reg[2]==19 && q->reg[3]==2 && q->reg[4]==2);
  antEngine_free(s); antAsm_free(&a); antAsm_free(&b);
}
static void g_test_spawnResult(void) {
  Config cfg; antConfig_init(&cfg,antConfig_MAP_RICH_CAVE,NULL);
  char error[512]; Colony a,b;
  SourceFile files[]={{"queen.ant",".class queen\n.size 300\n.memory 2\n.radius 1\n"
    "mov SPAWN_COST(worker) -> r7\nspawn worker, 1,0 -> [0]\n"
    "spawn worker, 1,0 -> r1\nspawn worker, 0,1 -> [1]\n"
    "mov 9 -> r2\nspawn worker, 1,1 -> [r2]\nloop: goto loop\n"},
    {"worker.ant",".class worker\n.size 20\n.memory 0\nloop: goto loop\n"}};
  assert(antAsm_compile(stdAlloc_new(),&cfg,"x","x","queen",files,2,error,sizeof error,&a)==status_OK);
  assert(a.classes[0].code[0].a[0].value==antAsm_spawnCost(&a.classes[1],&cfg));
  SourceFile other[]={{"queen.ant",".class queen\n.size 350\n.memory 0\n.radius 1\n"
    "mov 0 -> r0\nspawn worker, -1,0 -> r0\nloop: goto loop\n"},files[1]};
  assert(antAsm_compile(stdAlloc_new(),&cfg,"y","y","queen",other,2,error,sizeof error,&b)==status_OK);
  World w; AntMapInfo info;
  assert(antMap_parse(stdAlloc_new(),"antmap 1\nmap:\n0.1\n...\n",error,sizeof error,&info,&w)==status_OK);
  Sim *s=antEngine_new(stdAlloc_new(),&a,&b,&cfg,w,"spawn-status",error,sizeof error);
  assert(s); Ant *q=s->ants[0],*r=s->ants[1];
  antEngine_tick(s);antEngine_tick(s);
  assert(q->mem[0]==1 && r->reg[0]==0 && s->live==3);
  antEngine_tick(s);assert(q->reg[1]==0 && s->live==3);
  antEngine_tick(s);assert(q->mem[1]==1 && s->live==4);
  antEngine_tick(s);antEngine_tick(s);assert(s->faults==1 && s->live==4);
  antEngine_free(s); antAsm_free(&a); antAsm_free(&b);
}

static void g_test_spawnFailure(void) {
  Config cfg; antConfig_init(&cfg,antConfig_MAP_RICH_CAVE,NULL);
  char error[512]; Colony a,b;
  SourceFile files[]={{"queen.ant",".class queen\n.size 100\n.memory 1\n.radius 1\n"
    "mov 9 -> r0\nspawn worker, 1,0 -> r0\nloop: goto loop\n"},
    {"worker.ant",".class worker\n.size 200\n.memory 0\nloop: goto loop\n"}};
  assert(antAsm_compile(stdAlloc_new(),&cfg,"x","x","queen",files,2,error,sizeof error,&a)==status_OK);
  b=g_test_colony(&cfg,".class queen\n.size 100\n.memory 0\nloop: goto loop\n");
  Sim *s=g_test_game(&cfg,&a,&b); Ant *q=s->ants[0];
  antEngine_tick(s); antEngine_tick(s); assert(q->reg[0]==0 && s->live==2 && q->energy==50);
  antEngine_free(s); antAsm_free(&a);
  files[0].source=".class queen\n.size 40\n.memory 0\n.radius 1\n"
    "mov 9 -> r0\nspawn worker, 1,0 -> r0\nloop: goto loop\n";
  assert(antAsm_compile(stdAlloc_new(),&cfg,"x","x","queen",files,2,error,sizeof error,&a)==status_OK);
  s=g_test_game(&cfg,&a,&b);q=s->ants[0];
  antEngine_tick(s);antEngine_tick(s);assert(q->reg[0]==9 && q->energy==0 && q->ip==0 && s->live==2);
  antEngine_free(s);antAsm_free(&a);
  a=g_test_colony(&cfg,".class queen\n.size 100\n.memory 1\n"
    "mov 9 -> r0\nmov 2 -> r1\nand 0,[r1] -> r0\nor 1,[r1] -> r0\n"
    "if: goto if\n");
  s=g_test_game(&cfg,&a,&b);q=s->ants[0];
  antEngine_tick(s);antEngine_tick(s);antEngine_tick(s);antEngine_tick(s);
  assert(q->reg[0]==9 && s->faults==2);
  antEngine_free(s);antAsm_free(&a);antAsm_free(&b);
}

static void g_test_moveResult(void) {
  Config cfg; antConfig_init(&cfg,antConfig_MAP_RICH_CAVE,NULL);
  g_test_reject(&cfg,"move 1,0 -> tile-energy");
  g_test_reject(&cfg,"move 1,0 -> 1");
  g_test_reject(&cfg,"move 1,0 -> r0,r1");
  g_test_reject(&cfg,"move 1,0 ->");
  g_test_reject(&cfg,"move 1,0 -> r0 -> r1");
  g_test_reject(&cfg,"move 1,0 -> [1]");
  g_test_reject(&cfg,"move 2,0 -> r0");
  g_test_reject(&cfg,"attack 1,0 -> r0");
  Colony a=g_test_colony(&cfg,".class queen\n.size 100\n.memory 2\n"
    "move r0,0 -> r0\nmove 0,1 -> r1\nmove 1,0 -> [r7]\n"
    "move 1,0 -> [0]\nmove 0,-1 -> r2\nmove 0,0 -> r3\n"
    "move 1,1 -> r4\nmove 0,1 -> r4\nmove r5,0 -> r5\n"
    "move -1,0 -> [r6]\nmove -1,0\nloop: goto loop\n");
  Colony b=g_test_colony(&cfg,".class queen\n.size 100\n.memory 0\nloop: goto loop\n");
  Sim *s=g_test_game(&cfg,&a,&b); Ant *q=s->ants[0];
  int i=0; while(i<8) q->reg[i++]=9;
  q->reg[0]=1; q->reg[7]=0; q->mem[0]=9;
  antEngine_tick(s); assert(q->tile==1 && q->reg[0]==1);
  antEngine_tick(s); assert(q->tile==1 && q->reg[1]==0); /* rock */
  antEngine_tick(s); assert(q->tile==2 && q->mem[0]==1);
  antEngine_tick(s); assert(q->tile==2 && q->mem[0]==0); /* sand */
  antEngine_tick(s); assert(q->tile==2 && q->reg[2]==0); /* outside */
  antEngine_tick(s); assert(q->tile==2 && q->reg[3]==0); /* self */
  antEngine_tick(s); assert(q->tile==7 && q->reg[4]==1);
  antEngine_tick(s); assert(q->tile==7 && q->reg[4]==0); /* occupied */
  antEngine_tick(s); assert(q->tile==7 && q->reg[5]==9 && s->faults==1);
  antEngine_tick(s); assert(q->tile==7 && q->mem[0]==0 && s->faults==2);
  antEngine_tick(s); assert(q->tile==6 && s->m.moves==4);
  assert(q->energy==100-11*antConfig_moveCost(100,&cfg));
  antEngine_free(s); antAsm_free(&a);

  /* Destination is resolved before moving, including special operands
     used as dynamic private-memory indices. */
  a=g_test_colony(&cfg,".class queen\n.size 100\n.memory 2\n"
    "move 1,0 -> [pos-x]\nloop: goto loop\n");
  s=g_test_game(&cfg,&a,&b);q=s->ants[0];
  q->mem[0]=9;q->mem[1]=9;antEngine_tick(s);
  assert(q->tile==1 && q->mem[0]==1 && q->mem[1]==9 && !s->faults);
  antEngine_free(s); antAsm_free(&a);

  a=g_test_colony(&cfg,".class queen\n.size 100\n.memory 0\nmove 1,0 -> r0\n");
  s=g_test_game(&cfg,&a,&b);q=s->ants[0];q->reg[0]=9;q->energy=1;
  antEngine_tick(s); assert(q->tile==0 && q->reg[0]==9 && q->energy==0);
  antEngine_free(s);
  s=g_test_game(&cfg,&a,&b);q=s->ants[0];q->reg[0]=9;q->energy=antConfig_moveCost(100,&cfg);
  antEngine_tick(s); assert(q->tile==1 && q->reg[0]==1 && q->energy==0);
  antEngine_free(s);antAsm_free(&a);antAsm_free(&b);

  /* Smaller ant wins a contested tile, even with a higher ID. */
  a=g_test_colony(&cfg,".class queen\n.size 150\n.memory 0\nmove 1,0 -> r0\n");
  b=g_test_colony(&cfg,".class queen\n.size 100\n.memory 0\nmove -1,0 -> r0\n");
  World w; AntMapInfo info; char err[512];
  assert(antMap_parse(stdAlloc_new(),"antmap 1\nmap:\n0.1\n...\n",err,sizeof err,&info,&w)==status_OK);
  s=antEngine_new(stdAlloc_new(),&a,&b,&cfg,w,"move-status",err,sizeof err);assert(s);
  q=s->ants[0];Ant *r=s->ants[1];q->reg[0]=9;r->reg[0]=9;
  antEngine_tick(s);assert(q->tile==0 && q->reg[0]==0 && r->tile==1 && r->reg[0]==1);
  assert(s->m.moves==1 && s->faults==0);
  antEngine_free(s);antAsm_free(&a);antAsm_free(&b);

  /* A tile vacated by a higher-priority ant is available at actual commit. */
  a=g_test_colony(&cfg,".class queen\n.size 150\n.memory 0\nmove 1,0 -> r0\n");
  b=g_test_colony(&cfg,".class queen\n.size 100\n.memory 0\nmove 1,0 -> r0\n");
  assert(antMap_parse(stdAlloc_new(),"antmap 1\nmap:\n01.\n...\n",err,sizeof err,&info,&w)==status_OK);
  s=antEngine_new(stdAlloc_new(),&a,&b,&cfg,w,"vacated",err,sizeof err);assert(s);
  q=s->ants[0];r=s->ants[1];antEngine_tick(s);
  assert(q->tile==1 && q->reg[0]==1 && r->tile==2 && r->reg[0]==1);
  antEngine_free(s);antAsm_free(&a);antAsm_free(&b);
}

static void g_test_currentFood(void) {
  Config cfg; antConfig_init(&cfg,antConfig_MAP_RICH_CAVE,NULL);
  /* Removed as a built-in, not a new reserved word. */
  g_test_reject(&cfg,"mov tile-energy -> r0");
  g_test_reject(&cfg,"mov TILE-ENERGY -> r0");
  g_test_reject(&cfg,"mov 1 -> food[0,0]");
  g_test_reject(&cfg,"argmax tile-energy within 0 -> r0,r1,r2");
  Colony named=g_test_colony(&cfg,".class queen\n.size 100\n.memory 0\n"
    ".const tile-energy 5\nmov tile-energy -> r0\n");
  assert(named.classes[0].code[0].a[0].kind==antAsm_V_IMM && named.classes[0].code[0].a[0].value==5);
  antAsm_free(&named);
  Colony a=g_test_colony(&cfg,".class queen\n.size 100\n.memory 32\n.radius 0\n"
    "mov food[0,0] -> r0\nmov food[0,0] -> r1\nset r2 if food[0,0] == r1\n"
    "move 1,0 -> r7\nmov food[0,0] -> r3\nharvest\nsub food[0,0],20 -> r4\n"
    "mov food[0,0] -> r6\nmov 42 -> [r6]\nmov [r6] -> r5\n"
    "deposit 0,0,7\nmov food[0,0] -> r7\nloop: goto loop\n");
  Colony b=g_test_colony(&cfg,".class queen\n.size 100\n.memory 0\nloop: goto loop\n");
  Sim *s=g_test_game(&cfg,&a,&b);Ant *q=s->ants[0];s->w.energy[0]=10;
  antEngine_tick(s);antEngine_tick(s);antEngine_tick(s);
  assert(q->reg[0]==10 && q->reg[1]==10 && q->reg[2]==1 && q->energy==100);
  antEngine_tick(s);antEngine_tick(s);assert(q->tile==1 && q->reg[7]==1 && q->reg[3]==30);
  antEngine_tick(s);antEngine_tick(s);assert(q->reg[4]==3 && s->w.energy[1]==23);
  antEngine_tick(s);antEngine_tick(s);antEngine_tick(s);
  assert(q->mem[23]==42 && q->reg[5]==42 && q->reg[6]==23);
  antEngine_tick(s);antEngine_tick(s);
  assert(q->reg[7]==30 && s->w.energy[1]==30 && s->faults==0);
  antEngine_free(s);antAsm_free(&a);antAsm_free(&b);
}

static void g_test_queryFields(void) {
  Config cfg;antConfig_init(&cfg,antConfig_MAP_RICH_CAVE,NULL);
  Colony a=g_test_colony(&cfg,".class queen\n.size 100\n.memory 0\n.radius 3\n"
    "argmax food where food > food[0,0] -> r0,r1,r2\n"
    "argmax tags -> r0,r1,r2\nargmax obstacles -> r0,r1,r2\n"
    "argmax friends -> r0,r1,r2\nargmax enemies -> r0,r1,r2\n"
    "argmax marks where ttls > 0 -> r0,r1,r2\n"
    "argmin ttls where marks != EMPTY -> r0,r1,r2\n"
    "find tags == OUTSIDE -> r0,r1\n"
    "argmin food where tags == GROUND within 0 -> r0,r1,r2\n");
  Colony b=g_test_colony(&cfg,".class queen\n.size 100\n.memory 0\nloop: goto loop\n");
  Sim *s=g_test_game(&cfg,&a,&b);Ant *q=s->ants[0];s->w.energy[0]=10;
  s->w.marks[2]=17;s->w.expiry[2]=20;
  antEngine_tick(s);assert(q->reg[0]==1 && q->reg[1]==0 && q->reg[2]==30);
  antEngine_tick(s);assert(q->reg[0]==3 && q->reg[1]==0 && q->reg[2]==5);
  antEngine_tick(s);assert(q->reg[0]==3 && q->reg[1]==0 && q->reg[2]==5);
  antEngine_tick(s);assert(q->reg[0]==1 && q->reg[1]==0 && q->reg[2]==0);
  antEngine_tick(s);assert(q->reg[0]==3 && q->reg[1]==2 && q->reg[2]==1);
  antEngine_tick(s);assert(q->reg[0]==2 && q->reg[1]==0 && q->reg[2]==17);
  antEngine_tick(s);assert(q->reg[0]==2 && q->reg[1]==0 && q->reg[2]==14);
  antEngine_tick(s);assert(q->reg[0]==0 && q->reg[1]==0);
  antEngine_tick(s);assert(q->reg[0]==0 && q->reg[1]==0 && q->reg[2]==antConfig_EMPTY && !s->faults);
  antEngine_free(s);antAsm_free(&a);antAsm_free(&b);
}

int main(void) {
  g_test_isa21(); g_test_spawnResult(); g_test_spawnFailure();
  g_test_moveResult(); g_test_currentFood(); g_test_queryFields();
  g_test_language();g_test_radius();g_test_messages();g_test_actions();g_test_budget();g_test_tunables();g_test_engine();g_test_snapshot();
  assert(antCampaign_unlocked(0,1)&&!antCampaign_unlocked(0,2));
  puts("core tests passed");return 0;
}
