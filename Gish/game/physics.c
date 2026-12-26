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

#include "../game/physics.h"

#include "../audio/audio.h"
#include "../config.h"
#include "../game/block.h"
#include "../game/game.h"
#include "../game/gameaudio.h"
#include "../game/gameobject.h"
#include "../game/level.h"
#include "../game/sprite.h"
#include "../math/intersec.h"
#include "../math/vector.h"
#include "../physics/bond.h"
#include "../physics/object.h"
#include "../physics/particle.h"

#include <math.h>
#include <string.h>

_physicstemp physicstemp;

int numoflevellines;
_levelline levelline[1024];

void setupphysics(void)
{
  int count;

  count                               = 1;
  particletype[count].drag            = 0.995f;
  particletype[count].gravity         = 4.0f / (PHYSICSCYCLE * PHYSICSCYCLE);
  particletype[count].elasticity      = 1.2f;
  particletype[count].friction        = 1.2f;
  particletype[count].levelcollision  = 0;
  particletype[count].objectcollision = 0;
  particletype[count].rendertype      = 0;

  count                               = 2;
  particletype[count].drag            = 0.0f;
  particletype[count].gravity         = 0.0f;
  particletype[count].elasticity      = 1.2f;
  particletype[count].friction        = 1.2f;
  particletype[count].levelcollision  = 0;
  particletype[count].objectcollision = 0;
  particletype[count].rendertype      = 0;

  count                               = 3;
  particletype[count].drag            = 0.999f;
  particletype[count].gravity         = 4.0f / (PHYSICSCYCLE * PHYSICSCYCLE);
  particletype[count].elasticity      = 1.2f;
  particletype[count].friction        = 1.2f;
  particletype[count].levelcollision  = 0;
  particletype[count].objectcollision = 0;
  particletype[count].rendertype      = 0;

  count                               = 4;
  particletype[count].drag            = 0.995f;
  particletype[count].gravity         = 4.0f / (PHYSICSCYCLE * PHYSICSCYCLE);
  particletype[count].elasticity      = 1.2f;
  particletype[count].friction        = 0.2f;
  particletype[count].levelcollision  = 1;
  particletype[count].objectcollision = 0;
  particletype[count].rendertype      = 0;

  count                               = 5;
  particletype[count].drag            = 0.99f;
  particletype[count].gravity         = 4.0f / (PHYSICSCYCLE * PHYSICSCYCLE);
  particletype[count].elasticity      = 1.2f;
  particletype[count].friction        = 0.2f;
  particletype[count].levelcollision  = 1;
  particletype[count].objectcollision = 0;
  particletype[count].rendertype      = 0;

  count                               = 6;
  particletype[count].drag            = 0.999f;
  particletype[count].gravity         = 0.0f;
  particletype[count].elasticity      = 1.2f;
  particletype[count].friction        = 0.3f;
  particletype[count].levelcollision  = 1;
  particletype[count].objectcollision = 0;
  particletype[count].rendertype      = 0;

  count                               = 16;
  particletype[count].drag            = 0.999f;
  particletype[count].gravity         = 0.0f;
  particletype[count].elasticity      = 1.2f;
  particletype[count].friction        = 0.3f;
  particletype[count].levelcollision  = 0;
  particletype[count].objectcollision = 0;
  particletype[count].rendertype      = 0;

  count                       = 1;
  bondtype[count].elasticity  = 0.2f;
  bondtype[count].cycles      = 1;
  bondtype[count].compression = 0.1f;
  bondtype[count].tension     = 1.9f;
  bondtype[count].rendertype  = 1;
  bondtype[count].rendersize  = 0.4f;

  count                       = 2;
  bondtype[count].elasticity  = 0.02f;
  bondtype[count].cycles      = 31;
  bondtype[count].compression = 0.1f;
  bondtype[count].tension     = 1.9f;
  bondtype[count].rendertype  = 1;
  bondtype[count].rendersize  = 0.4f;

  count                       = 3;
  bondtype[count].elasticity  = 0.2f;
  bondtype[count].cycles      = 3;
  bondtype[count].compression = 0.1f;
  bondtype[count].tension     = 1.9f;
  bondtype[count].rendertype  = 1;
  bondtype[count].rendersize  = 0.4f;

  count                       = 4;
  bondtype[count].elasticity  = 0.5f;
  bondtype[count].cycles      = 1;
  bondtype[count].compression = 0.0f;
  bondtype[count].tension     = 1.15f;
  bondtype[count].rendertype  = 1;
  bondtype[count].rendersize  = 0.4f;

  count                       = 5;
  bondtype[count].elasticity  = 0.1f;
  bondtype[count].cycles      = 31;
  bondtype[count].compression = 0.1f;
  bondtype[count].tension     = 1.9f;
  bondtype[count].rendertype  = 1;
  bondtype[count].rendersize  = 0.4f;

  count                       = 6;
  bondtype[count].elasticity  = 0.2f;
  bondtype[count].cycles      = 15;
  bondtype[count].compression = 0.75f;
  bondtype[count].tension     = 1.25f;
  bondtype[count].rendertype  = 1;
  bondtype[count].rendersize  = 0.4f;

  count                       = 7;
  bondtype[count].elasticity  = 0.2f;
  bondtype[count].cycles      = 0;
  bondtype[count].compression = 0.5f;
  bondtype[count].tension     = 1.5f;
  bondtype[count].rendertype  = 1;
  bondtype[count].rendersize  = 0.4f;

  count                       = 8;
  bondtype[count].elasticity  = 0.002f;
  bondtype[count].cycles      = 0;
  bondtype[count].compression = 0.5f;
  bondtype[count].tension     = 1.5f;
  bondtype[count].rendertype  = 1;
  bondtype[count].rendersize  = 0.4f;

  count                       = 9;
  bondtype[count].elasticity  = 0.2f;
  bondtype[count].cycles      = 0;
  bondtype[count].compression = 0.5f;
  bondtype[count].tension     = 1.5f;
  bondtype[count].rendertype  = 1;
  bondtype[count].rendersize  = 0.4f;

  count                       = 16;
  bondtype[count].elasticity  = 0.1f;
  bondtype[count].cycles      = 31;
  bondtype[count].compression = 0.5f;
  bondtype[count].tension     = 1.5f;
  bondtype[count].rendertype  = 1;
  bondtype[count].rendersize  = 0.4f;
}

void particlecollision(int particlenum)
{
  float vec[3], vec2[3] /*,vec3[3]*/;
  float intersectpoint[3];
  float normal[3];
  float scale;

  if (pointintersectlevel(intersectpoint, normal, &scale, particle[particlenum].position))
  {
    subtractvectors(vec2, intersectpoint, particle[particlenum].position);
    scaleaddvectors(vec, particle[particlenum].position, normal, dotproduct(vec2, normal));

    if (physicstemp.numofbonds >= (int)(sizeof(physicstemp.bond) / sizeof(physicstemp.bond[0])))
      return;
    physicstemp.bond[physicstemp.numofbonds].part1      = particlenum;
    physicstemp.bond[physicstemp.numofbonds].type       = 0;
    physicstemp.bond[physicstemp.numofbonds].cycles     = 3;
    physicstemp.bond[physicstemp.numofbonds].length     = 0.0f;
    physicstemp.bond[physicstemp.numofbonds].elasticity = 0.2f;
    physicstemp.bond[physicstemp.numofbonds].friction   = particle[particlenum].friction;
    if (collision.friction < particle[particlenum].friction)
      physicstemp.bond[physicstemp.numofbonds].friction = collision.friction;
    physicstemp.bond[physicstemp.numofbonds].objectnum[0] = -1;
    physicstemp.bond[physicstemp.numofbonds].blocknum     = collision.blocknum;
    physicstemp.bond[physicstemp.numofbonds].blockx       = collision.blockx;
    physicstemp.bond[physicstemp.numofbonds].blocky       = collision.blocky;

    copyvector(physicstemp.bond[physicstemp.numofbonds].point, vec);
    copyvector(physicstemp.bond[physicstemp.numofbonds].normal, normal);
    physicstemp.numofbonds++;
  }
}

