/* Command line: sampled/exhaustive tournament, match, check. */
#define _POSIX_C_SOURCE 200809L
#include "antFiles.h"
#include "antRecord.h"
#include "../src/antMap.h"
#include "antCampaignCmd.h"
#include "antServe.h"
#include "antTune.h"
#include <dirent.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define MAX_COLONIES 128
#define MAX_SEEDS 1024

typedef struct { int a, b, map, seed, seat; Result r; char err[200]; uint32_t mapHash; AntBuffer timeline; } Game;
static Colony g_ant_colonies[MAX_COLONIES];
static int g_ant_ncolonies;
static const char *g_ant_seeds[MAX_SEEDS];
static char *g_ant_generatedSeeds[MAX_SEEDS];
#define MAX_MAPS 64
static int g_ant_nseeds, g_ant_nmaps;
static const char *g_ant_maps[MAX_MAPS];
static char *g_ant_mapSources[MAX_MAPS];
static const char *g_ant_jsonPath,*g_ant_reportPath,*g_ant_snapPath;
static int g_ant_timelineEvery,g_ant_matchSeat;
static AntRecordConfig g_ant_recording={antSnap_STATE|antSnap_QUEUES,1000,0,1000000,1000,""};
static int g_ant_jsonStdout;
static int g_ant_sampled, g_ant_opponentsRequested, g_ant_opponentsEffective, g_ant_pairCount;
static const char *g_ant_pairingSeed, *g_ant_focus;
static AntBuffer g_ant_command;
static Overrides g_ant_overrides;
static Config g_ant_base;
static Game *g_ant_games;
static int g_ant_ngames, g_ant_nextGame, g_ant_doneGames;
static pthread_mutex_t g_ant_lock = PTHREAD_MUTEX_INITIALIZER;

static void die(const char *msg, const char *what) {
  fprintf(stderr, "ant: %s%s%s\n", msg, what ? ": " : "", what ? what : "");
  exit(2);
}
static void usage(void) {
  puts("Usage:\n"
       "  ant tournament [options] [COLONY_DIR...]\n"
       "  ant exaustive-tournament [options] [COLONY_DIR...]\n"
       "  ant match      [options] COLONY_A COLONY_B\n"
       "  ant check      COLONY_DIR...\n\n"
       "  ant tune COLONY --map MAP [--opponent COLONY] [--seeds S1,S2 | --rounds N [--prefix TEXT]] [--cycles N] [--max-evals N] [--out NEW_DIR]\n"
       "With no COLONY_DIR, the tournament uses every folder in ./colonies\n"
       "(or the colonies/ folder next to the executable).\n\n"
       "Options:\n"
       "  --maps LIST      rich-cave,desert,maze (default: all; match: rich-cave)\n"
       "  --seeds LIST     comma-separated seeds (default: competitive-holdout-v1,competitive-holdout-v2)\n"
       "  --rounds N       use N generated seeds instead: PREFIX-1 ... PREFIX-N (tune: 1–64)\n"
       "  --prefix TEXT    prefix for --rounds (default: round; tune: tune)\n"
       "  --cycles N       cycle limit (default: 32000)\n"
       "  --jobs N         worker threads (default: all CPUs)\n"
       "  --focus ID       only play games involving this colony\n"
       "  --opponents N    sampled tournament only: max distinct rivals per colony (default: 4)\n"
       "  --pairing-seed S sampled tournament only: reproducible opponent selection (default: league-v1)\n"
       "  --csv FILE       write one row per game\n"
       "  --set KEY=VALUE  override a rule, e.g. costs.move=5, limits.maxAnts=128\n"
       "  --progress N     match: print the state every N cycles\n"
       "  --json FILE      JSON summary (- for stdout)\n"
       "  --report FILE    ranked Markdown tournament report\n"
       "  --seat 0|1       match seating\n"
       "  --timeline N     team aggregates every N cycles\n"
       "  --snap FILE      binary snapshots for one match\n"
       "  --record-config FILE   key=value recording configuration\n"
       "  --every N        snapshot frequency (0: replay only)\n"
       "  --debug          record debug events\n"
       "  --sections LIST  state,queues,debug (or none)\n"
       "  --cycles-range A:B  optional snapshot window\n"
       "  --ants SELECT    team:N, class:NAME, id:N\n"
       "  --quiet          no progress counter");
}

static void load(const char *dir) {
  char err[5000];
  if (g_ant_ncolonies >= MAX_COLONIES) die("too many colonies", NULL);
  if (colony_load(&g_ant_colonies[g_ant_ncolonies], dir, &g_ant_base, err, sizeof err)) die(err, NULL);
  {
    int i = 0;
    while (i < g_ant_ncolonies) {
      if (!strcmp(g_ant_colonies[i].id, g_ant_colonies[g_ant_ncolonies].id)) die("duplicate colony id", g_ant_colonies[i].id);
      i++;
    }
  }
  g_ant_ncolonies++;
}
static int by_name(const void *a, const void *b) { return strcmp(*(char *const *)a, *(char *const *)b); }
static void load_all(const char *argv0) {
  char root[4096] = "colonies";
  DIR *d = opendir(root);
  if (!d) {
    const char *slash = strrchr(argv0, '/');
    if (slash) snprintf(root, sizeof root, "%.*s/colonies", (int)(slash - argv0), argv0);
    d = opendir(root);
  }
  if (!d) die("no colonies/ folder found; pass colony folders explicitly", NULL);
  char *names[MAX_COLONIES];
  int n = 0;
  {
    struct dirent *e;
    while ((e = readdir(d))) {
      char path[8192];
      struct stat st;
      snprintf(path, sizeof path, "%s/%s/colony.json", root, e->d_name);
      if (e->d_name[0] != '.' && !stat(path, &st) && n < MAX_COLONIES) {
        path[strlen(path) - strlen("/colony.json")] = 0;
        names[n++] = strdup(path);
      }
    }
  }
  closedir(d);
  qsort(names, (size_t)n, sizeof *names, by_name);
  {
    int i = 0;
    while (i < n) {
      load(names[i]); free(names[i]);
      i++;
    }
  }
}

