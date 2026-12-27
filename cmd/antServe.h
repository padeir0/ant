#ifndef ANT_ANTSERVE_H
#define ANT_ANTSERVE_H
#include "../src/antWeb.h"
#include "antFiles.h"
#include <sys/socket.h>
#include <netinet/in.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <dirent.h>
#include <unistd.h>
#include <strings.h>
#include <signal.h>
#include <sys/time.h>

static inline void i_antServe_send(int fd,const void *data,size_t n) {
  const unsigned char *p=data; size_t written=0;
  while(written<n) {
    ssize_t count=send(fd,p+written,n-written,0);
    if(count<=0) return;
    written+=(size_t)count;
  }
}
static inline void i_antServe_response(int fd,int status,const char *type,const void *data,size_t n) {
  char header[500];
  int size=snprintf(header,sizeof header,"HTTP/1.1 %d %s\r\nContent-Type: %s\r\nContent-Length: %zu\r\nConnection: close\r\nCache-Control: no-store\r\nX-Content-Type-Options: nosniff\r\n\r\n",
    status,status==200?"OK":status==404?"Not Found":"Bad Request",type,n);
  if(size>0 && size<(int)sizeof header) i_antServe_send(fd,header,(size_t)size);
  i_antServe_send(fd,data,n);
}
static inline void i_antServe_text(int fd,int status,const char *text) {
  i_antServe_response(fd,status,"text/plain; charset=utf-8",text,strlen(text));
}
static inline void i_antServe_json(int fd,const char *text) {
  if(!text) { i_antServe_text(fd,400,"allocation failure"); return; }
  i_antServe_response(fd,200,"application/json",text,strlen(text));
}
/* Write to a new file in the confined directory, then replace the directory entry. */
static inline int i_antServe_writeAt(int dir,const char *name,const void *data,size_t n) {
  if(!antFiles_safeName(name)) return 0;
  char temp[80]; snprintf(temp,sizeof temp,".ant-tmp-%ld",(long)getpid());
  int fd=openat(dir,temp,O_WRONLY|O_CREAT|O_EXCL|O_NOFOLLOW,0600);
  if(fd<0) return 0;
  const unsigned char *p=data; size_t size=0;
  while(size<n) {
    ssize_t count=write(fd,p+size,n-size);
    if(count<=0) break;
    size+=(size_t)count;
  }
  int closed=close(fd);
  int ok=size==n&&!closed&&!renameat(dir,temp,dir,name);
  if(!ok) unlinkat(dir,temp,0);
  return ok;
}
static inline void i_antServe_saveColony(int fd,const char *payload) {
  AntJsonReader reader={payload,0};
  AntWebColony def={0}; Config config; antConfig_init(&config,antConfig_MAP_RICH_CAVE,NULL);
  char err[512]="invalid colony"; Colony c={0};
  int ok=antWeb_readDefs(&reader,&def)&&antFiles_safeName(def.id);
  antJson_ws(&reader); ok=ok&&!*reader.p;
  int i=0;
  while(ok && i<def.count) {
    const char *file=def.files[i++].file;
    size_t n=strlen(file);
    ok=antFiles_safeName(file)&&n>4&&!strcmp(file+n-4,".ant");
  }
  if(ok) ok=antWeb_compile(&def,&config,err,sizeof err,&c)==status_OK;
  if(ok) {
    int root=open("colonies",O_RDONLY|O_DIRECTORY|O_NOFOLLOW);
    if(root<0) ok=0;
    else {
      if(mkdirat(root,def.id,0700) && errno!=EEXIST) ok=0;
      int dir=ok?openat(root,def.id,O_RDONLY|O_DIRECTORY|O_NOFOLLOW):-1;
      if(dir<0) ok=0;
      else {
        AntBuffer manifest={0}; antJson_text(&manifest,"{\"id\":"); antJson_string(&manifest,def.id);
        antJson_text(&manifest,",\"name\":"); antJson_string(&manifest,def.id);
        antJson_text(&manifest,",\"queen\":"); antJson_string(&manifest,def.queen);
        antJson_text(&manifest,",\"files\":["); i=0;
        while(ok && i<def.count) {
          if(i) antJson_text(&manifest,",");
          antJson_string(&manifest,def.files[i].file);
          ok=i_antServe_writeAt(dir,def.files[i].file,def.files[i].source,strlen(def.files[i].source)); i++;
        }
        antJson_text(&manifest,"]}\n");
        if(ok) ok=!manifest.failed&&i_antServe_writeAt(dir,"colony.json",manifest.data,manifest.size);
        antJson_free(&manifest); close(dir);
      }
      close(root);
    }
    if(!ok) snprintf(err,sizeof err,"could not save colony inside repository");
  }
  antAsm_free(&c); antWeb_freeDefs(&def);
  if(ok) i_antServe_json(fd,"{\"saved\":true}"); else i_antServe_text(fd,400,err);
}
static inline void i_antServe_saveMap(int fd,const char *payload) {
  AntJsonReader r={payload,0}; char *name=NULL,*source=NULL,err[256]="invalid map";
  int ok=antJson_take(&r,'[')&&(name=antJson_readString(&r))&&antJson_take(&r,',')&&(source=antJson_readString(&r))&&antJson_take(&r,']');
  antJson_ws(&r); ok=ok&&!*r.p&&antFiles_safeName(name);
  size_t n=name?strlen(name):0;
  if(ok) ok=n>7&&!strcmp(name+n-7,".antmap");
  if(ok) {
    World w; AntMapInfo info;
    ok=antMap_parse(stdAlloc_new(),source,err,sizeof err,&info,&w)==status_OK;
    if(ok) { antWorld_free(&w); int root=open("maps",O_RDONLY|O_DIRECTORY|O_NOFOLLOW);
      ok=root>=0&&i_antServe_writeAt(root,name,source,strlen(source)); if(root>=0) close(root); }
  }
  free(name); free(source);
  if(ok) i_antServe_json(fd,"{\"saved\":true}"); else i_antServe_text(fd,400,err);
}
static inline void i_antServe_assets(int fd) {
  AntBuffer b={0}; antJson_text(&b,"{\"colonies\":{");
  DIR *dir; int first=1;
  const char *roots[]={"colonies","maps/campaign/colonies","examples"}; int rootIndex=0;
  Config cfg; antConfig_init(&cfg,antConfig_MAP_RICH_CAVE,NULL);
  while(rootIndex<3) {
    const char *root=roots[rootIndex++]; dir=opendir(root); if(!dir) continue;
    struct dirent *e;
    while((e=readdir(dir))) {
      if(e->d_name[0]!='.' && antFiles_safeName(e->d_name)) {
        char path[512],err[512]; snprintf(path,sizeof path,"%s/%s",root,e->d_name);
        struct stat st;
        if(!lstat(path,&st)&&S_ISDIR(st.st_mode)) {
          Colony c;
          if(!colony_load(&c,path,&cfg,err,sizeof err)) {
            if(!first) antJson_text(&b,",");
            first=0;
            antJson_string(&b,c.id); antJson_text(&b,":["); antJson_string(&b,c.id);
            antJson_text(&b,","); antJson_string(&b,c.classes[c.queen].name); int i=0;
            while(i<c.nclasses) {
              antJson_text(&b,","); antJson_string(&b,c.classes[i].file);
              antJson_text(&b,","); antJson_string(&b,c.classes[i].source); i++;
            }
            antJson_text(&b,"]"); antAsm_free(&c);
          }
        }
      }
    }
    closedir(dir);
  }
  antJson_text(&b,"},\"maps\":{"); dir=opendir("maps"); first=1;
  if(dir) {
    struct dirent *e;
    while((e=readdir(dir))) {
      size_t n=strlen(e->d_name);
      if(n>7&&!strcmp(e->d_name+n-7,".antmap")&&antFiles_safeName(e->d_name)) {
        char path[512]; snprintf(path,sizeof path,"maps/%s",e->d_name); struct stat st;
        if(!lstat(path,&st)&&S_ISREG(st.st_mode)) {
          char *source=antFiles_read(path,2000000);
          if(source) {
            if(!first) antJson_text(&b,",");
            first=0;
            antJson_string(&b,e->d_name); antJson_text(&b,":"); antJson_string(&b,source); free(source);
          }
        }
      }
    }
    closedir(dir);
  }
  int i=1;
  while(i<=14) {
    char path[64],name[32]; snprintf(path,sizeof path,"maps/campaign/%02d.antmap",i); snprintf(name,sizeof name,"campaign/%02d.antmap",i);
    char *s=antFiles_read(path,2000000);
    if(s) { if(!first) antJson_text(&b,",");
            first=0; antJson_string(&b,name); antJson_text(&b,":"); antJson_string(&b,s); free(s); }
    i++;
  }
  antJson_text(&b,"},\"campaign\":");
  char *manifest=antFiles_read("maps/campaign/manifest.txt",65536);
  antJson_string(&b,manifest?manifest:""); free(manifest);
  antJson_text(&b,",\"opcodes\":["); i=0;
  while(i<antConfig_OP_COUNT) { if(i) antJson_text(&b,","); antJson_string(&b,antConfig_opName(i++)); }
  antJson_text(&b,"]}");
  if(!b.failed) i_antServe_json(fd,(const char*)b.data); else i_antServe_text(fd,400,"allocation failure");
  antJson_free(&b);
}
static inline void i_antServe_client(int fd,int port,AntWeb *web) {
  struct timeval timeout={3,0}; setsockopt(fd,SOL_SOCKET,SO_RCVTIMEO,&timeout,sizeof timeout);
  AntBuffer in={0}; char data[8192]; char *split=NULL;
  while(!split && in.size<16384 && !in.failed) {
    ssize_t n=recv(fd,data,sizeof data,0); if(n<=0) break;
    antJson_append(&in,data,(size_t)n); split=in.data?strstr((char*)in.data,"\r\n\r\n"):NULL;
  }
  if(!split || in.failed) { i_antServe_text(fd,400,"invalid request"); antJson_free(&in); return; }
  size_t headerLen=(size_t)(split-(char*)in.data)+4;
  *split=0;
  char method[16],path[256],version[32],host[100],origin[120];
  snprintf(host,sizeof host,"127.0.0.1:%d",port); snprintf(origin,sizeof origin,"http://%s",host);
  char *line=(char*)in.data,*next=strstr(line,"\r\n"); int ok=next!=NULL,hasHost=0;
  if(next) *next=0;
  if(!ok || sscanf(line,"%15s %255s %31s",method,path,version)!=3 || strcmp(version,"HTTP/1.1")) ok=0;
  size_t length=0; int hasLength=0;
  line=next?next+2:NULL;
  while(ok && line && *line) {
    next=strstr(line,"\r\n"); if(next) *next=0;
    char *colon=strchr(line,':');
    if(!colon) ok=0;
    else {
      *colon++=0; while(*colon==' '||*colon=='\t') colon++;
      if(!strcasecmp(line,"Host")) { ok=!hasHost&&!strcmp(colon,host); hasHost=1; }
      else if(!strcasecmp(line,"Origin")) ok=!strcmp(colon,origin);
      else if(!strcasecmp(line,"Transfer-Encoding")) ok=0;
      else if(!strcasecmp(line,"Content-Length")) {
        char *end; unsigned long value=strtoul(colon,&end,10);
        ok=!hasLength&&*colon&&!*end&&value<=8000000; length=(size_t)value; hasLength=1;
      }
    }
    line=next?next+2:NULL;
  }
  if(!ok || !hasHost || (strcmp(method,"GET")&&strcmp(method,"POST"))) {
    i_antServe_text(fd,400,"invalid host, origin or request"); antJson_free(&in); return;
  }
  while(in.size-headerLen<length && !in.failed) {
    ssize_t n=recv(fd,data,sizeof data,0); if(n<=0) break;
    antJson_append(&in,data,(size_t)n);
  }
  if(in.failed || in.size-headerLen<length) { i_antServe_text(fd,400,"incomplete request"); antJson_free(&in); return; }
  in.data[headerLen+length]=0; const char *body=(char*)in.data+headerLen;
  if(!strcmp(method,"POST")) {
    if(!strcmp(path,"/api/start")) i_antServe_json(fd,antWeb_start(web,body));
    else if(!strcmp(path,"/api/step")) {
      char *end; long n=strtol(body,&end,10);
      if(!*body||*end||n<0||n>10000) i_antServe_text(fd,400,"invalid step");
      else i_antServe_json(fd,antWeb_step(web,(int)n));
    } else if(!strcmp(path,"/api/save-colony")) i_antServe_saveColony(fd,body);
    else if(!strcmp(path,"/api/save-map")) i_antServe_saveMap(fd,body);
    else i_antServe_text(fd,404,"not found");
  } else if(!strcmp(path,"/api/assets")) i_antServe_assets(fd);
  else {
    // Static GET routes match only the pathname. The browser retains the
    // query (e.g. sandbox.html?map=foo.antmap) for client-side selection.
    // API methods/routes above still require an exact request target.
    char *query=strchr(path,'?'); if(query) *query=0;
    const char *file=NULL,*type=NULL;
    if(!strcmp(path,"/")||!strcmp(path,"/index.html")) { file="index.html"; type="text/html; charset=utf-8"; }
    else if(!strcmp(path,"/sandbox.html")) { file="sandbox.html"; type="text/html; charset=utf-8"; }
    else if(!strcmp(path,"/campaign.html")) { file="campaign.html"; type="text/html; charset=utf-8"; }
    else if(!strcmp(path,"/maps.html")) { file="maps.html"; type="text/html; charset=utf-8"; }
    else if(!strcmp(path,"/tutorial.html")) { file="tutorial.html"; type="text/html; charset=utf-8"; }
    else if(!strcmp(path,"/web/tutorial.css")) { file="web/tutorial.css"; type="text/css"; }
    else if(!strcmp(path,"/web/tutorial.js")) { file="web/tutorial.js"; type="text/javascript"; }
    else if(!strcmp(path,"/web/tutorial-lessons.js")) { file="web/tutorial-lessons.js"; type="text/javascript"; }
    else if(!strcmp(path,"/web/tutorial-demo.js")) { file="web/tutorial-demo.js"; type="text/javascript"; }
    else if(!strcmp(path,"/web/i18n.js")) { file="web/i18n.js"; type="text/javascript"; }
    else if(!strcmp(path,"/web/workspace.js")) { file="web/workspace.js"; type="text/javascript"; }
    else if(!strcmp(path,"/web/debugger.js")) { file="web/debugger.js"; type="text/javascript"; }
    else if(!strcmp(path,"/web/map.js")) { file="web/map.js"; type="text/javascript"; }
    else if(!strcmp(path,"/web/docs.js")) { file="web/docs.js"; type="text/javascript"; }
    else if(!strcmp(path,"/web/style.css")) { file="web/style.css"; type="text/css"; }
    else if(!strcmp(path,"/web/app.js")) { file="web/app.js"; type="text/javascript"; }
    else if(!strcmp(path,"/web/assets.js")) { file="web/assets.js"; type="text/javascript"; }
    else if(!strcmp(path,"/web/engine.js")) { file="web/engine.js"; type="text/javascript"; }
    if(file) {
      char *s=antFiles_read(file,20000000);
      if(s) { i_antServe_response(fd,200,type,s,strlen(s)); free(s); }
      else i_antServe_text(fd,404,"not found");
    } else i_antServe_text(fd,404,"not found");
  }
  antJson_free(&in);
}
static inline int antServe_command(int argc,char **argv) {
  int port=8080;
  if(argc==4 && !strcmp(argv[2],"--port")) {
    char *end; long n=strtol(argv[3],&end,10);
    if(*end || n<1024 || n>65535) return 2;
    port=(int)n;
  } else if(argc!=2) return 2;
  int sock=socket(AF_INET,SOCK_STREAM,0),yes=1;
  if(sock<0) return 2;
  setsockopt(sock,SOL_SOCKET,SO_REUSEADDR,&yes,sizeof yes);
  struct sockaddr_in addr={0}; addr.sin_family=AF_INET; addr.sin_addr.s_addr=htonl(INADDR_LOOPBACK); addr.sin_port=htons((uint16_t)port);
  if(bind(sock,(struct sockaddr*)&addr,sizeof addr)||listen(sock,16)) { perror("serve"); close(sock); return 2; }
  signal(SIGPIPE,SIG_IGN); AntWeb web={0};
  printf("Ant: http://127.0.0.1:%d\n",port); fflush(stdout);
  while(1) {
    int client=accept(sock,NULL,NULL);
    if(client<0) { if(errno==EINTR) { /* retry */ } else break; }
    else { i_antServe_client(client,port,&web); close(client); }
  }
  antWeb_clear(&web); close(sock); return 0;
}
#endif