void objectcollision(int objectnum)
{
  int count /*,count2*/;
  int part1, part2;
  int blocknum;
  int particlenum;
  int particlelist[2];
  float vec[3], vec2[3] /*,vec3[3]*/;
  float intersectpoint[3];
  float normal[3];
  float force[2];
  float scale;
  // float friction;

  copyvector(object[objectnum].prevposition, object[objectnum].position);

  if (object[objectnum].numofparticles != 0)
  {
    zerovector(object[objectnum].position);
    for (count = 0; count < object[objectnum].numofparticles; count++)
      addvectors(object[objectnum].position, object[objectnum].position,
                 particle[object[objectnum].particle[count]].position);
    scalevector(object[objectnum].position, object[objectnum].position, 1.0f / (float)object[objectnum].numofparticles);

    object[objectnum].numoforientations = 0;
    zerovector(object[objectnum].orientation[1]);

    if (object[objectnum].type != 1)
      if (object[objectnum].type != 2 || object[objectnum].size[0] > 0.5f)
      {
        getlevellines(objectnum);
        for (count = 0; count < numoflevellines; count++)
        {
          if (lineintersectobject(intersectpoint, normal, &scale, levelline[count].line[0], levelline[count].line[1],
                                  objectnum, particlelist))
          {
            part1 = particlelist[0];
            part2 = particlelist[1];

            if (dotproduct(normal, levelline[count].normal) < -0.707f)
            {
              subtractvectors(object[objectnum].orientation[1], object[objectnum].orientation[1], normal);
              object[objectnum].numoforientations++;

              collision.friction = levelline[count].friction;
              collision.blocknum = levelline[count].blocknum;
              collision.blockx   = levelline[count].blockx;
              collision.blocky   = levelline[count].blocky;

              subtractvectors(vec, intersectpoint, levelline[count].line[1]);
              scaleaddvectors(vec2, levelline[count].line[1], normal, dotproduct(vec, normal));

              subtractvectors(vec, particle[object[objectnum].particle[part2]].position,
                              particle[object[objectnum].particle[part1]].position);
              scale = vectorlength(vec);
              if (scale == 0.0f)
                continue;
              subtractvectors(vec, particle[object[objectnum].particle[part1]].position, intersectpoint);
              force[0] = vectorlength(vec) / scale;
              subtractvectors(vec, particle[object[objectnum].particle[part2]].position, intersectpoint);
              force[1] = vectorlength(vec) / scale;
              if (force[0] > 1.0f)
                force[0] = 1.0f;
              if (force[1] > 1.0f)
                force[1] = 1.0f;

              if (physicstemp.numofbonds >= (int)(sizeof(physicstemp.bond) / sizeof(physicstemp.bond[0])))
                return;
              physicstemp.bond[physicstemp.numofbonds].part1 = object[objectnum].particle[part1];
              physicstemp.bond[physicstemp.numofbonds].part2 = object[objectnum].particle[part2];
              physicstemp.bond[physicstemp.numofbonds].type  = 2;
              subtractvectors(vec, vec2, intersectpoint);
              physicstemp.bond[physicstemp.numofbonds].length = vectorlength(vec);

              copyvector(physicstemp.bond[physicstemp.numofbonds].normal, normal);
              physicstemp.bond[physicstemp.numofbonds].cycles     = 0;
              physicstemp.bond[physicstemp.numofbonds].elasticity = 0.2f;
              physicstemp.bond[physicstemp.numofbonds].friction   = object[objectnum].friction;
              if (collision.friction < object[objectnum].friction)
                physicstemp.bond[physicstemp.numofbonds].friction = collision.friction;
              physicstemp.bond[physicstemp.numofbonds].force[0]     = force[1];
              physicstemp.bond[physicstemp.numofbonds].force[1]     = force[0];
              physicstemp.bond[physicstemp.numofbonds].objectnum[0] = objectnum;
              physicstemp.bond[physicstemp.numofbonds].objectnum[1] = objectnum;
              physicstemp.bond[physicstemp.numofbonds].blocknum     = collision.blocknum;
              physicstemp.bond[physicstemp.numofbonds].blockx       = collision.blockx;
              physicstemp.bond[physicstemp.numofbonds].blocky       = collision.blocky;

              physicstemp.numofbonds++;
            }
          }
        }
      }
    for (count = 0; count < object[objectnum].numofparticles; count++)
    {
      if (object[objectnum].particlestick[count])
      {
        scaleaddvectors(object[objectnum].orientation[1], object[objectnum].orientation[1],
                        object[objectnum].particlesticknormal[count], 0.5f);
        object[objectnum].numoforientations++;
      }

      particlenum = object[objectnum].particle[count];
      if (pointintersectlevel(intersectpoint, normal, &scale, particle[particlenum].position))
      {
        addvectors(object[objectnum].orientation[1], object[objectnum].orientation[1], normal);
        object[objectnum].numoforientations++;

        if (object[objectnum].timetolive == 10001)
          object[objectnum].timetolive = 50;

        if (object[objectnum].type == 1 || object[objectnum].type == 4)
        {
          blocknum = collision.blocknum;

          if (block[blocknum].animation != 0)
            if (block[blocknum].animationspeed != 0)
              blocknum += (game.framenum / block[blocknum].animationspeed) % block[blocknum].animation;

          if (block[blocknum].middamage != 0)
          {
            if (object[objectnum].type == 1)
              object[objectnum].hitpoints -= block[blocknum].middamage;
            if (object[objectnum].type == 4)
              object[objectnum].hitpoints -= block[blocknum].middamage * 4;
          }
        }

        subtractvectors(vec2, intersectpoint, particle[particlenum].position);
        scaleaddvectors(vec, particle[particlenum].position, normal, dotproduct(vec2, normal));

        if (physicstemp.numofbonds >= (int)(sizeof(physicstemp.bond) / sizeof(physicstemp.bond[0])))
          return;
        physicstemp.bond[physicstemp.numofbonds].part1      = particlenum;
        physicstemp.bond[physicstemp.numofbonds].type       = 0;
        physicstemp.bond[physicstemp.numofbonds].cycles     = 0;
        physicstemp.bond[physicstemp.numofbonds].length     = 0.0f;
        physicstemp.bond[physicstemp.numofbonds].elasticity = 0.2f;
        physicstemp.bond[physicstemp.numofbonds].friction   = object[objectnum].friction;
        if (collision.friction < object[objectnum].friction)
          physicstemp.bond[physicstemp.numofbonds].friction = collision.friction;
        physicstemp.bond[physicstemp.numofbonds].objectnum[0] = objectnum;
        physicstemp.bond[physicstemp.numofbonds].blocknum     = collision.blocknum;
        physicstemp.bond[physicstemp.numofbonds].blockx       = collision.blockx;
        physicstemp.bond[physicstemp.numofbonds].blocky       = collision.blocky;

        copyvector(physicstemp.bond[physicstemp.numofbonds].point, vec);
        copyvector(physicstemp.bond[physicstemp.numofbonds].normal, normal);
        physicstemp.numofbonds++;

        if ((object[objectnum].button & 1) == 1 && object[objectnum].type == 1)
          if (collision.friction > 0.1f)
          {
            if (!object[objectnum].particlestick[count])
            {
              if (physicstemp.numofbonds >= (int)(sizeof(physicstemp.bond) / sizeof(physicstemp.bond[0])))
                return;
              object[objectnum].particlestick[count] = 1;
              copyvector(object[objectnum].particlesticknormal[count], normal);

              copyvector(object[objectnum].particlestickposition[count], intersectpoint);

              physicstemp.bond[physicstemp.numofbonds].part1      = object[objectnum].particle[count];
              physicstemp.bond[physicstemp.numofbonds].part4      = count;
              physicstemp.bond[physicstemp.numofbonds].type       = 1;
              physicstemp.bond[physicstemp.numofbonds].cycles     = 0;
              physicstemp.bond[physicstemp.numofbonds].length     = 0.0f;
              physicstemp.bond[physicstemp.numofbonds].elasticity = 0.2f;
              physicstemp.bond[physicstemp.numofbonds].breakpoint = 0.25f;
              if (fabs(normal[1]) < 0.707f)
                physicstemp.bond[physicstemp.numofbonds].breakpoint = 0.2f;
              physicstemp.bond[physicstemp.numofbonds].objectnum[0] = objectnum;
              physicstemp.bond[physicstemp.numofbonds].blocknum     = collision.blocknum;
              physicstemp.bond[physicstemp.numofbonds].blockx       = collision.blockx;
              physicstemp.bond[physicstemp.numofbonds].blocky       = collision.blocky;

              copyvector(physicstemp.bond[physicstemp.numofbonds].point, vec);
              copyvector(physicstemp.bond[physicstemp.numofbonds].normal, normal);
              physicstemp.numofbonds++;
            }
          }
      }
    }
  }
}

