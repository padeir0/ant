/*
MIT License
Copyright 2025 Artur Iure Vianna Fernandes
See the LICENSE file for more information.
*/
#ifndef ANT_ANTWORLD_H
#define ANT_ANTWORLD_H
#include "antConfig.h"
#include "alloc/linearAlloc.h"
#include "alloc/stdAlloc.h"
/* ---- world ---- */
typedef struct {
  int width, height, n, queens[2], attempt;
  IAllocator allocator; void *storage;
  uint8_t *blocked;        /* 0 ground, 1 rock, 2 sand */
  double *energy, *marks, *expiry;
  int *occupied;           /* ant slot or -1 */
} World;
static inline int antWorld_index(const World *w, int x, int y) {
  return x < 0 || y < 0 || x >= w->width || y >= w->height ? -1 : y * w->width + x;
}
#define antWorld_DX(d) ((d) % 3 - 1)
#define antWorld_DY(d) ((d) / 3 - 1)
#define antWorld_MAXTILES (96 * 96)
#define i_antWorld_SQRT1_2 0.70710678118654752440

static inline Rng i_antWorld_seeded(const char *base, const char *tag) {
  Rng r = { antConfig_hash(antConfig_hash(antConfig_HASHINIT, base), tag) };
  return r;
}
static inline void i_antWorld_shuffle(int *p, int n, Rng *r) {
  {
    int i = n - 1;
    while (i > 0) {
      int j = (int)floor(antConfig_random(r) * (i + 1)), t = p[i]; p[i] = p[j]; p[j] = t;
      i--;
    }
  }
}
typedef struct { int perm[512]; } Perlin;
static inline void i_antWorld_perlinInit(Perlin *n, const char *base, const char *tag) {
  Rng r = i_antWorld_seeded(base, tag);
  {
    int i = 0;
    while (i < 256) {
      n->perm[i] = i;
      i++;
    }
  }
  i_antWorld_shuffle(n->perm, 256, &r);
  memcpy(n->perm + 256, n->perm, 256 * sizeof(int));
}
static inline double i_antWorld_grad(int code, double x, double y) {
  switch (code & 7) {
    case 0: return x; case 1: return -x; case 2: return y; case 3: return -y;
    case 4: return (x + y) * i_antWorld_SQRT1_2; case 5: return (x - y) * i_antWorld_SQRT1_2;
    case 6: return (-x + y) * i_antWorld_SQRT1_2; default: return (-x - y) * i_antWorld_SQRT1_2;
  }
}
static inline double i_antWorld_fade(double t) { return t * t * t * (t * (t * 6 - 15) + 10); }
static inline double i_antWorld_lerp(double a, double b, double t) { return a + (b - a) * t; }
static inline double i_antWorld_noise(const Perlin *n, double x, double y) {
  int ix = (int)floor(x), iy = (int)floor(y);
  double fx = x - ix, fy = y - iy;
  ix &= 255; iy &= 255;
  double u = i_antWorld_fade(fx), v = i_antWorld_fade(fy);
  int a = n->perm[ix] + iy, b = n->perm[ix + 1] + iy;
  return i_antWorld_lerp(i_antWorld_lerp(i_antWorld_grad(n->perm[a], fx, fy), i_antWorld_grad(n->perm[b], fx - 1, fy), u),
              i_antWorld_lerp(i_antWorld_grad(n->perm[a + 1], fx, fy - 1), i_antWorld_grad(n->perm[b + 1], fx - 1, fy - 1), u), v);
}
static inline int i_antWorld_neighbors(const World *w, int i, int *out) {
  int x = i % w->width, y = i / w->width, n = 0;
  {
    int d = 0;
    while (d < 9) {
      if(d!=4) {
        int j = antWorld_index(w, x + antWorld_DX(d), y + antWorld_DY(d));
        if (j >= 0 && !w->blocked[j]) out[n++] = j;
      }
      d++;
    }
  }
  return n;
}
/* Multi-source BFS; dist[] doubles as the visited set. */
static inline void i_antWorld_distances(const World *w, const int *starts, int nstarts, int *dist) {
  int queue[antWorld_MAXTILES], head = 0, tail = 0, ns[8];
  {
    int i = 0;
    while (i < w->n) {
      dist[i] = -1;
      i++;
    }
  }
  {
    int k = 0;
    while (k < nstarts) {
      int i = starts[k];
      if (!w->blocked[i] && dist[i] == -1) { dist[i] = 0; queue[tail++] = i; }
      k++;
    }
  }
  while (head < tail) {
    int i = queue[head++], c = i_antWorld_neighbors(w, i, ns);
    {
      int k = 0;
      while (k < c) {
        if (dist[ns[k]] == -1) { dist[ns[k]] = dist[i] + 1; queue[tail++] = ns[k]; }
        k++;
      }
    }
  }
}
static inline void i_antWorld_carve(World *w, int a, int b, int nx) {
  int ax = 1 + (a % nx) * 5, ay = 1 + (a / nx) * 5, bx = 1 + (b % nx) * 5, by = 1 + (b / nx) * 5;
  {
    int y = (ay < by ? ay : by);
    while (y < (ay > by ? ay : by) + 3) {
      int x = (ax < bx ? ax : bx);
      while (x < (ax > bx ? ax : bx) + 3) {
        int i = antWorld_index(w, x, y);
        if (i >= 0) w->blocked[i] = 0;
        x++;
      }
      y++;
    }
  }
}
static inline void i_antWorld_carveMaze(World *w, Rng *r) {
  memset(w->blocked, 1, (size_t)w->n);
  int nx = (w->width - 1) / 5, ny = (w->height - 1) / 5;
  if (nx < 1) nx = 1;
  if (ny < 1) ny = 1;
  int total = nx * ny, stack[400], top = 0;
  uint8_t seen[400] = {0};
  int first = (int)floor(antConfig_random(r) * total);
  stack[top++] = first; seen[first] = 1; i_antWorld_carve(w, first, first, nx);
  while (top) {
    int i = stack[top - 1], choices[4], c = 0;
    int adj[4] = { i % nx > 0 ? i - 1 : -1, i % nx < nx - 1 ? i + 1 : -1, i >= nx ? i - nx : -1, i + nx < total ? i + nx : -1 };
    {
      int k = 0;
      while (k < 4) {
        if (adj[k] >= 0 && !seen[adj[k]]) choices[c++] = adj[k];
        k++;
      }
    }
    if (!c) top--;
    else {
      int b = choices[(int)floor(antConfig_random(r) * c)];
      seen[b] = 1; i_antWorld_carve(w, i, b, nx); stack[top++] = b;
    }
  }
}
static inline void i_antWorld_addSand(World *w, double fraction, Rng *r) {
  if (fraction == 0) return;
  int walls[antWorld_MAXTILES], n = 0;
  {
    int i = 0;
    while (i < w->n) {
      if (w->blocked[i] == 1) walls[n++] = i;
      i++;
    }
  }
  i_antWorld_shuffle(walls, n, r);
  int count = (int)floor(n * fraction + 0.5);
  if (count < 1 && n) count = 1;
  if (count > n) count = n;
  {
    int i = 0;
    while (i < count) {
      w->blocked[walls[i]] = 2;
      i++;
    }
  }
}
typedef struct { int i, order; double score; } Choice;
static inline int i_antWorld_byScore(const void *x, const void *y) {
  const Choice *a = x, *b = y;
  if (a->score != b->score) return a->score > b->score ? -1 : 1;
  return a->order - b->order;
}
static inline int i_antWorld_hasOther(const World *w, int i, int other) {
  int ns[8], c = i_antWorld_neighbors(w, i, ns);
  {
    int k = 0;
    while (k < c) {
      if (ns[k] != other) return 1;
      k++;
    }
  }
  return 0;
}
/* Returns 1 once two queen sites are chosen inside this component. */
static inline int i_antWorld_place(World *w, const Config *cfg, const int *group, int n, const int *d, Rng *r) {
  static const int LIMIT = 32;
  Choice *choices = malloc((size_t)n * sizeof *choices);
  if(!choices) return 0;
  int path[antWorld_MAXTILES], options[antWorld_MAXTILES], found = 0;
  {
    int k = 0;
    while (k < n) {
      choices[k].i = group[k]; choices[k].order = k;
      choices[k].score = antConfig_random(r) + (d[group[k]] == 0 ? 1 : 0);
      k++;
    }
  }
  qsort(choices, (size_t)n, sizeof *choices, i_antWorld_byScore);
  {
    int j = 0;
    while (j < n && j < LIMIT && !found) {
      int a = choices[j].i, m = 0, max = 0, ndist = 0, best;
      i_antWorld_distances(w, &a, 1, path);
      {
        int k = 0;
        while (k < n) {
          int b = group[k];
          if (path[b] >= cfg->queenDistance && i_antWorld_hasOther(w, a, b) && i_antWorld_hasOther(w, b, a)) {
            options[m++] = b;
            if (path[b] > max) max = path[b];
          }
          k++;
        }
      }
      if(m) {
      double threshold = floor(max * 0.72);
      if (threshold < cfg->queenDistance) threshold = cfg->queenDistance;
      /* Among the far options, take those closest to food, ordered by longest path then index. */
      int mind = 1 << 30, sel[antWorld_MAXTILES];
      {
        int k = 0;
        while (k < m) {
          int o = options[k];
          if (path[o] >= threshold && d[o] <= mind) {
          if (d[o] < mind) { mind = d[o]; ndist = 0; }
          int at = ndist++;
          while (at > 0 && path[sel[at - 1]] < path[o]) { sel[at] = sel[at - 1]; at--; }
          sel[at] = o; /* options arrive grouped in BFS order, so break ties by index */
          while (at > 0 && path[sel[at - 1]] == path[o] && sel[at - 1] > o) { sel[at] = sel[at - 1]; sel[--at] = o; }
          }
          k++;
        }
      }
      if(ndist) {
      best = sel[(int)floor(antConfig_random(r) * ndist)];
      if(d[a] <= cfg->resourceDistance && path[best] >= cfg->queenDistance) {
      int first = antConfig_random(r) < 0.5;
      w->queens[0] = first ? a : best; w->queens[1] = first ? best : a;
      found = 1;
      }
      }
      }
      j++;
    }
  }
  free(choices);
  return found;
}