static void print_state(const Sim *s, const Colony *a, const Colony *b) {
  Result r;
  antEngine_result(s, &r);
  printf("cycle %6d | %s: %d/%d awake, %.0f energy | %s: %d/%d awake, %.0f energy\n", r.cycles,
         a->id, r.awake[0], r.count[0], r.energy[0], b->id, r.awake[1], r.count[1], r.energy[1]);
}

static void collect_timeline(Game *g,const Sim *s) {
  if(!g_ant_timelineEvery) return;
  Result r; antEngine_result(s,&r);
  if(g->timeline.size) antJson_text(&g->timeline,",");
  antJson_format(&g->timeline,"{\"cycle\":%d,\"teams\":[{\"energy\":%.17g,\"ants\":%d,\"awake\":%d},{\"energy\":%.17g,\"ants\":%d,\"awake\":%d}]}",
      r.cycles,r.energy[0],r.count[0],r.awake[0],r.energy[1],r.count[1],r.awake[1]);
}
static void play(Game *g, int progress) {
  int preset=0;
  while(preset<antConfig_MAP_COUNT && strcmp(g_ant_maps[g->map],antConfig_mapName(preset))) preset++;
  Config c;
  antConfig_init(&c,preset<antConfig_MAP_COUNT?(MapType)preset:antConfig_MAP_RICH_CAVE,&g_ant_overrides);
  World w; int ok=0;
  if(preset<antConfig_MAP_COUNT) ok=!antWorld_generate(&w,&c,(MapType)preset,g_ant_seeds[g->seed]);
  else {
    AntMapInfo info;
    ok=antMap_parse(stdAlloc_new(),g_ant_mapSources[g->map],g->err,sizeof g->err,&info,&w)==status_OK;
    if(ok) {
      c.width=w.width;c.height=w.height;
      if(info.cycles) {
        int i=0,override=0;
        while(i<g_ant_overrides.count) { if(g_ant_overrides.items[i++].offset==offsetof(Config,maxCycles)) override=1; }
        if(!override) c.maxCycles=info.cycles;
      }
      if(w.queens[1]<0) { antWorld_free(&w); snprintf(g->err,sizeof g->err,"duel map needs two starts"); ok=0; }
    }
  }
  if(!ok) { if(!g->err[0]) snprintf(g->err,sizeof g->err,"cannot create world"); g->r.winner=-1; return; }
  g->mapHash=antReport_worldHash(&w);
  Sim *s=antEngine_new(stdAlloc_new(),&g_ant_colonies[g->a],&g_ant_colonies[g->b],&c,w,g_ant_seeds[g->seed],g->err,sizeof g->err);
  if(!s) { g->r.winner=-1; return; }
  AntRecorder recorder={0};
  if(g_ant_snapPath) {
    if(!antRecord_start(&recorder,g_ant_snapPath,s,g_ant_maps[g->map],g_ant_seeds[g->seed],g->seat,&g_ant_recording)) {
      snprintf(g->err,sizeof g->err,"cannot write snapshot"); if(recorder.file) antRecord_end(&recorder); antEngine_free(s); return;
    }
    antRecord_state(&recorder,s,1);
  }
  collect_timeline(g,s);
  while(antEngine_tick(s)) {
    if(progress && s->cycle%progress==0 && !g_ant_jsonStdout) print_state(s,&g_ant_colonies[g->a],&g_ant_colonies[g->b]);
    if(g_ant_snapPath) antRecord_state(&recorder,s,s->over);
    if(g_ant_timelineEvery && (s->over || s->cycle%g_ant_timelineEvery==0)) collect_timeline(g,s);
  }
  if(g_ant_snapPath) { antRecord_state(&recorder,s,1); if(!antRecord_end(&recorder)) snprintf(g->err,sizeof g->err,"snapshot write failed"); }
  if(s->failed || g->timeline.failed) snprintf(g->err,sizeof g->err,"simulation allocation failed");
  antEngine_result(s,&g->r);
  antEngine_free(s);
}
static int g_ant_quiet;
static void *worker(void *unused) {
  (void)unused;
  {
    while (1) {
      pthread_mutex_lock(&g_ant_lock);
      int i = g_ant_nextGame < g_ant_ngames ? g_ant_nextGame++ : -1;
      pthread_mutex_unlock(&g_ant_lock);
      if (i < 0) return NULL;
      play(&g_ant_games[i], 0);
      pthread_mutex_lock(&g_ant_lock);
      g_ant_doneGames++;
      if (!g_ant_quiet) { fprintf(stderr, "\r%d/%d games", g_ant_doneGames, g_ant_ngames); if (g_ant_doneGames == g_ant_ngames) fputc('\n', stderr); }
      pthread_mutex_unlock(&g_ant_lock);
    }
  }
}