/* Four-world-unit cells. Bitsets have no per-cell overflow and enumerate
   each candidate once in ascending index order, including directed pairs. */
enum { GRID_SIDE = 64, OBJECT_WORDS = 512 / 32, ROPE_WORDS = 1024 / 32 };
typedef struct
{
  unsigned generation;
  unsigned objects[OBJECT_WORDS], ropes[ROPE_WORDS];
} CollisionCell;
static CollisionCell grid[GRID_SIDE][GRID_SIDE];
static unsigned gridgeneration;

static inline int cellindex(float coordinate)
{
  if (coordinate <= 0.0f) return 0;
  if (coordinate >= 256.0f) return GRID_SIDE - 1;
  return (int)(coordinate * 0.25f);
}

static void insertbounds(int id, int isrope, float left, float bottom, float right, float top)
{
  int x0 = cellindex(left), x1 = cellindex(right);
  int y0 = cellindex(bottom), y1 = cellindex(top);
  for (int y = y0; y <= y1; y++)
    for (int x = x0; x <= x1; x++)
    {
      CollisionCell *cell = &grid[y][x];
      if (cell->generation != gridgeneration)
      {
        memset(cell, 0, sizeof(*cell));
        cell->generation = gridgeneration;
      }
      unsigned *words = isrope ? cell->ropes : cell->objects;
      words[id >> 5] |= 1u << (id & 31);
    }
}

void buildcollisiongrid(void)
{
  cacheobjectnormals();
  if (++gridgeneration == 0)
  {
    memset(grid, 0, sizeof(grid));
    gridgeneration = 1;
  }
  int wheels = 0;
  for (int i = 0; i < numofobjects; i++)
  {
    const float *p = object[i].position;
    float r = object[i].radius;
    insertbounds(i, 0, p[0] - r, p[1] - r, p[0] + r, p[1] + r);
    wheels |= object[i].type == 3;
  }
  if (wheels)
    for (int i = 0; i < numofropes; i++)
      if (rope[i].type <= 4)
      {
        const float *a = particle[rope[i].part1].position;
        const float *b = particle[rope[i].part2].position;
        insertbounds(i, 1, fminf(a[0], b[0]), fminf(a[1], b[1]),
                     fmaxf(a[0], b[0]), fmaxf(a[1], b[1]));
      }
}

static void candidates(unsigned *result, int isrope, float left, float bottom, float right, float top)
{
  int words = isrope ? ROPE_WORDS : OBJECT_WORDS;
  int x0 = cellindex(left), x1 = cellindex(right);
  int y0 = cellindex(bottom), y1 = cellindex(top);
  memset(result, 0, words * sizeof(*result));
  for (int y = y0; y <= y1; y++)
    for (int x = x0; x <= x1; x++)
    {
      CollisionCell *cell = &grid[y][x];
      if (cell->generation != gridgeneration)
        continue;
      unsigned *bits = isrope ? cell->ropes : cell->objects;
      for (int w = 0; w < words; w++)
        result[w] |= bits[w];
    }
}

static inline int nextcandidate(unsigned *bits, int *word, int words)
{
  while (*word < words && !bits[*word])
    (*word)++;
  if (*word == words)
    return -1;
  unsigned mask = bits[*word];
  bits[*word] &= mask - 1;
  return 32 * (*word) + __builtin_ctz(mask);
}