static inline void antWorld_free(World *w) {
  if(w->storage) w->allocator.free(w->allocator.heap,w->storage);
  memset(w,0,sizeof *w);
}
static inline Status antWorld_new(IAllocator allocator,int width,int height,World *out) {
  memset(out,0,sizeof *out);
  if(width<1 || height<1 || width>96 || height>96) return status_BADSIZE;
  out->width=width; out->height=height; out->n=width*height;
  out->queens[0]=out->queens[1]=-1; out->allocator=allocator;
  size_t n=(size_t)out->n, bytes=sizeof(LinearAlloc)+n*(3*sizeof(double)+sizeof(int)+1)+128;
  out->storage=allocator.alloc(allocator.heap,bytes,__func__);
  if(!out->storage) return status_OUTOFMEMORY;
  LinearAlloc *arena=linearAlloc_create(out->storage,bytes);
  out->blocked=linearAlloc_alloc(arena,n);
  out->energy=linearAlloc_alloc(arena,n*sizeof(double));
  out->marks=linearAlloc_alloc(arena,n*sizeof(double));
  out->expiry=linearAlloc_alloc(arena,n*sizeof(double));
  out->occupied=linearAlloc_alloc(arena,n*sizeof(int));
  if(!out->blocked || !out->energy || !out->marks || !out->expiry || !out->occupied) {
    antWorld_free(out); return status_OUTOFMEMORY;
  }
  memset(out->blocked,0,n); memset(out->energy,0,n*sizeof(double));
  memset(out->expiry,0,n*sizeof(double));
  size_t i=0; while(i<n) { out->marks[i]=antConfig_EMPTY; out->occupied[i]=-1; i++; }
  return status_OK;
}
static inline int antWorld_generate(World *w,const Config *c,MapType map,const char *seed) {
  if(antWorld_new(stdAlloc_new(),(int)c->width,(int)c->height,w)!=status_OK) return -1;
  {
    int attempt = 0;
    while (attempt < c->retries) {
      char base[512], tag[16];
      snprintf(base, sizeof base, "%s|", seed);
      snprintf(tag, sizeof tag, "%d|", attempt);
      strncat(base, tag, sizeof base - strlen(base) - 1);
      Perlin terrain, resources;
      i_antWorld_perlinInit(&terrain, base, "terrain"); i_antWorld_perlinInit(&resources, base, "resources");
      memset(w->blocked, 0, (size_t)w->n);
      {
        int i = 0;
        while (i < w->n) {
          w->energy[i] = 0; w->marks[i] = antConfig_EMPTY; w->expiry[i] = 0; w->occupied[i] = -1;
          i++;
        }
      }
      int obstacles = 0, deposits = 0;
      if (map == antConfig_MAP_MAZE) { Rng r = i_antWorld_seeded(base, "maze"); i_antWorld_carveMaze(w, &r); }
      {
        int y = 0;
        while (y < w->height) {
          int x = 0;
          while (x < w->width) {
            int i = antWorld_index(w, x, y);
            double n = i_antWorld_noise(&terrain, (x + 0.37) / c->obstacleScale, (y + 0.73) / c->obstacleScale);
            if (map == antConfig_MAP_MAZE ? w->blocked[i] : n > c->obstacleThreshold) { w->blocked[i] = 1; obstacles++; }
            else {
            double e = i_antWorld_noise(&resources, (x + 9.81) / c->resourceScale, (y + 17.23) / c->resourceScale);
            if (e > c->resourceThreshold) {
              double t = (e - c->resourceThreshold) / 0.48;
              t = t > 1 ? 1 : t < 0 ? 0 : t;
              w->energy[i] = floor(c->resourceMin + (c->resourceMax - c->resourceMin) * t + 0.5);
              deposits++;
            }
            }
            x++;
          }
          y++;
        }
      }
      if((map!=antConfig_MAP_RICH_CAVE || obstacles) && deposits) {
      { Rng r = i_antWorld_seeded(base, "sand"); i_antWorld_addSand(w, c->sandFraction, &r); }
      int sources[antWorld_MAXTILES], ns = 0, d[antWorld_MAXTILES];
      {
        int i = 0;
        while (i < w->n) {
          if (!w->blocked[i] && w->energy[i] > 0) sources[ns++] = i;
          i++;
        }
      }
      i_antWorld_distances(w, sources, ns, d);
      Rng r = i_antWorld_seeded(base, "placement");
      /* Connected components, stored back to back in BFS order. */
      int cells[antWorld_MAXTILES], start[antWorld_MAXTILES + 1], ngroups = 0, len = 0, tmp[8];
      uint8_t label[antWorld_MAXTILES] = {0};
      {
        int i = 0;
        while (i < w->n) {
          if(!w->blocked[i] && !label[i]) {
          start[ngroups++] = len; cells[len++] = i; label[i] = 1;
          {
            int h = start[ngroups - 1];
            while (h < len) {
              int cnt = i_antWorld_neighbors(w, cells[h], tmp);
              {
                int k = 0;
                while (k < cnt) {
                  if (!label[tmp[k]]) { label[tmp[k]] = 1; cells[len++] = tmp[k]; }
                  k++;
                }
              }
              h++;
            }
          }
          }
          i++;
        }
      }
      start[ngroups] = len;
      /* Keep viable tiles only, compacting in place. */
      int vstart[antWorld_MAXTILES], vlen[antWorld_MAXTILES], nv = 0, out = 0;
      {
        int g = 0;
        while (g < ngroups) {
          int from = out;
          {
            int h = start[g];
            while (h < start[g + 1]) {
              int i = cells[h];
              if (d[i] >= 0 && d[i] <= c->resourceDistance && i_antWorld_neighbors(w, i, tmp) > 0) cells[out++] = i;
              h++;
            }
          }
          if (out - from >= 2) { vstart[nv] = from; vlen[nv++] = out - from; }
          g++;
        }
      }
      /* Largest first, stable. */
      {
        while (1) {
          int g = -1;
          {
            int k = 0;
            while (k < nv) {
              if (vlen[k] > 0 && (g < 0 || vlen[k] > vlen[g])) g = k;
              k++;
            }
          }
          if (g < 0) break;
          if (i_antWorld_place(w, c, cells + vstart[g], vlen[g], d, &r)) { w->attempt = attempt; return 0; }
          vlen[g] = 0;
        }
      }
      }
      attempt++;
    }
  }
  antWorld_free(w);
  return -1;
}
#endif
