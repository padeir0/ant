/*
MIT License
Copyright 2025 Artur Iure Vianna Fernandes
See the LICENSE file for more information.
*/
#ifndef ANT_ANTCAMPAIGNCMD_H
#define ANT_ANTCAMPAIGNCMD_H
#include "antFiles.h"
#include "../src/antCampaign.h"
#include "../src/antMap.h"
#include "../src/antReport.h"

static inline int antCampaign_command(int argc,char **argv) {
  if(argc<3) { fprintf(stderr,"campaign list|describe N|run N COLONY|submit N COLONY\n"); return 2; }
  char *manifest=antFiles_read("maps/campaign/manifest.txt",65536);
  if(!manifest) { fprintf(stderr,"cannot read campaign manifest\n"); return 2; }
  const char *command=argv[2];
  if(!strcmp(command,"list")) { fputs(manifest,stdout); free(manifest); return 0; }
  char *end; long level=argc>=4?strtol(argv[3],&end,10):0;
  if(argc<4 || *end || level<1 || level>antCampaign_LEVELS) { free(manifest); return 2; }
  char *row=strtok(manifest,"\n"); int i=1;
  while(row && i<level) { row=strtok(NULL,"\n"); i++; }
  if(!row) { free(manifest); return 2; }
  char *parts[6],*p=row; i=0;
  while(i<6 && p) { parts[i++]=p; char *next=strchr(p,'|'); if(next) *next++=0; p=next; }
  if(i!=6) { free(manifest); return 2; }
  if(!strcmp(command,"describe")) {
    printf("%s: %s (%s), seed %s, opponent %s\n",parts[0],parts[1],parts[4],parts[3],parts[5]);
    free(manifest); return 0;
  }
  int submit=!strcmp(command,"submit");
  if(argc<5 || (!submit && strcmp(command,"run"))) { free(manifest); return 2; }
  int cleared=0;
  char *progress=antFiles_read(".ant-campaign-progress",128);
  if(progress) { cleared=atoi(progress); free(progress); }
  if(submit && !antCampaign_unlocked(cleared,(int)level)) { fprintf(stderr,"level locked\n"); free(manifest); return 2; }
  char path[256],err[512]=""; snprintf(path,sizeof path,"maps/campaign/%s",parts[2]);
  char *map=antFiles_read(path,2000000); World w; AntMapInfo info;
  if(!map || antMap_parse(stdAlloc_new(),map,err,sizeof err,&info,&w)!=status_OK) {
    fprintf(stderr,"%s\n",map?err:"map missing"); free(map); free(manifest); return 2;
  }
  free(map);
  Config c; antConfig_init(&c,antConfig_MAP_RICH_CAVE,NULL); c.width=w.width; c.height=w.height; c.maxCycles=info.cycles;
  Colony a={0},b={0};
  int solo=!strcmp(parts[4],"solo");
  snprintf(path,sizeof path,"%s/%s",!strcmp(parts[5],"grazer")?"maps/campaign/colonies":"colonies",parts[5]);
  if(colony_load(&a,argv[4],&c,err,sizeof err) || a.classes[a.queen].size!=16000 ||
     (!solo && colony_load(&b,path,&c,err,sizeof err))) {
    fprintf(stderr,"%s\n",*err?err:"campaign queen must have size 16000"); antWorld_free(&w); antAsm_free(&a); antAsm_free(&b); free(manifest); return 2;
  }
  uint32_t mapHash=antReport_worldHash(&w);
  Sim *s=antEngine_new(stdAlloc_new(),&a,solo?NULL:&b,&c,w,parts[3],err,sizeof err);
  if(!s) { fprintf(stderr,"%s\n",err); antAsm_free(&a); antAsm_free(&b); free(manifest); return 2; }
  while(antEngine_tick(s)) {}
  int passed=antCampaign_passed(s);
  Result r; antEngine_result(s,&r); AntBuffer output={0};
  antReport_result(&output,&r,&a,solo?NULL:&b,parts[2],parts[3],0,mapHash);
  if(output.size) output.size--;
  antJson_format(&output,",\"level\":%ld,\"passed\":%s}\n",level,passed?"true":"false");
  if(!output.failed) fwrite(output.data,1,output.size,stdout);
  if(submit && passed && level==cleared+1) {
    char text[32]; snprintf(text,sizeof text,"%ld\n",level);
    if(!antFiles_write(".ant-campaign-progress",text,strlen(text))) { passed=0; fprintf(stderr,"cannot save progress\n"); }
  }
  antJson_free(&output); antEngine_free(s); antAsm_free(&a); antAsm_free(&b); free(manifest);
  return passed?0:1;
}
#endif