typedef struct { int id, g_ant_games, win, draw, loss, military, resource; double points, share; } Row;
static int by_rank(const void *x, const void *y) {
  const Row *a = x, *b = y;
  double ap=g_ant_sampled?a->points*b->g_ant_games:a->points;
  double bp=g_ant_sampled?b->points*a->g_ant_games:b->points;
  if(ap!=bp) return ap>bp?-1:1;
  if (a->share != b->share) return a->share > b->share ? -1 : 1;
  return strcmp(g_ant_colonies[a->id].id, g_ant_colonies[b->id].id);
}
static void standings(FILE *out,int map, const char *title) {
  Row rows[MAX_COLONIES];
  int n = 0;
  {
    int c = 0;
    while (c < g_ant_ncolonies) {
      Row r = { c, 0, 0, 0, 0, 0, 0, 0, 0 };
      {
        int i = 0;
        while (i < g_ant_ngames) {
          Game *g = &g_ant_games[i];
          if(!(g->err[0] || (map >= 0 && g->map != map) || (g->a != c && g->b != c))) {
          int team = g->a == c ? 0 : 1;
          double total = g->r.energy[0] + g->r.energy[1];
          r.g_ant_games++;
          r.share += total ? g->r.energy[team] / total : .5;
          if (g->r.winner < 0) r.draw++;
          else if (g->r.winner != team) r.loss++;
          else { r.win++; if (!strcmp(g->r.victory, "military")) r.military++; else r.resource++; }
          }
          i++;
        }
      }
      if(r.g_ant_games) {
      r.points = r.win + .5 * r.draw; r.share /= r.g_ant_games;
      rows[n++] = r;
      }
      c++;
    }
  }
  qsort(rows, (size_t)n, sizeof *rows, by_rank);
  fprintf(out,"\n%s\n%3s %-20s %6s %5s %5s %5s %7s", title, "#", "colony", "games", "W", "D", "L", "points");
  if(g_ant_sampled) fprintf(out," %7s","score%");
  fprintf(out," %7s %5s %5s\n","energy%","mil","res");
  {
    int i = 0;
    while (i < n) {
      fprintf(out,"%3d %-20s %6d %5d %5d %5d %7.1f", i + 1, g_ant_colonies[rows[i].id].id, rows[i].g_ant_games,
      rows[i].win, rows[i].draw, rows[i].loss, rows[i].points);
      if(g_ant_sampled) fprintf(out," %7.1f",100*rows[i].points/rows[i].g_ant_games);
      fprintf(out," %7.1f %5d %5d\n",100*rows[i].share,rows[i].military,rows[i].resource);
      i++;
    }
  }
}

static void csv_field(FILE *f, const char *s) {
  if (!strpbrk(s, ",\"\n")) { fputs(s, f); return; }
  fputc('"', f);
  const char *p=s;
  {
    while (*p) {
      if (*p == '"') fputc('"', f);
      fputc(*p, f);
      p++;
    }
  }
  fputc('"', f);
}
static void write_csv(const char *path) {
  FILE *f = fopen(path, "w");
  if (!f) die("cannot write", path);
  fputs("a,b,map,seed,seat,cycles,winner,victory,energy_a,energy_b,awake_a,awake_b,count_a,count_b,"
        "spawns,kills,moves,harvested,transferred,stolen,fees,spawn_overhead,build_attempts,builds,faults,error\n", f);
  {
    int i = 0;
    while (i < g_ant_ngames) {
      Game *g = &g_ant_games[i];
      Result *r = &g->r;
      Metrics *m = &r->metrics;
      csv_field(f, g_ant_colonies[g->a].id); fputc(',', f); csv_field(f, g_ant_colonies[g->b].id);
      fprintf(f, ",%s,", g_ant_maps[g->map]); csv_field(f, g_ant_seeds[g->seed]);
      fprintf(f, ",%d,%d,", g->seat, r->cycles);
      csv_field(f, r->winner < 0 ? "" : g_ant_colonies[r->winner ? g->b : g->a].id);
      fprintf(f, ",%s,%.0f,%.0f,%d,%d,%d,%d,%.0f,%.0f,%.0f,%.0f,%.0f,%.0f,%.0f,%.0f,%.0f,%.0f,%ld,",
              g->err[0] ? "error" : r->victory, r->energy[0], r->energy[1], r->awake[0], r->awake[1], r->count[0], r->count[1],
              m->spawns, m->kills, m->moves, m->harvested, m->transferred, m->stolen, m->fees, m->spawnOverhead,
              m->buildAttempts, m->builds, r->faults);
      csv_field(f, g->err); fputc('\n', f);
      i++;
    }
  }
  if (fclose(f)) die("cannot write", path);
}