void objectcollisionobject(int objectnum)
{
  int count, count2;
  int part1, part2;
  int objectcount;
  int particlenum;
  int particlelist[2];
  float vec[3], vec2[3] /*,vec3[3]*/;
  float intersectpoint[3];
  float normal[3];
  float force[2];
  float scale;
  float friction;

  unsigned matches[ROPE_WORDS];
  const float *center = object[objectnum].position;
  float radius = object[objectnum].radius;
  int word;
  if (object[objectnum].type == 3)
    for (count = 0; count < object[objectnum].numofparticles; count++)
    {
      particlenum = object[objectnum].particle[count];
      const float *end = particle[particlenum].position;
      candidates(matches, 1, fminf(center[0], end[0]), fminf(center[1], end[1]),
                 fmaxf(center[0], end[0]), fmaxf(center[1], end[1]));
      word = 0;
      while ((count2 = nextcandidate(matches, &word, ROPE_WORDS)) >= 0)
        if (lineintersectline(intersectpoint, normal, &scale, object[objectnum].position,
                              particle[object[objectnum].particle[count]].position,
                              particle[rope[count2].part1].position, particle[rope[count2].part2].position))
        {
          subtractvectors(vec, intersectpoint, particle[particlenum].position);
          scaleaddvectors(vec2, particle[particlenum].position, normal, dotproduct(vec, normal));

          subtractvectors(vec, particle[rope[count2].part2].position, particle[rope[count2].part1].position);
          scale = vectorlength(vec);
          if (scale == 0.0f)
            continue;
          subtractvectors(vec, particle[rope[count2].part1].position, intersectpoint);
          force[0] = vectorlength(vec) / scale;
          subtractvectors(vec, particle[rope[count2].part2].position, intersectpoint);
          force[1] = vectorlength(vec) / scale;
          if (force[0] > 1.0f)
            force[0] = 1.0f;
          if (force[1] > 1.0f)
            force[1] = 1.0f;

          if (physicstemp.numofbonds >= (int)(sizeof(physicstemp.bond) / sizeof(physicstemp.bond[0])))
            return;
          physicstemp.bond[physicstemp.numofbonds].part1 = rope[count2].part1;
          physicstemp.bond[physicstemp.numofbonds].part2 = rope[count2].part2;
          physicstemp.bond[physicstemp.numofbonds].part3 = particlenum;
          physicstemp.bond[physicstemp.numofbonds].type  = 4;
          subtractvectors(vec, vec2, intersectpoint);
          physicstemp.bond[physicstemp.numofbonds].length = vectorlength(vec);

          copyvector(physicstemp.bond[physicstemp.numofbonds].normal, normal);
          physicstemp.bond[physicstemp.numofbonds].cycles       = 0;
          physicstemp.bond[physicstemp.numofbonds].elasticity   = 0.2f;
          physicstemp.bond[physicstemp.numofbonds].friction     = 0.8f;
          physicstemp.bond[physicstemp.numofbonds].objectnum[0] = objectnum;
          physicstemp.bond[physicstemp.numofbonds].objectnum[1] = objectnum;
          physicstemp.bond[physicstemp.numofbonds].force[0]     = force[1];
          physicstemp.bond[physicstemp.numofbonds].force[1]     = force[0];
          physicstemp.bond[physicstemp.numofbonds].blocknum     = 0;
          physicstemp.bond[physicstemp.numofbonds].blockx       = 0;
          physicstemp.bond[physicstemp.numofbonds].blocky       = 0;
          physicstemp.numofbonds++;
        }
    }

  candidates(matches, 0, center[0] - radius, center[1] - radius, center[0] + radius, center[1] + radius);
  word = 0;
  while ((objectcount = nextcandidate(matches, &word, OBJECT_WORDS)) >= 0)
    if (objectnum != objectcount)
      if (objecttype[object[objectnum].type].collide[object[objectcount].type])
        if ((object[objectnum].type != 2 || object[objectnum].timetolive > 175)
            && (object[objectcount].type != 2 || object[objectcount].timetolive > 175))
          if (object[objectnum].timetolive > 40 && object[objectcount].timetolive > 40)
          {
            float dx = center[0] - object[objectcount].position[0];
            float dy = center[1] - object[objectcount].position[1];
            float rsum = radius + object[objectcount].radius;
            if (fabsf(dx) < rsum && fabsf(dy) < rsum && dx * dx + dy * dy < rsum * rsum)
              for (count = 0; count < object[objectnum].numofparticles; count++)
              {
                particlenum = object[objectnum].particle[count];
                // for (count2=0;count2<object[objectcount].numofcdlines;count2++)
                if (pointintersectobject(intersectpoint, normal, &scale,
                                         particle[object[objectnum].particle[count]].position, objectcount, objectnum,
                                         particlelist))
                {
                  // part1=object[objectcount].cdline[count2][0];
                  // part2=object[objectcount].cdline[count2][1];
                  part1 = particlelist[0];
                  part2 = particlelist[1];

                  // if
                  // (lineintersectline2(intersectpoint,normal,&scale,object[objectnum].position,particle[object[objectnum].particle[count]].position,particle[object[objectcount].particle[part1]].position,particle[object[objectcount].particle[part2]].position))
                  {
                    scaleaddvectors(object[objectnum].orientation[1], object[objectnum].orientation[1], normal, 0.5f);
                    object[objectnum].numoforientations++;

                    if (object[objectnum].type == 1)
                      if (game.levelnum == 29)
                        if (objectcount == 38)
                          if (game.godmode == 0)
                          {
                            game.godmode = 1;
                            playsound(10, object[objectnum].position, NULL, 0.4f, 0, 1.0f, -1, 0);
                          }

                    if (object[objectnum].type == 1)
                      if (object[objectcount].type == 4)
                        if (object[objectcount].beasttype == 15)
                          object[objectnum].hitpoints--;

                    if (object[objectnum].type == 1)
                      if (object[objectcount].type == 6)
                        if (object[objectcount].timetolive > 16)
                        {
                          object[objectcount].timetolive = 16;
                          if (level.gametype == GAMETYPE_2GREED)
                          {
                            if (objectnum == 0)
                              game.score[0]++;
                            if (objectnum == 1)
                              game.score[1]++;
                          }
                        }

                    // subtractvectors(vec,intersectpoint,particle[particlenum].position);
                    // scaleaddvectors(vec2,particle[particlenum].position,normal,dotproduct(vec,normal));
                    // copyvector(vec,intersectpoint);

                    subtractvectors(vec, particle[object[objectcount].particle[part2]].position,
                                    particle[object[objectcount].particle[part1]].position);
                    scale = vectorlength(vec);
                    if (scale == 0.0f)
                      continue;
                    subtractvectors(vec, particle[object[objectcount].particle[part1]].position, intersectpoint);
                    force[0] = vectorlength(vec) / scale;
                    subtractvectors(vec, particle[object[objectcount].particle[part2]].position, intersectpoint);
                    force[1] = vectorlength(vec) / scale;
                    if (force[0] > 1.0f)
                      force[0] = 1.0f;
                    if (force[1] > 1.0f)
                      force[1] = 1.0f;

                    friction = object[objectnum].friction;
                    if (friction > object[objectcount].friction)
                      friction = object[objectcount].friction;

                    if (physicstemp.numofbonds >= (int)(sizeof(physicstemp.bond) / sizeof(physicstemp.bond[0])))
                      return;
                    physicstemp.bond[physicstemp.numofbonds].part1 = object[objectcount].particle[part1];
                    physicstemp.bond[physicstemp.numofbonds].part2 = object[objectcount].particle[part2];
                    physicstemp.bond[physicstemp.numofbonds].part3 = particlenum;
                    physicstemp.bond[physicstemp.numofbonds].type  = 4;
                    subtractvectors(vec, particle[particlenum].position, intersectpoint);
                    physicstemp.bond[physicstemp.numofbonds].length = vectorlength(vec);

                    copyvector(physicstemp.bond[physicstemp.numofbonds].normal, normal);
                    physicstemp.bond[physicstemp.numofbonds].cycles = 0;
                    if (object[objectnum].type == 2 && object[objectcount].type == 2)
                      if (object[objectnum].size[0] <= 0.5f && object[objectcount].size[0] <= 0.5f)
                        physicstemp.bond[physicstemp.numofbonds].cycles = 3;
                    physicstemp.bond[physicstemp.numofbonds].elasticity   = 0.2f;
                    physicstemp.bond[physicstemp.numofbonds].friction     = friction;
                    physicstemp.bond[physicstemp.numofbonds].objectnum[0] = objectnum;
                    physicstemp.bond[physicstemp.numofbonds].objectnum[1] = objectcount;
                    physicstemp.bond[physicstemp.numofbonds].force[0]     = force[1];
                    physicstemp.bond[physicstemp.numofbonds].force[1]     = force[0];
                    physicstemp.bond[physicstemp.numofbonds].blocknum     = 0;
                    physicstemp.bond[physicstemp.numofbonds].blockx       = 0;
                    physicstemp.bond[physicstemp.numofbonds].blocky       = 0;
                    physicstemp.numofbonds++;

                    if ((object[objectnum].button & 1) == 1 && object[objectnum].type == 1)
                      if (object[objectcount].type != 1 || (object[objectcount].button & 4) == 0)
                      {
                        // if (!object[objectnum].particlestick[count])
                        {
                          if (physicstemp.numofbonds >= (int)(sizeof(physicstemp.bond) / sizeof(physicstemp.bond[0])))
                            return;
                          if (object[objectnum].particlestick[count])
                          {
                            for (count2 = 0; count2 < physicstemp.numofbonds; count2++)
                              if (physicstemp.bond[count2].type == 5)
                                if (physicstemp.bond[count2].objectnum[0] == objectnum)
                                  if (physicstemp.bond[count2].part4 == count)
                                    physicstemp.bond[count2].type = -1;
                          }

                          object[objectnum].particlestick[count] = 1;

                          physicstemp.bond[physicstemp.numofbonds].part1  = object[objectcount].particle[part1];
                          physicstemp.bond[physicstemp.numofbonds].part2  = object[objectcount].particle[part2];
                          physicstemp.bond[physicstemp.numofbonds].part3  = particlenum;
                          physicstemp.bond[physicstemp.numofbonds].part4  = count;
                          physicstemp.bond[physicstemp.numofbonds].type   = 5;
                          physicstemp.bond[physicstemp.numofbonds].length = vectorlength(vec);

                          copyvector(physicstemp.bond[physicstemp.numofbonds].normal, normal);
                          physicstemp.bond[physicstemp.numofbonds].cycles     = 0;
                          physicstemp.bond[physicstemp.numofbonds].elasticity = 0.2f;
                          physicstemp.bond[physicstemp.numofbonds].breakpoint = 0.3f;
                          if (fabs(normal[1]) < 0.707f)
                            physicstemp.bond[physicstemp.numofbonds].breakpoint = 0.25f;
                          if (object[objectcount].type >= 3 && object[objectcount].type <= 5)
                            physicstemp.bond[physicstemp.numofbonds].breakpoint *= 1.5f;
                          physicstemp.bond[physicstemp.numofbonds].friction     = friction;
                          physicstemp.bond[physicstemp.numofbonds].objectnum[0] = objectnum;
                          physicstemp.bond[physicstemp.numofbonds].objectnum[1] = objectcount;
                          physicstemp.bond[physicstemp.numofbonds].force[0]     = force[1];
                          physicstemp.bond[physicstemp.numofbonds].force[1]     = force[0];
                          physicstemp.bond[physicstemp.numofbonds].blocknum     = 0;
                          physicstemp.bond[physicstemp.numofbonds].blockx       = 0;
                          physicstemp.bond[physicstemp.numofbonds].blocky       = 0;
                          physicstemp.numofbonds++;

                          if (game.oldschool == 2)
                            if (object[objectcount].type == 3)
                              if (game.framenum - game.oldschoolsound > 200)
                              {
                                playsound(22, object[objectnum].position, NULL, 1.0f, 0, 1.0f, objectnum, 1);
                                game.oldschoolsound = game.framenum;
                              }
                        }
                      }
                  }
                }
              }
          }

  /* Match PC v1.6 / master: in Versus modes (GAMETYPE_2FOOTBALL..4SUMO),
     player self-collision runs at the end of every objectcollisionobject()
     call (contributing numofobjects contacts per step). Keeping it here
     preserves exact Versus squish stiffness and has zero cost in singleplayer. */
  if (level.gametype >= GAMETYPE_2FOOTBALL)
  {
    int pobjectcount, pcount, pparticlenum, ppart1, ppart2;
    float pvec[3], pnormal[3], pintersectpoint[3], pforce[2], pscale;

    for (pobjectcount = 0; pobjectcount < numofobjects; pobjectcount++)
      if (object[pobjectcount].type == 1)
      {
        for (pcount = 0; pcount < object[pobjectcount].numofparticles; pcount++)
        {
          pparticlenum = object[pobjectcount].particle[pcount];
          ppart1       = object[pobjectcount].particle[((pcount + 4) & 15)];
          ppart2       = object[pobjectcount].particle[((pcount - 4) & 15)];

          pnormal[0] = particle[ppart2].position[1] - particle[ppart1].position[1];
          pnormal[1] = particle[ppart1].position[0] - particle[ppart2].position[0];
          pnormal[2] = 0.0f;
          normalizevector(pnormal, pnormal);
          scaleaddvectors(pvec, particle[pparticlenum].position, pnormal, 1.0f);
          if (lineintersectline2(pintersectpoint, pnormal, &pscale, pvec, particle[pparticlenum].position,
                                 particle[ppart1].position, particle[ppart2].position))
          {
            subtractvectors(pvec, particle[ppart2].position, particle[ppart1].position);
            pscale = vectorlength(pvec);
            if (pscale > 0.00000001f)
            {
              subtractvectors(pvec, particle[ppart1].position, pintersectpoint);
              pforce[0] = vectorlength(pvec) / pscale;
              subtractvectors(pvec, particle[ppart2].position, pintersectpoint);
              pforce[1] = vectorlength(pvec) / pscale;
            }
            else
            {
              pforce[0] = 0.5f;
              pforce[1] = 0.5f;
            }
            if (pforce[0] > 1.0f)
              pforce[0] = 1.0f;
            if (pforce[1] > 1.0f)
              pforce[1] = 1.0f;

            if (physicstemp.numofbonds >= (int)(sizeof(physicstemp.bond) / sizeof(physicstemp.bond[0])))
              return;
            physicstemp.bond[physicstemp.numofbonds].part1 = ppart1;
            physicstemp.bond[physicstemp.numofbonds].part2 = ppart2;
            physicstemp.bond[physicstemp.numofbonds].part3 = pparticlenum;
            physicstemp.bond[physicstemp.numofbonds].type  = 4;
            subtractvectors(pvec, particle[pparticlenum].position, pintersectpoint);
            physicstemp.bond[physicstemp.numofbonds].length = vectorlength(pvec);

            copyvector(physicstemp.bond[physicstemp.numofbonds].normal, pnormal);
            physicstemp.bond[physicstemp.numofbonds].cycles       = 0;
            physicstemp.bond[physicstemp.numofbonds].elasticity   = 0.5f;
            physicstemp.bond[physicstemp.numofbonds].friction     = 1.0f;
            physicstemp.bond[physicstemp.numofbonds].objectnum[0] = -1;
            physicstemp.bond[physicstemp.numofbonds].objectnum[1] = -1;
            physicstemp.bond[physicstemp.numofbonds].force[0]     = pforce[1];
            physicstemp.bond[physicstemp.numofbonds].force[1]     = pforce[0];
            physicstemp.bond[physicstemp.numofbonds].blocknum     = 0;
            physicstemp.bond[physicstemp.numofbonds].blockx       = 0;
            physicstemp.bond[physicstemp.numofbonds].blocky       = 0;
            physicstemp.numofbonds++;
          }
        }
      }
  }
}

