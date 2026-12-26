/*
MIT License
Copyright 2025 Artur Iure Vianna Fernandes
See the LICENSE file for more information.
*/
#ifndef ANT_ANTCAMPAIGN_H
#define ANT_ANTCAMPAIGN_H
#include "antEngine.h"
#define antCampaign_LEVELS 14
static inline int antCampaign_passed(const Sim *s) {
  return s->over && !s->failed && !s->faults && s->winner==0 &&
      s->colony[0]->classes[s->colony[0]->queen].size==16000;
}
static inline int antCampaign_unlocked(int cleared,int level) {
  return cleared>=0 && cleared<=antCampaign_LEVELS && level>=1 &&
      level<=antCampaign_LEVELS && level<=cleared+1;
}
#endif