static void game_json(AntBuffer *out,const Game *g) {
  if(g->err[0]) {
    antJson_text(out,"{\"error\":"); antJson_string(out,g->err); antJson_text(out,"}"); return;
  }
  AntBuffer b={0};
  antReport_result(&b,&g->r,&g_ant_colonies[g->a],&g_ant_colonies[g->b],g_ant_maps[g->map],g_ant_seeds[g->seed],g->seat,g->mapHash);
  if(b.failed) out->failed=1;
  else {
    antJson_append(out,b.data,b.size-1);
    antJson_text(out,",\"rules\":[");
    int i=0;
    while(i<g_ant_overrides.count) {
      if(i) antJson_text(out,",");
      antJson_text(out,"{\"key\":"); antJson_string(out,g_ant_overrides.items[i].key);
      antJson_format(out,",\"value\":%.17g}",g_ant_overrides.items[i].value); i++;
    }
    antJson_text(out,"]");
    if(g_ant_timelineEvery) {
      antJson_text(out,",\"timeline\":["); antJson_append(out,g->timeline.data,g->timeline.size); antJson_text(out,"]");
    }
    antJson_text(out,"}");
  }
  antJson_free(&b);
}
static void write_json(void) {
  if(!g_ant_jsonPath) return;
  AntBuffer b={0};
  int i=0;
  if(g_ant_ngames==1) game_json(&b,&g_ant_games[0]);
  else {
    antJson_text(&b,"{\"schema\":2,\"engine\":\"" antReport_VERSION "\"");
    if(g_ant_sampled) {
      antJson_format(&b,",\"tournament\":{\"mode\":\"sampled\",\"opponentsRequested\":%d,\"opponentsEffective\":%d,\"pairs\":%d,\"pairingSeed\":",
          g_ant_opponentsRequested,g_ant_opponentsEffective,g_ant_pairCount);
      antJson_string(&b,g_ant_pairingSeed);
      antJson_text(&b,",\"focus\":");
      if(g_ant_focus) antJson_string(&b,g_ant_focus); else antJson_text(&b,"null");
      antJson_text(&b,"}");
    }
    antJson_text(&b,",\"games\":[");
    while(i<g_ant_ngames) { if(i) antJson_text(&b,","); game_json(&b,&g_ant_games[i++]); }
    antJson_text(&b,"]}");
  }
  antJson_text(&b,"\n");
  if(b.failed || !antFiles_write(g_ant_jsonPath,b.data,b.size)) die("cannot write JSON",g_ant_jsonPath);
  antJson_free(&b);
}
static void write_report(void) {
  if(!g_ant_reportPath) return;
  FILE *f=fopen(g_ant_reportPath,"w");
  if(!f) die("cannot write report",g_ant_reportPath);
  fprintf(f,"# %s — Ant %s\n\nGames: %d. Both seats; points = W + 0.5D.\n",
      g_ant_sampled?"Sampled competition":"Round robin",antReport_VERSION,g_ant_ngames);
  if(g_ant_sampled) {
    fprintf(f,"Distinct pairs: %d; opponent budget: %d (effective %d); pairing seed: %s.\n",
        g_ant_pairCount,g_ant_opponentsRequested,g_ant_opponentsEffective,g_ant_pairingSeed);
    if(g_ant_focus) fprintf(f,"Focus: %s. Anchor rows have different exposure; compare challenger results against the same panel.\n",g_ant_focus);
    fputs("Ranked by points per game, then mean energy share. Unsampled pairings are not losses.\n",f);
  }
  fputs("\nReproduce:",f);
  int i=0; fprintf(f," %s",g_ant_command.data?(const char*)g_ant_command.data:"");
  fputs("\n\n```text\n",f); standings(f,-1,"OVERALL");
  i=0; while(i<g_ant_nmaps) { standings(f,i,g_ant_maps[i]); i++; }
  fprintf(f,"```\n\n## Head to head (%s)\n\n| Colony |",g_ant_sampled?"wins/games":"wins");
  i=0; while(i<g_ant_ncolonies) fprintf(f," %s |",g_ant_colonies[i++].id);
  fputs("\n|---|",f); i=0; while(i++<g_ant_ncolonies) fputs("---:|",f); fputc('\n',f);
  /* Aggregate the pair matrix once, rather than rescanning all games for
     every cell as the number of colonies grows. */
  int wins[MAX_COLONIES][MAX_COLONIES]={0},played[MAX_COLONIES][MAX_COLONIES]={0};
  i=0;
  while(i<g_ant_ngames) {
    const Game *g=&g_ant_games[i++];
    if(!g->err[0]) {
      played[g->a][g->b]++; played[g->b][g->a]++;
      if(g->r.winner==0) wins[g->a][g->b]++;
      else if(g->r.winner==1) wins[g->b][g->a]++;
    }
  }
  int a=0;
  while(a<g_ant_ncolonies) {
    fprintf(f,"| %s |",g_ant_colonies[a].id);
    int b=0;
    while(b<g_ant_ncolonies) {
      if(a==b || (g_ant_sampled && !played[a][b])) fputs(" — |",f);
      else if(g_ant_sampled) fprintf(f," %d/%d |",wins[a][b],played[a][b]);
      else fprintf(f," %d |",wins[a][b]);
      b++;
    }
    fputc('\n',f); a++;
  }
  fputs("\n## Economy\n\n| Colony | births | peak | harvest | fees | faults |\n|---|---:|---:|---:|---:|---:|\n",f);
  a=0;
  while(a<g_ant_ncolonies) {
    double births=0,harvest=0,fees=0; int peak=0; long faults=0; i=0;
    while(i<g_ant_ngames) {
      const Game *g=&g_ant_games[i++];
      if(!g->err[0] && (g->a==a || g->b==a)) {
        const TeamStats *t=&g->r.teams[g->a==a?0:1];
        births+=t->metrics.spawns+1; harvest+=t->metrics.harvested; fees+=t->metrics.fees; faults+=t->faults;
        if(t->peak>peak) peak=t->peak;
      }
    }
    fprintf(f,"| %s | %.0f | %d | %.0f | %.0f | %ld |\n",g_ant_colonies[a].id,births,peak,harvest,fees,faults); a++;
  }
  if(fclose(f)) die("cannot write report",g_ant_reportPath);
}
static void cleanup(void) {
  int i=0; while(i<g_ant_ncolonies) antAsm_free(&g_ant_colonies[i++]);
  i=0; while(i<g_ant_nmaps) free(g_ant_mapSources[i++]);
  i=0; while(i<g_ant_ngames && g_ant_games) antJson_free(&g_ant_games[i++].timeline);
  i=0; while(i<g_ant_nseeds) free(g_ant_generatedSeeds[i++]);
  free(g_ant_games); antJson_free(&g_ant_command);
}
static long integer(const char *s, long lo, long hi, const char *name) {
  char *end;
  long v = strtol(s, &end, 10);
  if (!*s || *end || v < lo || v > hi) die("invalid value for", name);
  return v;
}

