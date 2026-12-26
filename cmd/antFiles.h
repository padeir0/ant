/*
MIT License
Copyright 2025 Artur Iure Vianna Fernandes
See the LICENSE file for more information.
*/
#ifndef ANT_ANTFILES_H
#define ANT_ANTFILES_H
#include "../src/antAsm.h"
#include "../src/antJson.h"
#include <errno.h>

static inline char *antFiles_read(const char *path,size_t max) {
  FILE *f=fopen(path,"rb");
  if(!f) return NULL;
  AntBuffer b={0}; unsigned char data[8192]; size_t n;
  while((n=fread(data,1,sizeof data,f))>0 && !b.failed) {
    if(n>max-b.size) b.failed=1;
    else antJson_append(&b,data,n);
  }
  int failed=b.failed || ferror(f);
  fclose(f);
  if(failed) { antJson_free(&b); return NULL; }
  antJson_append(&b,"",0);
  return (char *)b.data;
}
static inline int antFiles_write(const char *path,const void *data,size_t len) {
  FILE *f=strcmp(path,"-")?fopen(path,"wb"):stdout;
  if(!f) return 0;
  int ok=fwrite(data,1,len,f)==len;
  if(f!=stdout && fclose(f)) ok=0;
  return ok;
}
static inline int antFiles_safeName(const char *s) {
  if(!s || !*s || !strcmp(s,".") || !strcmp(s,"..")) return 0;
  const unsigned char *p=(const unsigned char *)s;
  while(*p) { if(!isalnum(*p) && *p!='_' && *p!='-' && *p!='.') return 0; p++; }
  return 1;
}
static inline int colony_load(Colony *out,const char *dir,const Config *cfg,char *err,size_t errsz) {
  char path[4096];
  if(snprintf(path,sizeof path,"%s/colony.json",dir)>=(int)sizeof path) return -1;
  char *json=antFiles_read(path,500000);
  if(!json) { snprintf(err,errsz,"cannot read %s",path); return -1; }
  char *id=NULL,*name=NULL,*queen=NULL;
  SourceFile files[64]={{0}};
  int n=0,ok=0;
  AntJsonReader r={json,0};
  if(antJson_take(&r,'{')) {
    antJson_ws(&r);
    while(!r.failed && *r.p!='}') {
      char *key=antJson_readString(&r);
      if(!key || !antJson_take(&r,':')) { free(key); break; }
      if(!strcmp(key,"files")) {
        if(n || !antJson_take(&r,'[')) r.failed=1;
        else {
          antJson_ws(&r);
          while(!r.failed && *r.p!=']') {
            char *file=antJson_readString(&r);
            if(!file || n>=64 || !antFiles_safeName(file)) { free(file); r.failed=1; break; }
            files[n++].file=file;
            antJson_ws(&r);
            if(*r.p!=']' && !antJson_take(&r,',')) break;
          }
          antJson_take(&r,']');
        }
      } else {
        char *v=antJson_readString(&r);
        if(!v) r.failed=1;
        else if(!strcmp(key,"id") && !id) id=v;
        else if(!strcmp(key,"name") && !name) name=v;
        else if(!strcmp(key,"queen") && !queen) queen=v;
        else free(v);
      }
      free(key);
      antJson_ws(&r);
      if(*r.p!='}' && !antJson_take(&r,',')) break;
    }
    antJson_take(&r,'}'); antJson_ws(&r);
  }
  if(!r.failed && !*r.p && id && queen && n>0 && n<=cfg->maxClasses) {
    int i=0;
    while(i<n) {
      int count=snprintf(path,sizeof path,"%s/%s",dir,files[i].file);
      if(count<0 || count>=(int)sizeof path) break;
      files[i].source=antFiles_read(path,500000);
      if(!files[i].source) break;
      i++;
    }
    if(i==n) ok=antAsm_compile(stdAlloc_new(),cfg,id,name?name:id,queen,files,n,err,errsz,out)==status_OK;
    else snprintf(err,errsz,"cannot read class file %s",path);
  } else snprintf(err,errsz,"%s: invalid colony manifest",dir);
  int i=0;
  while(i<n) { free((void *)files[i].file); free((void *)files[i].source); i++; }
  free(json); free(id); free(name); free(queen);
  return ok?0:-1;
}
#endif
