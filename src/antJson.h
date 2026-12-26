/*
MIT License
Copyright 2025 Artur Iure Vianna Fernandes
See the LICENSE file for more information.
*/
#ifndef ANT_ANTJSON_H
#define ANT_ANTJSON_H
#include "antConfig.h"
#include <stdarg.h>
#include <ctype.h>

/* Bounded growable buffer: common writer for reports, snapshots and UI. */
typedef struct { unsigned char *data; size_t size,capacity; int failed; } AntBuffer;
static inline void antJson_free(AntBuffer *b) { free(b->data); memset(b,0,sizeof *b); }
static inline int antJson_append(AntBuffer *b,const void *data,size_t n) {
  if(b->failed || n>SIZE_MAX-b->size-1) { b->failed=1; return 0; }
  size_t need=b->size+n+1;
  if(need>b->capacity) {
    size_t cap=b->capacity?b->capacity:256;
    while(cap<need && cap<=SIZE_MAX/2) cap*=2;
    if(cap<need) cap=need;
    void *p=realloc(b->data,cap);
    if(!p) { b->failed=1; return 0; }
    b->data=p; b->capacity=cap;
  }
  if(n) memcpy(b->data+b->size,data,n);
  b->size+=n; b->data[b->size]=0; return 1;
}
static inline void antJson_text(AntBuffer *b,const char *text) { antJson_append(b,text,strlen(text)); }
static inline void antJson_format(AntBuffer *b,const char *format,...) {
  va_list args;
  va_start(args,format);
  char local[256];
  int n=vsnprintf(local,sizeof local,format,args);
  va_end(args);
  if(n<0) { b->failed=1; return; }
  if((size_t)n<sizeof local) { antJson_append(b,local,(size_t)n); return; }
  char *p=malloc((size_t)n+1);
  if(!p) { b->failed=1; return; }
  va_start(args,format); vsnprintf(p,(size_t)n+1,format,args); va_end(args);
  antJson_append(b,p,(size_t)n); free(p);
}
static inline void antJson_string(AntBuffer *b,const char *s) {
  antJson_text(b,"\"");
  const unsigned char *p=(const unsigned char *)s;
  while(*p) {
    if(*p=='"' || *p=='\\') { antJson_text(b,"\\"); antJson_append(b,p,1); }
    else if(*p<32) antJson_format(b,"\\u%04x",(unsigned)*p);
    else antJson_append(b,p,1);
    p++;
  }
  antJson_text(b,"\"");
}
typedef struct { const char *p; int failed; } AntJsonReader;
static inline void antJson_ws(AntJsonReader *r) { while(isspace((unsigned char)*r->p)) r->p++; }
static inline int antJson_take(AntJsonReader *r,char ch) {
  antJson_ws(r);
  if(*r->p!=ch) { r->failed=1; return 0; }
  r->p++; return 1;
}
static inline int i_antJson_hex(char c) {
  if(c>='0' && c<='9') return c-'0';
  if(c>='a' && c<='f') return c-'a'+10;
  if(c>='A' && c<='F') return c-'A'+10;
  return -1;
}
static inline unsigned i_antJson_code(AntJsonReader *r) {
  unsigned code=0; int i=0;
  while(i<4) {
    int k=i_antJson_hex(*r->p);
    if(k<0) { r->failed=1; return 0; }
    r->p++; code=code*16+(unsigned)k; i++;
  }
  return code;
}
static inline void i_antJson_utf8(AntBuffer *b,unsigned code) {
  unsigned char result[4]; size_t n;
  if(code<=0x7f) { result[0]=(unsigned char)code; n=1; }
  else if(code<=0x7ff) { result[0]=(unsigned char)(0xc0|(code>>6)); result[1]=(unsigned char)(0x80|(code&63)); n=2; }
  else if(code<=0xffff) { result[0]=(unsigned char)(0xe0|(code>>12)); result[1]=(unsigned char)(0x80|((code>>6)&63)); result[2]=(unsigned char)(0x80|(code&63)); n=3; }
  else { result[0]=(unsigned char)(0xf0|(code>>18)); result[1]=(unsigned char)(0x80|((code>>12)&63)); result[2]=(unsigned char)(0x80|((code>>6)&63)); result[3]=(unsigned char)(0x80|(code&63)); n=4; }
  antJson_append(b,result,n);
}
static inline char *antJson_readString(AntJsonReader *r) {
  if(!antJson_take(r,'"')) return NULL;
  AntBuffer b={0};
  while(*r->p && *r->p!='"' && !r->failed && !b.failed) {
    unsigned char ch=(unsigned char)*r->p++;
    if(ch<32) r->failed=1;
    else if(ch=='\\') {
      ch=(unsigned char)*r->p;
      if(!ch) r->failed=1;
      else {
        r->p++;
        switch(ch) {
          case '"': case '\\': case '/': antJson_append(&b,&ch,1); break;
          case 'n': antJson_text(&b,"\n"); break;
          case 'r': antJson_text(&b,"\r"); break;
          case 't': antJson_text(&b,"\t"); break;
          case 'b': antJson_text(&b,"\b"); break;
          case 'f': antJson_text(&b,"\f"); break;
          case 'u': {
            unsigned code=i_antJson_code(r);
            if(code>=0xd800 && code<=0xdbff && !r->failed) {
              if(r->p[0]!='\\' || r->p[1]!='u') { r->failed=1; break; }
              r->p+=2;
              unsigned low=i_antJson_code(r);
              if(low<0xdc00 || low>0xdfff) { r->failed=1; break; }
              code=0x10000+(code-0xd800)*1024+low-0xdc00;
            }
            if(!code || (code>=0xd800 && code<=0xdfff)) r->failed=1;
            else i_antJson_utf8(&b,code);
            break;
          }
          default: r->failed=1;
        }
      }
    } else antJson_append(&b,&ch,1);
  }
  if(!antJson_take(r,'"') || b.failed || r->failed) { antJson_free(&b); return NULL; }
  antJson_append(&b,"",0);
  return (char *)b.data;
}
#endif