/* Every sweep reads the same position and snapshots XY velocity. Z is
   untouched by the solver, including on particles used by visual effects. */
static float bondpack_pos[16384][2];
static float bondpack_vel[16384][2];
static float bondpack_prevvel[16384][2];

typedef struct
{
  unsigned short a, b;
  float normal[2], rest_delta, elasticity, invmass, k1, k2;
  int no_compress;
} SweepBond;

typedef struct
{
  float delta[2], force[2];
} ContactTerms;

static SweepBond springs[16384];
static ContactTerms terms[8192];

/* cycles is a low-bit mask (0, 1, 3, 7, 15, 31). Sweeps with the same
   number of trailing zeros visit the same ordered subsequence. Class 5
   is sweep zero, which always visits every bond. */
static unsigned short springlist[6][16384], contactlist[6][8192];

static inline int sweepclass(unsigned sweep)
{
  return __builtin_ctz(sweep | 32u);
}

/* Resolve a planar impulse along a unit normal and its perpendicular.
   Return the unclamped tangent magnitude so each endpoint can apply the
   original 1e-5 dead zone AFTER scaling its share of a contact. */
static inline float calculatefriction2d(float *impulse, float *friction, const float *n, float mu)
{
  float projection = impulse[0] * n[0] + impulse[1] * n[1];
  float tangent = impulse[1] * n[0] - impulse[0] * n[1];
  float limit = mu * fabsf(projection);
  float shear = fminf(limit, fmaxf(-limit, tangent));
  if (fabsf(tangent) <= 0.00001f)
    shear = 0.0f;
  impulse[0] = n[0] * projection;
  impulse[1] = n[1] * projection;
  friction[0] = -n[1] * shear;
  friction[1] = n[0] * shear;
  return fabsf(tangent);
}

static inline void contactimpulse(float *out, float *normal, float *friction, float tangent, float share)
{
  scalevector2(out, normal, share);
  if (fabsf(share) * tangent > 0.00001f)
    scaleaddvectors2(out, out, friction, share);
}

