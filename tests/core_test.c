/*
MIT License
Copyright 2025 Artur Iure Vianna Fernandes
See the LICENSE file for more information.
*/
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
  g_test_reject(&cfg,"mov top-energy -> r0"); g_test_reject(&cfg,"mov food[9] -> r0");
  g_test_reject(&cfg,"mov 1 -> tags[4]"); g_test_reject(&cfg,"mov tags[food[0]] -> r0");
  g_test_reject(&cfg,"goto missing");
  Colony a=g_test_colony(&cfg,".class queen\n.size 100\n.memory 1\nmov 5 -> [0]\nmov food[[0]] -> r0\nobstacle-count -> r1\nfriend-count -> r2\nenemy-count -> r3\ntotal-energy -> r4\ntotal-marks -> r5\nstrongest-mark -> r6,r7\nweakest-mark -> r0,r1\ngoto again\nmov 999 -> r0\nagain: mov 9 -> r2\nmov marks[r2] -> r3\n");
  Colony b=g_test_colony(&cfg,".class queen\n.size 100\n.memory 0\nloop: goto loop\n");
  Sim *s=g_test_game(&cfg,&a,&b);
  s->w.marks[0]=100;s->w.expiry[0]=20;s->w.marks[1]=2;s->w.expiry[1]=40;
  int i=0;while(i++<8)assert(antEngine_tick(s));
  Ant *ant=s->ants[0]; assert(ant->reg[0]==30 && ant->reg[1]==6 && ant->reg[2]==0 && ant->reg[3]==0);
  assert(ant->reg[4]==30 && ant->reg[5]==2 && ant->reg[6]==5 && ant->reg[7]==2);
  antEngine_tick(s); assert(ant->reg[0]==4 && ant->reg[1]==100);
  antEngine_tick(s); antEngine_tick(s); assert(ant->reg[2]==9);
  antEngine_tick(s); assert(s->faults==1);
  antEngine_free(s); antAsm_free(&a); antAsm_free(&b);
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
  Colony a=g_test_colony(&cfg,".class queen\n.size 100\n.memory 1\nloop: harvest\nrand 9 -> r0\nmove r0\nmark 3,2\ngoto loop\n");
  Colony b=g_test_colony(&cfg,".class queen\n.size 100\n.memory 0\nloop: attack 0\nrand 9 -> r0\nmove r0\ngoto loop\n");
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
int main(void) {
  g_test_language();g_test_tunables();g_test_engine();g_test_snapshot();
  assert(antCampaign_unlocked(0,1)&&!antCampaign_unlocked(0,2));
  puts("core tests passed");return 0;
}