static int by_colony_id(const void *x,const void *y) {
  const int *a=x,*b=y;
  return strcmp(g_ant_colonies[*a].id,g_ant_colonies[*b].id);
}

/* Complete schedule on the selected undirected graph; every edge has both seats
   for every requested map and simulation seed. */
static void schedule_games(int focus) {
  unsigned char selected[MAX_COLONIES][MAX_COLONIES]={0};
  int order[MAX_COLONIES],ring[MAX_COLONIES],n=g_ant_ncolonies,i=0;
  while(i<n) { order[i]=i; i++; }
  if(g_ant_sampled) {
    qsort(order,(size_t)n,sizeof *order,by_colony_id);
    memcpy(ring,order,(size_t)n*sizeof *ring);
    Rng rng={antConfig_hash(antConfig_HASHINIT,g_ant_pairingSeed)};
    i=n-1;
    while(i>0) {
      int j=(int)(antConfig_random(&rng)*(i+1)),tmp=ring[i];
      ring[i]=ring[j]; ring[j]=tmp; i--;
    }
    int k=g_ant_opponentsRequested<n?g_ant_opponentsRequested:n-1;
    if(focus>=0) {
      int picked=0; i=0;
      while(i<n && picked<k) {
        int other=ring[i++];
        if(other!=focus) { selected[focus][other]=selected[other][focus]=1; picked++; }
      }
    } else {
      /* An odd number of vertices cannot all have odd degree. Respect the
         budget by rounding down, rather than giving some colonies fewer games. */
      if(n%2 && k%2) k--;
      if(!k) die("an odd roster needs --opponents 2 or more (or --focus)",NULL);
      i=0;
      while(i<n) {
        int d=1;
        while(d<=k/2) {
          int a=ring[i],b=ring[(i+d)%n];
          selected[a][b]=selected[b][a]=1; d++;
        }
        if(k%2) {
          int a=ring[i],b=ring[(i+n/2)%n];
          selected[a][b]=selected[b][a]=1;
        }
        i++;
      }
    }
    g_ant_opponentsEffective=k;
  } else {
    i=0;
    while(i<n) {
      int j=i+1;
      while(j<n) {
        if(focus<0 || i==focus || j==focus) selected[i][j]=selected[j][i]=1;
        j++;
      }
      i++;
    }
  }
  i=0;
  while(i<n) {
    int j=i+1;
    while(j<n) { if(selected[i][j]) g_ant_pairCount++; j++; }
    i++;
  }
  size_t total=(size_t)g_ant_pairCount*(size_t)g_ant_nmaps*(size_t)g_ant_nseeds*2u;
  if(!total || total>250000) die("schedule must contain 1–250000 games",NULL);
  g_ant_games=calloc(total,sizeof *g_ant_games);
  if(!g_ant_games) die("out of memory",NULL);
  int seed=0;
  while(seed<g_ant_nseeds) {
    i=0;
    while(i<n) {
      int j=i+1;
      while(j<n) {
        int a=order[i],b=order[j++];
        if(selected[a][b]) {
          int m=0;
          while(m<g_ant_nmaps) {
            g_ant_games[g_ant_ngames++]=(Game){.a=a,.b=b,.map=m,.seed=seed,.seat=0};
            g_ant_games[g_ant_ngames++]=(Game){.a=b,.b=a,.map=m,.seed=seed,.seat=1};
            m++;
          }
        }
      }
      i++;
    }
    seed++;
  }
}