void bondsimulation2(void)
{
  int count, count2;
  int part1, part2, part3;
  int blocknum;
  int npart;
  float vec[3] = {0}, vec2[3] = {0}, bondnormal[3] = {0};
  float veclength, force[2], scale, blen;
  float (*bpos)[2] = bondpack_pos;
  float (*bvel)[2] = bondpack_vel;
  float (*bprev)[2] = bondpack_prevvel;
  int nsprings[6] = {0}, ncontacts[6] = {0};
#if defined(GISH_INSTRUMENT)
  int   itc[PERFBOND_TYPES];
  int   count3;

  for (count3 = 0; count3 < PERFBOND_TYPES; count3++)
    itc[count3] = 0;

  perf_bond_start();
  perf_bond_temps += physicstemp.numofbonds;
  if (physicstemp.numofbonds > perf_bond_max)
    perf_bond_max = physicstemp.numofbonds;
#endif

  npart = numofparticles;
  for (int i = 0; i < npart; i++)
    for (int axis = 0; axis < 2; axis++)
    {
      bpos[i][axis] = particle[i].position[axis];
      bvel[i][axis] = particle[i].velocity[axis];
    }

  for (int i = 0; i < physicstemp.numofbonds; i++)
  {
    _tempbond *contact = &physicstemp.bond[i];
    zerovector(contact->forceapplied[0]);
    zerovector(contact->forceapplied[1]);
    if (contact->type < 0)
      continue;
    for (int c = sweepclass(contact->cycles + 1); c < 6; c++)
      contactlist[c][ncontacts[c]++] = i;

    if (contact->type != 4 && contact->type != 5)
      continue;

    float *weight = contact->force;
    int a = contact->part1, b = contact->part2, p = contact->part3;
    float edgeMass = particle[a].mass * weight[0] + particle[b].mass * weight[1];
    float total = edgeMass + particle[p].mass;
    float stiffness = total > 0.0f ? contact->elasticity / total : 0.0f;
    if (contact->type == 4)
      scalevector2(terms[i].delta, contact->normal, -contact->length * 0.2f);
    else
    {
      stiffness *= 0.2f;
      stiffness *= 0.2f;
      scalevector2(vec, bpos[a], weight[0]);
      scaleaddvectors2(vec, vec, bpos[b], weight[1]);
      subtractvectors2(terms[i].delta, bpos[p], vec);
    }
    terms[i].force[0] = stiffness * particle[p].mass;
    terms[i].force[1] = stiffness * edgeMass;
  }

  for (int i = 0; i < numofbonds; i++)
  {
    _bond *source = &bond[i];
    SweepBond *s = &springs[i];
    int a = source->part1, b = source->part2;
    s->a = a;
    s->b = b;
    subtractvectors2(source->bondnormal, bpos[b], bpos[a]);
    source->bondnormal[2] = 0.0f;
    source->veclength = vectorlength(source->bondnormal);
    float inv = source->veclength > 0.0f ? 1.0f / source->veclength : 0.0f;
    scalevector2(source->bondnormal, source->bondnormal, inv);
    s->normal[0] = source->bondnormal[0];
    s->normal[1] = source->bondnormal[1];
    s->rest_delta = source->veclength - source->length;
    s->no_compress = bondtype[source->type].compression == 0.0f;
    /* Keep the two mass factors separate from elasticity and inverse mass
       so each impulse retains the original multiplication order. */
    s->elasticity = source->elasticity;
    s->k1 = particle[b].mass;
    s->k2 = particle[a].mass;
    float total = s->k1 + s->k2;
    s->invmass = source->oomass = total > 0.0f ? 1.0f / total : 0.0f;

    /* The original promotion occurs on sweep zero, before any mask can
       skip this spring. Its predicate depends only on the staged length. */
    if (source->type == 2 && source->veclength < source->length * 0.25f)
      source->cycles = 0;
    for (int c = sweepclass(source->cycles + 1); c < 6; c++)
      springlist[c][nsprings[c]++] = i;
  }
  perf_bond_probe(PERFBOND_PRE);

#if defined(GISH_INSTRUMENT)
  /* probe cost self-check: 128 empty probes, charged to PERFBOND_CALIB */
  for (count3 = 0; count3 < 128; count3++)
    perf_bond_probe(PERFBOND_CALIB);
#endif

  for (count = 0; count < 32; count++)
  {
    int c = sweepclass(count);
    memcpy(bprev, bvel, (size_t)npart * sizeof(*bvel));
    perf_bond_probe(PERFBOND_COPY);

    for (int i = 0; i < nsprings[c]; i++)
    {
      SweepBond *s = &springs[springlist[c][i]];
      int a = s->a, b = s->b;
      float dx = bprev[b][0] - bprev[a][0];
      float dy = bprev[b][1] - bprev[a][1];
      float delta = s->rest_delta + (dx * s->normal[0] + dy * s->normal[1]);
      if (s->no_compress && delta < 0.0f)
        delta = 0.0f;
      delta *= s->elasticity;
      delta *= s->invmass;
      scaleaddvectors2(bvel[a], bvel[a], s->normal, delta * s->k1);
      scaleaddvectors2(bvel[b], bvel[b], s->normal, -delta * s->k2);
    }
    perf_bond_probe(PERFBOND_GLOBAL);

    for (int i = 0; i < ncontacts[c]; i++)
    {
      count2 = contactlist[c][i];
      _tempbond *contact = &physicstemp.bond[count2];
      if (contact->type < 0)
        continue; /* broken on a preceding sweep */
#if defined(GISH_INSTRUMENT)
      {
        int bt = contact->type;
        itc[(bt >= 0 && bt < 6) ? bt : 6]++;
      }
#endif
      if (contact->type == 0)
      {
        part1 = contact->part1;

        subtractvectors2(bondnormal, contact->point, bpos[part1]);
        scalevector2(vec, bondnormal, 0.2f);
        scaleaddvectors2(vec, vec, bprev[part1], -1.0f);

        if (dotproduct(vec, contact->normal) > 0.0f)
        {
          scalevector2(vec, vec, contact->elasticity);
          calculatefriction2d(vec, vec2, contact->normal, contact->friction);
          addvectors2(vec, vec, vec2);
          addvectors2(bvel[part1], bvel[part1], vec);

          if (particle[part1].type != 5)
          {
            addvectors2(contact->forceapplied[0], contact->forceapplied[0], vec);
            if (block[contact->blocknum].breakpoint != 0.0f)
            {
              level.gridforce[contact->blocky][contact->blockx]
                  += vectorlength(vec) * particle[part1].mass;
              if (level.gridforce[contact->blocky][contact->blockx]
                  > block[contact->blocknum].breakpoint)
                contact->type = -1;
            }
          }
        }
      }
      if (contact->type == 1)
      {
        part1 = contact->part1;

        subtractvectors2(bondnormal, contact->point, bpos[part1]);
        scalevector2(vec, bondnormal, 1.0f);
        scaleaddvectors2(vec, vec, bprev[part1], -1.0f);
        scalevector2(vec, vec, contact->elasticity);
        scalevector2(vec, vec, 0.04f);
        addvectors2(bvel[part1], bvel[part1], vec);
        addvectors2(contact->forceapplied[0], contact->forceapplied[0], vec);
        if (block[contact->blocknum].breakpoint != 0.0f)
        {
          level.gridforce[contact->blocky][contact->blockx]
              += vectorlength(vec) * particle[part1].mass;
          if (level.gridforce[contact->blocky][contact->blockx]
                  > block[contact->blocknum].breakpoint
              || level.gridmod[contact->blocky][contact->blockx] != 0)
          {
            contact->type = -1;
            object[contact->objectnum[0]].particlestick[contact->part4] = 0;
          }
        }
      }
      if (contact->type == 2)
      {
        part1 = contact->part1;
        part2 = contact->part2;

        scalevector2(bondnormal, contact->normal, -contact->length * 0.2f);
        scaleaddvectors2(bondnormal, bondnormal, bprev[part2], -contact->force[1]);
        scaleaddvectors2(bondnormal, bondnormal, bprev[part1], -contact->force[0]);
        copyvector(vec, bondnormal);

        if (dotproduct(vec, contact->normal) < 0.0f)
        {
          scalevector2(vec, vec, contact->elasticity);
          calculatefriction2d(vec, vec2, contact->normal, contact->friction);
          addvectors2(vec, vec, vec2);
          scaleaddvectors2(bvel[part1], bvel[part1], vec,
                           contact->force[0]);
          scaleaddvectors2(bvel[part2], bvel[part2], vec,
                           contact->force[1]);
          addvectors2(contact->forceapplied[0], contact->forceapplied[0], vec);
          if (block[contact->blocknum].breakpoint != 0.0f)
          {
            level.gridforce[contact->blocky][contact->blockx]
                += vectorlength(vec) * particle[part1].mass;
            if (level.gridforce[contact->blocky][contact->blockx]
                > block[contact->blocknum].breakpoint)
              contact->type = -1;
          }
        }
      }
      if (contact->type == 4 || contact->type == 5)
      {
        part1 = contact->part1;
        part2 = contact->part2;
        part3 = contact->part3;
        ContactTerms *t = &terms[count2];
        addvectors2(bondnormal, t->delta, bprev[part3]);
        scaleaddvectors2(bondnormal, bondnormal, bprev[part2], -contact->force[1]);
        scaleaddvectors2(bondnormal, bondnormal, bprev[part1], -contact->force[0]);

        float tangent = 0.0f;
        if (contact->type == 4)
        {
          if (dotproduct(bondnormal, contact->normal) * t->force[0] >= 0.0f)
            continue;
          tangent = calculatefriction2d(bondnormal, vec2, contact->normal, contact->friction);
        }
        contactimpulse(vec, bondnormal, vec2, tangent, t->force[0]);
        scaleaddvectors2(bvel[part1], bvel[part1], vec, contact->force[0]);
        scaleaddvectors2(bvel[part2], bvel[part2], vec, contact->force[1]);
        addvectors2(contact->forceapplied[0], contact->forceapplied[0], vec);
        contactimpulse(vec, bondnormal, vec2, tangent, -t->force[1]);
        addvectors2(bvel[part3], bvel[part3], vec);
        addvectors2(contact->forceapplied[1], contact->forceapplied[1], vec);
      }
    }
    perf_bond_probe(PERFBOND_TEMP);
  }

  /* write the solver result back before the post-pass below: that pass reads
     particle[] again and may create particles (block breaking), and it must
     see exactly what the sweeps produced */
  for (count2 = 0; count2 < npart; count2++)
  {
    particle[count2].velocity[0]     = bvel[count2][0];
    particle[count2].velocity[1]     = bvel[count2][1];
    particle[count2].prevvelocity[0] = bprev[count2][0];
    particle[count2].prevvelocity[1] = bprev[count2][1];
    particle[count2].prevvelocity[2] = particle[count2].velocity[2];
  }
  perf_bond_probe(PERFBOND_REST);

#if defined(GISH_INSTRUMENT)
  for (count3 = 0; count3 < PERFBOND_TYPES; count3++)
    perf_bond_itcnt[count3] += itc[count3];
#endif

  for (count2 = 0; count2 < physicstemp.numofbonds; count2++)
  {
    if (physicstemp.bond[count2].type == 0)
      if (physicstemp.bond[count2].objectnum[0] != -1)
      {
        force[0] = dotproduct(physicstemp.bond[count2].forceapplied[0], physicstemp.bond[count2].normal);
        force[1] = vectorlength(physicstemp.bond[count2].forceapplied[0]);
        scale    = sqrtf(fmaxf(0.0f, force[1] * force[1] - force[0] * force[0]));

        object[physicstemp.bond[count2].objectnum[0]].frictionapplied += scale;
      }
  }

  for (count2 = 0; count2 < physicstemp.numofbonds; count2++)
    if (particle[physicstemp.bond[count2].part1].type != 5)
    {
      if (physicstemp.bond[count2].type == 1)
      {
        part1 = physicstemp.bond[count2].part1;

        subtractvectors(bondnormal, physicstemp.bond[count2].point, particle[part1].position);
        scalevector(vec, bondnormal, 1.0f);
        blen = vectorlength(bondnormal);
        scaleaddvectors(vec, vec, particle[part1].prevvelocity, -1.0f);

        veclength = (blen - physicstemp.bond[count2].length)
                    - (blen > 0.0f ? dotproduct(bondnormal, particle[part1].prevvelocity) / blen : 0.0f);
        if (fabs(veclength) > physicstemp.bond[count2].breakpoint
            || (object[physicstemp.bond[count2].objectnum[0]].button & 1) == 0)
        {
          physicstemp.bond[count2].type                                                               = -1;
          object[physicstemp.bond[count2].objectnum[0]].particlestick[physicstemp.bond[count2].part4] = 0;
        }
      }
      if (physicstemp.bond[count2].type == 5)
      {
        part1 = physicstemp.bond[count2].part1;
        part2 = physicstemp.bond[count2].part2;
        part3 = physicstemp.bond[count2].part3;

        scalevector(vec, particle[part1].position, physicstemp.bond[count2].force[0]);
        scaleaddvectors(vec, vec, particle[part2].position, physicstemp.bond[count2].force[1]);

        copyvector(object[physicstemp.bond[count2].objectnum[0]].particlestickposition[physicstemp.bond[count2].part4],
                   vec);

        subtractvectors(bondnormal, particle[part3].position, vec);

        subtractvectors(vec, particle[part2].position, particle[part1].position);
        vec2[0] = -vec[1];
        vec2[1] = vec[0];
        vec2[2] = 0.0f;
        normalizevector(
            object[physicstemp.bond[count2].objectnum[0]].particlesticknormal[physicstemp.bond[count2].part4], vec2);

        scaleaddvectors(bondnormal, bondnormal, particle[part3].prevvelocity, 1.0f);
        scaleaddvectors(bondnormal, bondnormal, particle[part2].prevvelocity,
                        -physicstemp.bond[count2].force[1] * 1.0f);
        scaleaddvectors(bondnormal, bondnormal, particle[part1].prevvelocity,
                        -physicstemp.bond[count2].force[0] * 1.0f);

        veclength = vectorlength(bondnormal);
        if (fabs(veclength) > physicstemp.bond[count2].breakpoint
            || (object[physicstemp.bond[count2].objectnum[0]].button & 1) == 0
            || (object[physicstemp.bond[count2].objectnum[0]].button & 4) == 4
            || (object[physicstemp.bond[count2].objectnum[1]].button & 4) == 4)
        {
          physicstemp.bond[count2].type                                                               = -1;
          object[physicstemp.bond[count2].objectnum[0]].particlestick[physicstemp.bond[count2].part4] = 0;
        }
      }

      blocknum = physicstemp.bond[count2].blocknum;
      if (block[blocknum].breakpoint != 0.0f)
      {
        if (level.gridforce[physicstemp.bond[count2].blocky][physicstemp.bond[count2].blockx]
            > block[blocknum].breakpoint)
        {
          level.gridmod[physicstemp.bond[count2].blocky][physicstemp.bond[count2].blockx] = 1;
          if (blocknum >= 240 && blocknum < 248)
            level.gridmod[physicstemp.bond[count2].blocky][physicstemp.bond[count2].blockx] = 2;
          setuplevellines(physicstemp.bond[count2].blockx - 1, physicstemp.bond[count2].blocky - 1,
                          physicstemp.bond[count2].blockx + 1, physicstemp.bond[count2].blocky + 1);

          vec[0] = (float)physicstemp.bond[count2].blockx + 0.5f;
          vec[1] = (float)physicstemp.bond[count2].blocky + 0.5f;
          vec[2] = 0.0f;
          playsound(0, vec, NULL, 0.75f, 0, 0.5f / block[blocknum].breakpoint, -1, 0);

          if (level.gametype == GAMETYPE_CAMPAIGN)
          {
            game.score[0] += 10;
            createsprite(10, vec);
          }
          /*
          vec[0]=(float)physicstemp.bond[count2].blockx+0.5f;
          vec[1]=(float)physicstemp.bond[count2].blocky+0.5f;
          vec[2]=0.0f;
          createbox(vec,0.99f,0.99f,block[blocknum].breakpoint*4.0f,block[blocknum].friction);
          object[numofobjects-1].timetolive=200+(rand()&63);
          object[numofobjects-1].texturenum=blocknum-256;
          object[numofobjects-1].texcoord[0][0]=0.0f;
          object[numofobjects-1].texcoord[0][1]=0.0f;
          object[numofobjects-1].texcoord[1][0]=1.0f;
          object[numofobjects-1].texcoord[1][1]=0.0f;
          object[numofobjects-1].texcoord[2][0]=1.0f;
          object[numofobjects-1].texcoord[2][1]=1.0f;
          object[numofobjects-1].texcoord[3][0]=0.0f;
          object[numofobjects-1].texcoord[3][1]=1.0f;
          */
          if (numofobjects < 500)
          {
            vec[0] = (float)physicstemp.bond[count2].blockx + 0.25f;
            vec[1] = (float)physicstemp.bond[count2].blocky + 0.75f;
            vec[2] = 0.0f;
            createbox(vec, 0.49f, 0.49f, block[blocknum].breakpoint, block[blocknum].friction);
            object[numofobjects - 1].timetolive     = 200;
            object[numofobjects - 1].texturenum     = blocknum - 256;
            object[numofobjects - 1].texcoord[0][0] = 0.0f;
            object[numofobjects - 1].texcoord[0][1] = 0.0f;
            object[numofobjects - 1].texcoord[1][0] = 0.5f;
            object[numofobjects - 1].texcoord[1][1] = 0.0f;
            object[numofobjects - 1].texcoord[2][0] = 0.5f;
            object[numofobjects - 1].texcoord[2][1] = 0.5f;
            object[numofobjects - 1].texcoord[3][0] = 0.0f;
            object[numofobjects - 1].texcoord[3][1] = 0.5f;

            vec[0] = (float)physicstemp.bond[count2].blockx + 0.75f;
            vec[1] = (float)physicstemp.bond[count2].blocky + 0.75f;
            vec[2] = 0.0f;
            createbox(vec, 0.49f, 0.49f, block[blocknum].breakpoint, block[blocknum].friction);
            object[numofobjects - 1].timetolive     = 200;
            object[numofobjects - 1].texturenum     = blocknum - 256;
            object[numofobjects - 1].texcoord[0][0] = 0.0f + 0.5f;
            object[numofobjects - 1].texcoord[0][1] = 0.0f;
            object[numofobjects - 1].texcoord[1][0] = 0.5f + 0.5f;
            object[numofobjects - 1].texcoord[1][1] = 0.0f;
            object[numofobjects - 1].texcoord[2][0] = 0.5f + 0.5f;
            object[numofobjects - 1].texcoord[2][1] = 0.5f;
            object[numofobjects - 1].texcoord[3][0] = 0.0f + 0.5f;
            object[numofobjects - 1].texcoord[3][1] = 0.5f;

            vec[0] = (float)physicstemp.bond[count2].blockx + 0.75f;
            vec[1] = (float)physicstemp.bond[count2].blocky + 0.25f;
            vec[2] = 0.0f;
            createbox(vec, 0.49f, 0.49f, block[blocknum].breakpoint, block[blocknum].friction);
            object[numofobjects - 1].timetolive     = 200;
            object[numofobjects - 1].texturenum     = blocknum - 256;
            object[numofobjects - 1].texcoord[0][0] = 0.0f + 0.5f;
            object[numofobjects - 1].texcoord[0][1] = 0.0f + 0.5f;
            object[numofobjects - 1].texcoord[1][0] = 0.5f + 0.5f;
            object[numofobjects - 1].texcoord[1][1] = 0.0f + 0.5f;
            object[numofobjects - 1].texcoord[2][0] = 0.5f + 0.5f;
            object[numofobjects - 1].texcoord[2][1] = 0.5f + 0.5f;
            object[numofobjects - 1].texcoord[3][0] = 0.0f + 0.5f;
            object[numofobjects - 1].texcoord[3][1] = 0.5f + 0.5f;

            vec[0] = (float)physicstemp.bond[count2].blockx + 0.25f;
            vec[1] = (float)physicstemp.bond[count2].blocky + 0.25f;
            vec[2] = 0.0f;
            createbox(vec, 0.49f, 0.49f, block[blocknum].breakpoint, block[blocknum].friction);
            object[numofobjects - 1].timetolive     = 200;
            object[numofobjects - 1].texturenum     = blocknum - 256;
            object[numofobjects - 1].texcoord[0][0] = 0.0f;
            object[numofobjects - 1].texcoord[0][1] = 0.0f + 0.5f;
            object[numofobjects - 1].texcoord[1][0] = 0.5f;
            object[numofobjects - 1].texcoord[1][1] = 0.0f + 0.5f;
            object[numofobjects - 1].texcoord[2][0] = 0.5f;
            object[numofobjects - 1].texcoord[2][1] = 0.5f + 0.5f;
            object[numofobjects - 1].texcoord[3][0] = 0.0f;
            object[numofobjects - 1].texcoord[3][1] = 0.5f + 0.5f;
          }
        }
        level.gridforce[physicstemp.bond[count2].blocky][physicstemp.bond[count2].blockx] = 0.0f;
      }
    }

  count2 = 0;
  while (count2 < physicstemp.numofbonds)
  {
    while (count2 < physicstemp.numofbonds && physicstemp.bond[count2].type != 1 && physicstemp.bond[count2].type != 5)
    {
      physicstemp.numofbonds--;
      physicstemp.bond[count2] = physicstemp.bond[physicstemp.numofbonds];
    }
    count2++;
  }
}

