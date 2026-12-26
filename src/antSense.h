/*
MIT License
Copyright 2025 Artur Iure Vianna Fernandes
See the LICENSE file for more information.
*/
#ifndef ANT_ANTSENSE_H
#define ANT_ANTSENSE_H
#include "antWorld.h"
#include "antAsm.h"

typedef struct { double food, tag, mark, ttl; } TileSense;

/* occupantTeam is -1 for an empty tile. */
static inline TileSense antSense_tile(const World *w,int tile,int team,int occupantTeam,int cycle) {
  TileSense out={0,4,antConfig_EMPTY,0};
  if(tile<0 || tile>=w->n) return out;
  out.food=w->energy[tile];
  out.tag=w->blocked[tile] ? (w->blocked[tile]==2?5:3) :
      occupantTeam<0?0:occupantTeam==team?1:2;
  if(w->marks[tile]!=antConfig_EMPTY && w->expiry[tile]>cycle) {
    out.mark=w->marks[tile]; out.ttl=w->expiry[tile]-cycle;
  }
  return out;
}
static inline double antSense_value(TileSense t,int kind) {
  switch(kind) {
    case antAsm_V_NENERGY: return t.food;
    case antAsm_V_NTAGS: return t.tag;
    case antAsm_V_NMARK: return t.mark;
    case antAsm_V_NTTL: return t.ttl;
    case antAsm_V_NOBSTACLE: return t.tag>=3?t.tag:0;
    case antAsm_V_NFRIEND: return t.tag==1;
    case antAsm_V_NENEMY: return t.tag==2;
    default: return 0;
  }
}
static inline int antSense_square(int x,int y,int xx,int yy) {
  int dx=abs(x-xx),dy=abs(y-yy);
  return dx>dy?dx:dy;
}
/* Breadth-first distances for queries. The starting tile is always allowed. */
static inline void antSense_paths(const World *w,int start,int antsBlock,int *dist) {
  int queue[antWorld_MAXTILES],head=0,tail=0,i=0;
  while(i<w->n) dist[i++]=-1;
  if(start<0 || start>=w->n) return;
  dist[start]=0; queue[tail++]=start;
  while(head<tail) {
    int tile=queue[head++],dx=-1,dy=-1;
    while(dy<=1) {
      int next=antWorld_index(w,tile%w->width+dx,tile/w->width+dy);
      if(next>=0 && dist[next]<0 && !w->blocked[next] && (!antsBlock || w->occupied[next]<0)) {
        dist[next]=dist[tile]+1; queue[tail++]=next;
      }
      if(++dx>1) { dx=-1; dy++; }
    }
  }
}
#endif