static void record_config(const char *path) {
  char *source=antFiles_read(path,65536);
  if(!source) die("cannot read recording config",path);
  char *line=strtok(source,"\n");
  while(line) {
    char *text=i_antAsm_trim(line);
    if(*text && *text!='#' && *text!=';') {
      char *eq=strchr(text,'=');
      if(!eq) die("expected key = value",text);
      *eq++=0; text=i_antAsm_trim(text); eq=i_antAsm_trim(eq);
      if(!strcmp(text,"every")) g_ant_recording.every=(int)integer(eq,0,1000000,text);
      else if(!strcmp(text,"history")) g_ant_recording.history=(int)integer(eq,0,1000000,text);
      else if(!strcmp(text,"ants")) {
        if(strlen(eq)>=sizeof g_ant_recording.filter) die("ant filter too long",eq);
        strcpy(g_ant_recording.filter,eq);
      } else if(!strcmp(text,"cycles-range")) {
        char tail; if(sscanf(eq,"%d:%d%c",&g_ant_recording.from,&g_ant_recording.to,&tail)!=2 ||
           g_ant_recording.from<0 || g_ant_recording.to>1000000 || g_ant_recording.from>g_ant_recording.to) die("invalid range",eq);
      } else if(!strcmp(text,"sections")) {
        g_ant_recording.sections=0;
        char *section=eq;
        while(section) {
          char *next=strchr(section,','); if(next) *next++=0;
          section=i_antAsm_trim(section);
          if(!strcmp(section,"state")) g_ant_recording.sections|=antSnap_STATE;
          else if(!strcmp(section,"queues")) g_ant_recording.sections|=antSnap_QUEUES;
          else if(!strcmp(section,"debug")) g_ant_recording.sections|=antSnap_DEBUG;
          else if(strcmp(section,"none")) die("invalid section",section);
          section=next;
        }
      } else if(!strcmp(text,"debug")) {
        if(!strcmp(eq,"true")||!strcmp(eq,"1")) g_ant_recording.sections|=antSnap_DEBUG;
        else if(!strcmp(eq,"false")||!strcmp(eq,"0")) g_ant_recording.sections&=~antSnap_DEBUG;
        else die("invalid debug setting",eq);
      } else die("unknown recording setting",text);
    }
    line=strtok(NULL,"\n");
  }
  free(source);
}
int main(int argc, char **argv) {
  int arg=0;
  while(arg<argc) {
    if(arg) antJson_text(&g_ant_command," ");
    antJson_text(&g_ant_command,"'");
    const char *p=argv[arg++];
    while(*p) {
      if(*p=='\'') antJson_text(&g_ant_command,"'\\''");
      else antJson_append(&g_ant_command,p,1);
      p++;
    }
    antJson_text(&g_ant_command,"'");
  }
  atexit(cleanup);
  if (argc < 2 || !strcmp(argv[1], "--help") || !strcmp(argv[1], "help")) { usage(); return argc < 2; }
  if(!strcmp(argv[1],"campaign")) return antCampaign_command(argc,argv);
  if(!strcmp(argv[1],"tune")) return antTune_command(argc,argv);
  if(!strcmp(argv[1],"serve")) return antServe_command(argc,argv);
  if(!strcmp(argv[1],"opcodes")) { int k=0; while(k<antConfig_OP_COUNT) puts(antConfig_opName(k++)); return 0; }
  const char *command = argv[1], *csv = NULL, *focus = NULL, *prefix = "round", *dirs[MAX_COLONIES];
  const char *pairingSeed=NULL;
  int ndirs = 0, rounds = 0, progress = 0, opponents=0;
  long jobs = sysconf(_SC_NPROCESSORS_ONLN);
  char err[512];
  {
    int i = 2;
    while (i < argc) {
      const char *o = argv[i];
      if (!strcmp(o, "--quiet")) { g_ant_quiet = 1; }
      else if (!strcmp(o,"--debug")) { g_ant_recording.sections|=antSnap_DEBUG; }
      else if (!strcmp(o, "--help")) { usage(); return 0; }
      else if (o[0] != '-') { if (ndirs >= MAX_COLONIES) die("too many colonies", NULL); dirs[ndirs++] = o; }
      else {
      if (i + 1 >= argc) die("missing value for", o);
      char *v = argv[++i];
      if (!strcmp(o, "--maps")) {
        {
          char *t = strtok(v, ",");
          while (t) {
            if(g_ant_nmaps>=MAX_MAPS) die("too many maps",NULL);
            int m=0;
            while(m<antConfig_MAP_COUNT && strcmp(t,antConfig_mapName(m))) m++;
            if(m==antConfig_MAP_COUNT) {
              g_ant_mapSources[g_ant_nmaps]=antFiles_read(t,2000000);
              if(!g_ant_mapSources[g_ant_nmaps]) die("cannot read map",t);
            }
            g_ant_maps[g_ant_nmaps++]=t;
            t = strtok(NULL, ",");
          }
        }
      } else if (!strcmp(o, "--seeds")) {
        {
          char *t = strtok(v, ",");
          while (t) {
            if (g_ant_nseeds >= MAX_SEEDS) die("too many seeds", NULL);
            g_ant_seeds[g_ant_nseeds++] = t;
            t = strtok(NULL, ",");
          }
        }
      } else if (!strcmp(o, "--rounds")) rounds = (int)integer(v, 1, MAX_SEEDS, o);
      else if (!strcmp(o, "--prefix")) prefix = v;
      else if (!strcmp(o, "--cycles")) {
        char text[64];
        snprintf(text, sizeof text, "limits.maxCycles=%s", v);
        if (antConfig_override(&g_ant_overrides, text, err, sizeof err)) die(err, NULL);
      } else if (!strcmp(o, "--set")) { if (antConfig_override(&g_ant_overrides, v, err, sizeof err)) die(err, NULL); }
      else if (!strcmp(o, "--jobs")) jobs = integer(v, 1, 256, o);
      else if (!strcmp(o, "--focus")) focus = v;
      else if (!strcmp(o,"--opponents")) opponents=(int)integer(v,1,MAX_COLONIES-1,o);
      else if (!strcmp(o,"--pairing-seed")) pairingSeed=v;
      else if (!strcmp(o, "--csv")) csv = v;
      else if (!strcmp(o,"--json")) { g_ant_jsonPath=v; g_ant_jsonStdout=!strcmp(v,"-"); }
      else if (!strcmp(o,"--report")) g_ant_reportPath=v;
      else if (!strcmp(o,"--snap")) g_ant_snapPath=v;
      else if (!strcmp(o,"--record-config")) record_config(v);
      else if (!strcmp(o,"--seat")) g_ant_matchSeat=(int)integer(v,0,1,o);
      else if (!strcmp(o,"--timeline")) g_ant_timelineEvery=(int)integer(v,1,1000000,o);
      else if (!strcmp(o,"--every")) g_ant_recording.every=(int)integer(v,0,1000000,o);
      else if (!strcmp(o,"--history")) g_ant_recording.history=(int)integer(v,0,1000000,o);
      else if (!strcmp(o,"--ants")) {
        if(strlen(v)>=sizeof g_ant_recording.filter) die("ant filter too long",v);
        strcpy(g_ant_recording.filter,v);
      }
      else if (!strcmp(o,"--cycles-range")) {
        char tail; if(sscanf(v,"%d:%d%c",&g_ant_recording.from,&g_ant_recording.to,&tail)!=2 ||
          g_ant_recording.from<0 || g_ant_recording.to>1000000 || g_ant_recording.from>g_ant_recording.to) die("invalid cycle range",v);
      }
      else if (!strcmp(o,"--sections")) {
        g_ant_recording.sections=0;
        char *t=strtok(v,",");
        while(t) {
          if(!strcmp(t,"state")) g_ant_recording.sections|=antSnap_STATE;
          else if(!strcmp(t,"queues")) g_ant_recording.sections|=antSnap_QUEUES;
          else if(!strcmp(t,"debug")) g_ant_recording.sections|=antSnap_DEBUG;
          else if(strcmp(t,"none")) die("unknown section",t);
          t=strtok(NULL,",");
        }
      }
      else if (!strcmp(o, "--progress")) progress = (int)integer(v, 1, 1000000, o);
      else die("unknown option", o);
      }
      i++;
    }
  }
  antConfig_init(&g_ant_base, antConfig_MAP_RICH_CAVE, &g_ant_overrides);
  if (g_ant_base.resourceMax < g_ant_base.resourceMin || g_ant_base.maxCost < g_ant_base.minCost) die("a maximum is below its minimum", NULL);
  int check = !strcmp(command, "check"), match = !strcmp(command, "match");
  g_ant_sampled=!strcmp(command,"tournament");
  if(!check && !match && !g_ant_sampled && strcmp(command,"exaustive-tournament")) die("unknown command",command);
  if(!g_ant_sampled && (opponents || pairingSeed)) die("--opponents and --pairing-seed require ant tournament",NULL);
  if(pairingSeed && !*pairingSeed) die("empty pairing seed",NULL);
  g_ant_opponentsRequested=opponents?opponents:4;
  g_ant_pairingSeed=pairingSeed?pairingSeed:"league-v1";
  g_ant_focus=focus;
  if (match && ndirs != 2) die("match needs exactly two colony folders", NULL);
  if (check && !ndirs) die("check needs at least one colony folder", NULL);

  if (match) { /* a colony may play itself */
    {
      int i = 0;
      while (i < 2) {
        if (colony_load(&g_ant_colonies[i], dirs[i], &g_ant_base, err, sizeof err)) die(err, NULL);
        i++;
      }
    }
    g_ant_ncolonies = 2;
  } else if (ndirs) {
    int i = 0;
    while (i < ndirs) {
      load(dirs[i]);
      i++;
    }
  }
  else load_all(argv[0]);

  if (check && g_ant_jsonPath) {
    AntBuffer b={0}; antJson_text(&b,"{\"schema\":2,\"colonies\":[");
    int i=0;
    while(i<g_ant_ncolonies) {
      if(i) antJson_text(&b,",");
      antJson_text(&b,"{\"id\":"); antJson_string(&b,g_ant_colonies[i].id); antJson_text(&b,",\"classes\":[");
      int k=0;
      while(k<g_ant_colonies[i].nclasses) {
        const Class *c=&g_ant_colonies[i].classes[k];
        if(k) antJson_text(&b,",");
        antJson_text(&b,"{\"name\":"); antJson_string(&b,c->name);
        antJson_format(&b,",\"size\":%d,\"memory\":%d,\"radius\":%d,\"instructions\":%d,\"constructionCost\":%.17g,\"spawnCost\":%.17g,\"queen\":%s}",c->size,c->memory,c->radius,c->ncode,antAsm_constructionCost(c,&g_ant_base),antAsm_spawnCost(c,&g_ant_base),k==g_ant_colonies[i].queen?"true":"false"); k++;
      }
      antJson_text(&b,"]}"); i++;
    }
    antJson_text(&b,"]}\n");
    if(b.failed || !antFiles_write(g_ant_jsonPath,b.data,b.size)) die("cannot write JSON",g_ant_jsonPath);
    antJson_free(&b);
    if(g_ant_jsonStdout) return 0;
  }
  if (check) {
    {
      int i = 0;
      while (i < g_ant_ncolonies) {
        printf("%s (%s): ok\n", g_ant_colonies[i].id, g_ant_colonies[i].name);
        {
          int k = 0;
          while (k < g_ant_colonies[i].nclasses) {
            const Class *c = &g_ant_colonies[i].classes[k];
            printf("  %-14s size %5d  memory %4d  radius %d  instructions %3d  construction %6.0f  spawn cost %6.0f%s\n", c->name, c->size,
                   c->memory, c->radius, c->ncode, antAsm_constructionCost(c, &g_ant_base), antAsm_spawnCost(c, &g_ant_base), k == g_ant_colonies[i].queen ? "  [queen]" : "");
            k++;
          }
        }
        i++;
      }
    }
    return 0;
  }

  if (!g_ant_nmaps) { g_ant_nmaps = match ? 1 : antConfig_MAP_COUNT; {
    int i = 0;
    while (i < g_ant_nmaps) {
      g_ant_maps[i] = antConfig_mapName(i);
      i++;
    }
  } }
  if (rounds) {
    if (g_ant_nseeds) die("use either --seeds or --rounds", NULL);
    {
      int i = 0;
      while (i < rounds) {
        size_t n = strlen(prefix) + 16;
        char *s = malloc(n);
        if(!s) die("out of memory",NULL);
        snprintf(s, n, "%s-%d", prefix, i + 1);
        g_ant_generatedSeeds[g_ant_nseeds]=s;
        g_ant_seeds[g_ant_nseeds++] = s;
        i++;
      }
    }
  }
  if (!g_ant_nseeds) { g_ant_seeds[g_ant_nseeds++] = "competitive-holdout-v1"; if (!match) g_ant_seeds[g_ant_nseeds++] = "competitive-holdout-v2"; }

  if (match) {
    if(g_ant_snapPath && g_ant_nmaps*g_ant_nseeds!=1) die("snapshot requires exactly one game",NULL);
    g_ant_games=calloc((size_t)g_ant_nmaps*(size_t)g_ant_nseeds,sizeof *g_ant_games);
    if(!g_ant_games) die("out of memory",NULL);
    {
      int m=0;
      while (m<g_ant_nmaps) {
        int k=0;
        while (k<g_ant_nseeds) {
          Game *g=&g_ant_games[g_ant_ngames++];
          g->a=g_ant_matchSeat?1:0; g->b=g_ant_matchSeat?0:1; g->map=m; g->seed=k; g->seat=g_ant_matchSeat;
          play(g,progress);
          if(g->err[0]) die(g->err,NULL);
          Result *r=&g->r;
          if(!g_ant_jsonStdout) {
            printf("%s vs %s | %s | seed %s\n",g_ant_colonies[g->a].id,g_ant_colonies[g->b].id,g_ant_maps[m],g_ant_seeds[k]);
            printf("  winner: %s (%s) after %d cycles\n",r->winner<0?"none":g_ant_colonies[r->winner?g->b:g->a].id,r->victory,r->cycles);
            printf("  energy %.0f / %.0f; faults %ld\n",r->energy[0],r->energy[1],r->faults);
          }
          k++;
        }
        m++;
      }
    }
    if(csv) write_csv(csv);
    write_json(); return 0;
  }
  if(g_ant_snapPath) die("snapshots are match-only",NULL);

  if (g_ant_ncolonies < 2) die("a tournament needs at least two colonies", NULL);
  int f = -1;
  if (focus) {
    {
      int i = 0;
      while (i < g_ant_ncolonies) {
        if (!strcmp(g_ant_colonies[i].id, focus)) f = i;
        i++;
      }
    }
    if (f < 0) die("--focus: no loaded colony with id", focus);
  }
  schedule_games(f);
  if(g_ant_sampled && !g_ant_jsonStdout)
    printf("Sampled competition: %d pairs, %d games; %d opponents requested, %d effective.\n",
        g_ant_pairCount,g_ant_ngames,g_ant_opponentsRequested,g_ant_opponentsEffective);
  if (jobs < 1) jobs = 1;
  if (jobs > g_ant_ngames) jobs = g_ant_ngames;
  if (jobs > 256) jobs = 256;
  pthread_t threads[256];
  {
    long t = 0;
    while (t < jobs) {
      if (pthread_create(&threads[t], NULL, worker, NULL)) die("cannot start thread", NULL);
      t++;
    }
  }
  {
    long t = 0;
    while (t < jobs) {
      pthread_join(threads[t], NULL);
      t++;
    }
  }

  long faults = 0;
  int errors = 0;
  {
    int i = 0;
    while (i < g_ant_ngames) {
      if (g_ant_games[i].err[0]) { if (!errors++) fprintf(stderr, "game error: %s\n", g_ant_games[i].err); }
      faults += g_ant_games[i].r.faults;
      i++;
    }
  }
  if(!g_ant_jsonStdout) {
    {
      int m = 0;
      while (m < g_ant_nmaps && g_ant_nmaps > 1) {
        standings(stdout,m, g_ant_maps[m]);
        m++;
      }
    }
    standings(stdout,-1, "OVERALL");
  }
  if (errors) fprintf(stderr,"\n%d game(s) could not start (excluded from standings)\n", errors);
  if (faults) fprintf(stderr,"\n%ld VM faults; see the faults column in --csv\n", faults);
  if (csv) write_csv(csv);
  write_report(); write_json();
  return errors ? 1 : 0;
}