int intersectedge(float *intersectpoint, float *normal, float *scale, float *startpoint, float *endpoint,
                       float *vertex1, float *vertex2, float *unit)
{
  float vec[3], vec2[3];
  float dot1, dot2;

  normal[0] = vertex1[1] - vertex2[1];
  normal[1] = vertex2[0] - vertex1[0];
  normal[2] = 0.0f;

  vec[0] = startpoint[0] - vertex1[0];
  vec[1] = startpoint[1] - vertex1[1];
  vec[2] = 0.0f;

  vec2[0] = endpoint[0] - vertex1[0];
  vec2[1] = endpoint[1] - vertex1[1];
  vec2[2] = 0.0f;

  dot1 = dotproduct(normal, vec);
  dot2 = dotproduct(normal, vec2);
  if (dot1 > 0.0f)
    if (dot2 > 0.0f)
      return (0);

  if (dot1 < 0.0f)
    return (0);

  vec[0] = vertex1[0] - startpoint[0];
  vec[1] = vertex1[1] - startpoint[1];
  vec[2] = 0.0f;
  *scale = dotproduct(vec, normal);
  vec[0] = endpoint[0] - startpoint[0];
  vec[1] = endpoint[1] - startpoint[1];
  vec[2] = 0.0f;
  float denominator = dotproduct(vec, normal);
  if (denominator == 0.0f)
    return 0;
  *scale /= denominator;

  scaleaddvectors(intersectpoint, startpoint, vec, *scale);

  vec[0] = intersectpoint[0] - vertex1[0];
  vec[1] = intersectpoint[1] - vertex1[1];
  vec[2] = 0.0f;

  vec2[0] = vertex2[0] - vertex1[0];
  vec2[1] = vertex2[1] - vertex1[1];
  vec2[2] = 0.0f;

  if (dotproduct(vec, vec2) < 0.0f)
    return (0);

  vec[0] = intersectpoint[0] - vertex2[0];
  vec[1] = intersectpoint[1] - vertex2[1];
  vec[2] = 0.0f;

  vec2[0] = vertex1[0] - vertex2[0];
  vec2[1] = vertex1[1] - vertex2[1];
  vec2[2] = 0.0f;

  if (dotproduct(vec, vec2) < 0.0f)
    return (0);

  if (unit)
    copyvector(normal, unit);
  else
    normalizevector(normal, normal);
  return 1;
}

int lineintersectline2(float *intersectpoint, float *normal, float *scale, float *startpoint, float *endpoint,
                       float *vertex1, float *vertex2)
{
  return intersectedge(intersectpoint, normal, scale, startpoint, endpoint, vertex1, vertex2, NULL);
}
