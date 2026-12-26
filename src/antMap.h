/*
MIT License
Copyright 2025 Artur Iure Vianna Fernandes
See the LICENSE file for more information.
*/
#ifndef ANT_ANTMAP_H
#define ANT_ANTMAP_H
#include "antWorld.h"
#include <ctype.h>

typedef struct { char name[96]; int cycles; } AntMapInfo;
static inline Status antMap_parse(IAllocator allocator,const char *source,
    char *err,size_t errsz,AntMapInfo *info,World *out) {
  memset(out,0,sizeof *out); memset(info,0,sizeof *info);
  snprintf(info->name,sizeof info->name,"custom");
  const char *p=source; int width=0,height=0,reading=0,version=0;
  double food[26]={0}; char grid[antWorld_MAXTILES]; size_t used=0;
  int extras=0; int extraTile[antWorld_MAXTILES]; double extraFood[antWorld_MAXTILES];
  while(*p) {
    size_t n=strcspn(p,"\r\n");
    if(n>=512) { snprintf(err,errsz,"map line too long"); return status_BADSIZE; }
    char line[512]; memcpy(line,p,n); line[n]=0;
    p+=n; while(*p=='\r'||*p=='\n') p++;
    if(!n || line[0]==';') { /* comment */ }
    else if(!strcmp(line,"antmap 1") && !version && !reading) version=1;
    else if(!strncmp(line,"name:",5) && !reading) {
      const char *q=line+5; while(isspace((unsigned char)*q)) q++;
      if(strlen(q)>=sizeof info->name) { snprintf(err,errsz,"map name too long"); return status_BADSIZE; }
      memcpy(info->name,q,strlen(q)+1);
    } else if(!strncmp(line,"cycles:",7) && !reading) {
      char *end; long v=strtol(line+7,&end,10);
      if(*end || v<1 || v>1000000) { snprintf(err,errsz,"invalid map cycle limit"); return status_BADSIZE; }
      info->cycles=(int)v;
    } else if(!strncmp(line,"food ",5) && !reading) {
      char c,tail; double value;
      if(sscanf(line+5," %c %lf %c",&c,&value,&tail)!=2 || c<'a'||c>'z' ||
          !isfinite(value)||value<0||value>antConfig_MAXSAFE||floor(value)!=value) {
        snprintf(err,errsz,"invalid food declaration"); return status_BADSIZE;
      }
      food[c-'a']=value;
    } else if(!strcmp(line,"map:") && !reading) reading=1;
    else if(!strncmp(line,"at ",3)) {
      int x,y; char tail; double value;
      if(sscanf(line+3,"%d %d %lf %c",&x,&y,&value,&tail)!=3 || x<0 || y<0 || x>=96 || y>=96 ||
         !isfinite(value)||value<0||value>antConfig_MAXSAFE||floor(value)!=value||extras>=antWorld_MAXTILES) {
        snprintf(err,errsz,"invalid at declaration"); return status_BADSIZE;
      }
      extraTile[extras]=y*96+x; extraFood[extras++]=value;
    } else if(reading) {
      if(!width) width=(int)n;
      if(width!=(int)n || width>96 || height>=96 || n>sizeof grid-used) {
        snprintf(err,errsz,"map must be rectangular, at most 96x96"); return status_BADSIZE;
      }
      size_t i=0;
      while(i<n) {
        char c=line[i++];
        if(c!='.' && c!='#' && c!='%' && c!='0' && c!='1' && !(c>='a'&&c<='z')) {
          snprintf(err,errsz,"invalid map tile"); return status_BADCHAR;
        }
        grid[used++]=c;
      }
      height++;
    } else { snprintf(err,errsz,"unknown map declaration"); return status_BADCHAR; }
  }
  if(!version || width<1 || height<1) { snprintf(err,errsz,"missing antmap 1 or grid"); return status_BADSIZE; }
  Status st=antWorld_new(allocator,width,height,out);
  if(st!=status_OK) { snprintf(err,errsz,"map allocation failed"); return st; }
  int i=0;
  while(i<out->n) {
    char c=grid[i];
    if(c=='#'||c=='%') out->blocked[i]=(uint8_t)(c=='#'?1:2);
    else if(c=='0'||c=='1') {
      if(out->queens[c-'0']>=0) { antWorld_free(out); snprintf(err,errsz,"duplicate starting position"); return status_BADCHAR; }
      out->queens[c-'0']=i;
    } else if(c>='a'&&c<='z') out->energy[i]=food[c-'a'];
    i++;
  }
  i=0;
  while(i<extras) {
    int x=extraTile[i]%96,y=extraTile[i]/96;
    if(x>=width || y>=height) { antWorld_free(out); snprintf(err,errsz,"food coordinates outside map"); return status_OUTOFBOUNDS; }
    out->energy[y*width+x]=extraFood[i]; i++;
  }
  if(out->queens[0]<0) { antWorld_free(out); snprintf(err,errsz,"missing starting position 0"); return status_BADCHAR; }
  return status_OK;
}
#endif
