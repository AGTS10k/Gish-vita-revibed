#ifndef GISH_GAME_RENDER_H
#define GISH_GAME_RENDER_H
/*
Copyright (C) 2005, 2010 - Cryptic Sea

This file is part of Gish.

Gish is free software; you can redistribute it and/or
modify it under the terms of the GNU General Public License
as published by the Free Software Foundation; either version 2
of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.

See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program; if not, write to the Free Software
Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.
*/

void renderlevelback(void);
void renderlevel(void);
void renderlevelfore(void);
void renderbonds(void);
void renderobjectinvisible(int objectnum);
void setuplighttexcoord(int lightcount, float position[3]);
float calclight(int lightcount, float position[3], float normal[3]);
void renderparticles(void);
void renderparticles2(void);
void renderobjects(void);
void rendersprites(void);

typedef struct
{
  int numoflights;
  struct
  {
    float position[3];
    float color[3];
    float intensity;
  } light[16];
} _frame;

extern _frame frame;

/* PERF INSTRUMENTATION: level pass counters, see render.c.  Only present with
   -DGISH_INSTRUMENT=ON, so game.c's report block is the only user. */
#if defined(GISH_INSTRUMENT)
extern int perf_leveltiles;
extern int perf_leveldraws;
extern int perf_levelbinds;
extern int perf_levelflush;
/* per-sub-pass split of renderlevelback(): [0] = ambient, [1..] = light passes */
extern unsigned long long perf_lvlb_ticks[10];
extern int                perf_lvlb_tiles[10];
extern int                perf_lvlb_draws[10];
extern int                perf_lvlb_binds[10];
extern int                perf_lvlb_mode;  /* 0 normal, 1 one texture, 2 one bind */
extern int                perf_lvlb_bound; /* set by render.c, reset per pass   */
/* object-pass counters, see renderobjects() in render.c */
extern int perf_obj_binds;
extern int perf_obj_switches;
extern int perf_obj_objs;
extern unsigned long long perf_obj_sec_ticks[10];
extern int perf_obj_type1objs;
extern int perf_obj_basedraws;
extern int perf_obj_type1draws;
extern int perf_obj_lightbody;
extern int perf_obj_lightedge;
#endif

#endif /* GISH_GAME_RENDER_H */
