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

#include "../config.h"
#include "../video/opengl.h"

#if defined(LINUX) || defined(MAC)
#include <unistd.h>
#endif

#include "../game/animation.h"
#include "../game/block.h"
#include "../game/config.h"
#include "../game/debug.h"
#include "../game/editor.h"
#include "../game/game.h"
#include "../game/gameobject.h"
#include "../game/level.h"
#include "../game/mainmenu.h"
#include "../game/physics.h"
#include "../game/socket.h"
#include "../math/vector.h"
#include "../physics/particle.h"
#include "../sdl/endian.h"
#include "../sdl/file.h"
#include "../video/texture.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

unsigned int cryptdata[1048576];

int textureused[512];

_collision collision;

int levelblocknum;
float levelfriction;

_level level;

int lineintersectlevel(float *intersectpoint, float *normal, float *scale, float *startpoint, float *endpoint)
{
  int count, count2, count3;
  int blocknum;
  int min[2], max[2];
  float vec[3], vec2[3] /*,vec3[3],vec4[3]*/;
  float intersectpointtemp[3];
  float normaltemp[3];
  float scaletemp;

  for (count = 0; count < 2; count++)
  {
    if (startpoint[count] < endpoint[count])
    {
      min[count] = startpoint[count];
      max[count] = endpoint[count];
    }
    else
    {
      min[count] = endpoint[count];
      max[count] = startpoint[count];
    }
    if (min[count] < 0)
      min[count] = 0;
    if (max[count] < 0)
      max[count] = 0;
    if (min[count] > 255)
      min[count] = 255;
    if (max[count] > 255)
      max[count] = 255;
  }

  *scale = 1.0f;

  for (count = min[1]; count <= max[1]; count++)
    for (count2 = min[0]; count2 <= max[0]; count2++)
    {
      blocknum = level.grid[count][count2];
      if (level.gridmod[count][count2] != 0)
        blocknum = 0;

      for (count3 = 0; count3 < block[blocknum].numoflines; count3++)
        if (((level.gridflags[count][count2] >> count3) & 1) == 0)
        {
          vec[0]  = (float)count2 + block[blocknum].line[count3][0];
          vec[1]  = (float)count + block[blocknum].line[count3][1];
          vec[2]  = 0.0f;
          vec2[0] = (float)count2 + block[blocknum].line[count3][2];
          vec2[1] = (float)count + block[blocknum].line[count3][3];
          vec2[2] = 0.0f;
          if (intersectedge(intersectpointtemp, normaltemp, &scaletemp, startpoint, endpoint, vec, vec2,
                            block[blocknum].normal[count3]))
            if (scaletemp < *scale)
            {
              collision.blocknum = blocknum;
              collision.blockx   = count2;
              collision.blocky   = count;
              collision.friction = block[blocknum].friction;
              copyvector(intersectpoint, intersectpointtemp);
              copyvector(normal, normaltemp);
              *scale = scaletemp;
              /*
              subtractvectors(vec3,endpoint,vec);
              subtractvectors(vec4,vec2,vec);
              if (dotproduct(vec3,vec4)>0.0f)
                {
                subtractvectors(vec3,endpoint,vec2);
                subtractvectors(vec4,vec,vec2);
                if (dotproduct(vec3,vec4)>0.0f)
                  {
                  copyvector(intersectpoint,intersectpointtemp);
                  copyvector(normal,normaltemp);
                  *scale=scaletemp;
                  }
                }
              */
            }
        }
    }
  if (*scale < 1.0f)
    return (1);

  return (0);
}

void savelevel(char *filename)
{
  int count, count2, count3;
  int blocknum;
  int changeddir;
  int version;
  FILE *fp;
  char filepath[256];

  for (count = 0; count < 256; count++)
    textureused[count] = 1;

  for (count = 0; count < 256; count++)
    for (count2 = 0; count2 < 256; count2++)
    {
      blocknum              = level.backgrid[count][count2];
      textureused[blocknum] = 1;
      if (block[blocknum].animation != 0)
        for (count3 = 1; count3 <= block[blocknum].animation; count3++)
          textureused[blocknum + count3] = 1;

      blocknum              = level.grid[count][count2];
      textureused[blocknum] = 1;
      if (block[blocknum].animation != 0)
        for (count3 = 1; count3 <= block[blocknum].animation; count3++)
          textureused[blocknum + count3] = 1;

      blocknum              = level.foregrid[count][count2];
      textureused[blocknum] = 1;
      if (block[blocknum].animation != 0)
        for (count3 = 1; count3 <= block[blocknum].animation; count3++)
          textureused[blocknum + count3] = 1;
    }

  /*
  for (count=0;count<256;count++)
  if (!textureused[count])
    texture[count].sizex=0;
  */

  strcpy(filepath, gishDataPath);
  strcpy(filepath, "level/");
  strcpy(filepath, filename);

  if ((fp = fopen(filepath, "wb")) != NULL)
  {
    version = 11;

    fwrite2(&version, 4, 1, fp);
    fwrite2(level.background, 1, 32, fp);
    fwrite2(&level.tileset, 4, 1, fp);
    fwrite2(&level.gametype, 4, 1, fp);
    fwrite2(&level.time, 4, 1, fp);
    fwrite2(level.area, 4, 64 * 4, fp);

    fwrite2(level.backgrid, 1, 256 * 256, fp);

    fwrite2(level.grid, 1, 256 * 256, fp);

    fwrite2(level.foregrid, 1, 256 * 256, fp);

    fwrite2(level.startposition, 4, 3, fp);
    fwrite2(level.ambient, 4, 12, fp);
    fwrite2(&level.numofobjects, 4, 1, fp);
    for (count = 0; count < level.numofobjects; count++)
    {
      fwrite2(&level.object[count].type, 4, 1, fp);
      fwrite2(&level.object[count].texturenum, 4, 1, fp);
      fwrite2(&level.object[count].link, 4, 1, fp);
      fwrite2(level.object[count].position, 4, 3, fp);
      fwrite2(&level.object[count].angle, 4, 1, fp);
      fwrite2(level.object[count].size, 4, 2, fp);
      fwrite2(&level.object[count].mass, 4, 1, fp);
      fwrite2(&level.object[count].friction, 4, 1, fp);
      fwrite2(&level.object[count].lighttype, 4, 1, fp);
      fwrite2(level.object[count].lightcolor, 4, 3, fp);
      fwrite2(&level.object[count].lightintensity, 4, 1, fp);
      fwrite2(&level.object[count].ai, 4, 1, fp);
    }
    fwrite2(&level.numofropes, 4, 1, fp);
    for (count = 0; count < level.numofropes; count++)
    {
      fwrite2(&level.rope[count].type, 4, 1, fp);
      fwrite2(&level.rope[count].texturenum, 4, 1, fp);
      fwrite2(&level.rope[count].obj1, 4, 1, fp);
      fwrite2(&level.rope[count].obj1part, 4, 1, fp);
      fwrite2(&level.rope[count].obj2, 4, 1, fp);
      fwrite2(&level.rope[count].obj2part, 4, 1, fp);
    }

    for (count = 1; count < 251; count++)
    {
      if (textureused[count])
      {
        if (debug_level_saveload)
          printf("Saving %i as ", count);
        if (texture[count].filename[0] != 0)
        {
          int filenameLength;
          if (debug_level_saveload)
            printf("\"%s\"...\n", texture[count].filename);
          filenameLength = -strlen(texture[count].filename);
          // length = -1;
          fwrite2(&filenameLength, 4, 1, fp);
          filenameLength = abs(filenameLength);
          fwrite2(texture[count].filename, 1, filenameLength, fp);
          fflush(fp);
        }
        else
        {
          if (debug_level_saveload)
            printf("blob: ");
          fwrite2(&texture[count].sizex, 4, 1, fp);
          if (texture[count].sizex == 0)
          {
            if (debug_level_saveload)
              printf("empty\n");
          }
          else
          {
            if (debug_level_saveload)
              printf("%ix%i\n", texture[count].sizex, texture[count].sizey);
            fwrite2(&texture[count].sizey, 4, 1, fp);
            fwrite2(&texture[count].magfilter, 4, 1, fp);
            fwrite2(&texture[count].minfilter, 4, 1, fp);
            fwrite2(texture[count].rgba[0], 4, texture[count].sizex * texture[count].sizey, fp);
          }
        }
      }
      else
      {
        count2 = 0;
        fwrite2(&count2, 4, 1, fp);
      }

      fwrite2(&block[count].numoflines, 4, 1, fp);
      for (count2 = 0; count2 < block[count].numoflines; count2++)
        fwrite2(block[count].line[count2], 4, 8, fp);
      fwrite2(&block[count].friction, 4, 1, fp);
      fwrite2(&block[count].breakpoint, 4, 1, fp);
      fwrite2(&block[count].middamage, 4, 1, fp);
      fwrite2(&block[count].foredamage, 4, 1, fp);
      fwrite2(&block[count].density, 4, 1, fp);
      fwrite2(&block[count].drag, 4, 1, fp);
      fwrite2(&block[count].animation, 4, 1, fp);
      fwrite2(&block[count].animationspeed, 4, 1, fp);
    }

    fclose(fp);
  }
}

/* Slot layout (see the texture loaders):
     0..255   level block tiles + item pickup icons
     660..671 level backdrop (12 256x256 pieces)
   Those are replaced on every level load.  Delete the old GPU objects first
   so the driver releases the previous level's texture memory; otherwise the
   next level's working set has to share the heap with the dead level's
   textures and starts ghosting/re-uploading every frame. */
static void unloadleveltextures(void)
{
  int count;

  /* Return the previous atlas CPU buffer (2 MB) before this level's
     textures are loaded; the GPU atlas is rebuilt at the end of
     loadlevel(). */
  freelevelatlaspixels();
#if defined(GISH_INSTRUMENT)
  int slots = 0;
  unsigned long long bytes = 0;
  int anislots = 0;
  unsigned long long anibytes = 0;

  for (count = 0; count < 256; count++)
    if (texture[count].sizex > 0 && texture[count].sizey > 0)
    {
      slots++;
      bytes += (unsigned long long)texture[count].sizex * (unsigned long long)texture[count].sizey * 4ULL;
    }
  for (count = 660; count < 672; count++)
    if (texture[count].sizex > 0 && texture[count].sizey > 0)
    {
      slots++;
      bytes += (unsigned long long)texture[count].sizex * (unsigned long long)texture[count].sizey * 4ULL;
    }
  for (count = 1024; count < numofanimations && count < 2048; count++)
    if (texture[count].sizex > 0 && texture[count].sizey > 0)
    {
      anislots++;
      anibytes += (unsigned long long)texture[count].sizex * (unsigned long long)texture[count].sizey * 4ULL;
    }
#endif

  for (count = 0; count < 256; count++)
    unloadtexture(count);
  for (count = 660; count < 672; count++)
    unloadtexture(count);

  /* Enemy animation frames occupy 1024..numofanimations-1.  They used to be
     loaded once per enemy type and kept for the rest of the run: all 17 types
     are 554 frames, roughly 46 MB of GPU textures plus the same amount again
     in the CPU-side copies the loader keeps.  That is permanent pressure on
     the texture heap, and it leaves hundreds of extra texture objects alive
     for every pass to switch between.

     setuplevel() only marks a type for loading when animation[].loaded is 0,
     so the slots, the flags and the slot counter all have to be dropped
     together.  Ordering is safe: loadlevel() runs this, then gameloop() calls
     setuplevel() (which marks the types this level places) and that calls
     loadanimations(), all before setupgame() builds any object.  Nothing can
     reference a freed frame in between. */
  for (count = 1024; count < numofanimations && count < 2048; count++)
    unloadtexture(count);
  for (count = 0; count < 128; count++)
    animation[count].loaded = 0;
  numofanimations = 1024;

#if defined(GISH_INSTRUMENT)
  perf_mark("level textures unloaded: %d slots %.1f MB, %d animation frames %.1f MB", slots,
            (double)bytes / (1024.0 * 1024.0), anislots, (double)anibytes / (1024.0 * 1024.0));
#endif
}

static void loadtileset(void);

static void prepareleveltextures(void)
{
  static int loaded;
  unloadleveltextures();
  if (loaded)
    resetglcontext();
  loaded = 1;
  primeglzsbuffer();

  /* Retro pixelation levels (64/65) run unmultisampled for the whole level,
     set here once per load on the fresh surface (the options menu is only
     reachable from the main menu, so this cannot change mid-level).  The
     level pass is read back with glCopyTexImage2D in gameloop(); with MSAA
     on, the driver's AA resolve during that mid-scene kick corrupts the
     copied surface (stripes) and costs more than the copy itself, and 4x AA
     is invisible under the pixelation upscale anyway.  primeglzsbuffer()
     above must run first, while MSAA is still enabled. */
  if (config.warpzonepixelation && (game.levelnum == 64 || game.levelnum == 65))
    glDisable(GL_MULTISAMPLE);
  else
    glEnable(GL_MULTISAMPLE);
}

void loadlevel(char *filename)
{
  int count, count2;
  int version = -1;
  int leveltexturesunloaded = 0;
  unsigned int x /*,y*/;
  FILE *fp;
  char filepath[256];

  perf_mark("loadlevel begin %s", filename);

  x                              = 0x17AF2E03;
  fix_boss_logic_when_lights_off = 0;

  strcpy(filepath, gishDataPath);
  strcat(filepath, "level/");
  strcat(filepath, filename);

  if ((fp = fopen(filepath, "rb")) != NULL)
  {
    version = -1;
    fread2(&version, 4, 1, fp);
    if (version < 0 || version == 7 || version == 8 || version > 11)
    {
      fclose(fp);
      return;
    }

    if (version == 9)
    {
      strcpy(editor.filename, filename);

      fread2(level.background, 1, 32, fp);
      fread2(&level.tileset, 4, 1, fp);
      fread2(&level.gametype, 4, 1, fp);
      fread2(&level.time, 4, 1, fp);
      fread2(level.area, 4, 64 * 4, fp);

      fread2(level.backgrid, 1, 256 * 256, fp);
      memcpy(cryptdata, level.backgrid, 256 * 256);
      decryptdata(x, 256 * 256 / 4);
      memcpy(level.backgrid, cryptdata, 256 * 256);

      fread2(level.grid, 1, 256 * 256, fp);
      memcpy(cryptdata, level.grid, 256 * 256);
      decryptdata(x, 256 * 256 / 4);
      memcpy(level.grid, cryptdata, 256 * 256);

      fread2(level.foregrid, 1, 256 * 256, fp);
      memcpy(cryptdata, level.foregrid, 256 * 256);
      decryptdata(x, 256 * 256 / 4);
      memcpy(level.foregrid, cryptdata, 256 * 256);

      fread2(level.startposition, 4, 3, fp);
      fread2(level.ambient, 4, 12, fp);
      fread2(&level.numofobjects, 4, 1, fp);

      // EXL: Patch for lights off
      if (!lighting_enabled)
      {
        if ((strcmp(filename, "cave6.lvl") == 0) || (strcmp(filename, "twilight5.lvl") == 0))
        {
          float ambient[4][3] = {{0.150000, 0.250000, 0.150000},
                                 {0.600000, 0.700000, 0.600000},
                                 {0.600000, 0.700000, 0.600000},
                                 {0.200000, 0.600000, 0.200000}};
          memcpy(level.ambient, ambient, sizeof(ambient));
          fix_boss_logic_when_lights_off = 1;
        }
      }

      if (level.numofobjects < 0 || level.numofobjects >= 256)
      {
        fclose(fp);
        return;
      }
      for (count = 0; count < level.numofobjects; count++)
      {
        fread2(&level.object[count].type, 4, 1, fp);
        fread2(&level.object[count].texturenum, 4, 1, fp);
        fread2(&level.object[count].link, 4, 1, fp);
        fread2(level.object[count].position, 4, 3, fp);
        fread2(&level.object[count].angle, 4, 1, fp);
        fread2(level.object[count].size, 4, 2, fp);
        fread2(&level.object[count].mass, 4, 1, fp);
        fread2(&level.object[count].friction, 4, 1, fp);
        fread2(&level.object[count].lighttype, 4, 1, fp);
        fread2(level.object[count].lightcolor, 4, 3, fp);
        fread2(&level.object[count].lightintensity, 4, 1, fp);
        fread2(&level.object[count].ai, 4, 1, fp);
      }
      fread2(&level.numofropes, 4, 1, fp);
      if (level.numofropes < 0 || level.numofropes >= 1024)
      {
        fclose(fp);
        return;
      }
      for (count = 0; count < level.numofropes; count++)
      {
        fread2(&level.rope[count].type, 4, 1, fp);
        fread2(&level.rope[count].texturenum, 4, 1, fp);
        fread2(&level.rope[count].obj1, 4, 1, fp);
        fread2(&level.rope[count].obj1part, 4, 1, fp);
        fread2(&level.rope[count].obj2, 4, 1, fp);
        fread2(&level.rope[count].obj2part, 4, 1, fp);
      }
      /* Header validated: now drop the previous level's textures before
         this level's texture loop overwrites the slots. */
      prepareleveltextures();
      leveltexturesunloaded = 1;

      for (count = 1; count < 251; count++)
      {
        fread2(&texture[count].sizex, 4, 1, fp);
        if (texture[count].sizex < 0 || texture[count].sizex >= 1024)
        {
          fclose(fp);
          return;
        }
        if (texture[count].sizex != 0)
        {
          fread2(&texture[count].sizey, 4, 1, fp);
          fread2(&texture[count].magfilter, 4, 1, fp);
          fread2(&texture[count].minfilter, 4, 1, fp);
          free(texture[count].rgba[0]);
          texture[count].rgba[0] = (unsigned int *)malloc(texture[count].sizex * texture[count].sizey * 4);
          fread(texture[count].rgba[0], 4, texture[count].sizex * texture[count].sizey, fp);
          memcpy(cryptdata, texture[count].rgba[0], 4 * texture[count].sizex * texture[count].sizey);
          decryptdata(x, 4 * texture[count].sizex * texture[count].sizey / 4);
          memcpy(texture[count].rgba[0], cryptdata, 4 * texture[count].sizex * texture[count].sizey);

          texture[count].mipmaplevels = 1;
          texture[count].format       = GL_RGBA;
          texture[count].alphamap     = 0;
          texture[count].normalmap    = 0;
          texture[count].glossmap     = 0;
          texture[count].wraps        = GL_CLAMP_TO_EDGE;
          texture[count].wrapt        = GL_CLAMP_TO_EDGE;
          texture[count].magfilter    = GL_LINEAR;
          texture[count].minfilter    = GL_LINEAR;

          if ((texture[count].sizex & (texture[count].sizex - 1)) == 0)
            if ((texture[count].sizey & (texture[count].sizey - 1)) == 0)
              setupleveltexture(count);
        }

        fread2(&block[count].numoflines, 4, 1, fp);
        if (block[count].numoflines < 0 || block[count].numoflines >= 64)
        {
          fclose(fp);
          return;
        }
        for (count2 = 0; count2 < block[count].numoflines; count2++)
          fread2(block[count].line[count2], 4, 8, fp);
        fread2(&block[count].friction, 4, 1, fp);
        fread2(&block[count].breakpoint, 4, 1, fp);
        fread2(&block[count].middamage, 4, 1, fp);
        fread2(&block[count].foredamage, 4, 1, fp);
        fread2(&block[count].density, 4, 1, fp);
        fread2(&block[count].drag, 4, 1, fp);
        fread2(&block[count].animation, 4, 1, fp);
        fread2(&block[count].animationspeed, 4, 1, fp);
      }
    }
    if (version == 10)
    {
      strcpy(editor.filename, filename);

      fread2(level.background, 1, 32, fp);
      fread2(&level.tileset, 4, 1, fp);
      fread2(&level.gametype, 4, 1, fp);
      fread2(&level.time, 4, 1, fp);
      fread2(level.area, 4, 64 * 4, fp);

      fread2(level.backgrid, 1, 256 * 256, fp);

      fread2(level.grid, 1, 256 * 256, fp);

      fread2(level.foregrid, 1, 256 * 256, fp);

      fread2(level.startposition, 4, 3, fp);
      fread2(level.ambient, 4, 12, fp);
      fread2(&level.numofobjects, 4, 1, fp);

      // EXL: Patch for lights off
      if (!lighting_enabled)
      {
        if ((strcmp(filename, "cave6.lvl") == 0) || (strcmp(filename, "twilight5.lvl") == 0))
        {
          float ambient[4][3] = {{0.150000, 0.250000, 0.150000},
                                 {0.600000, 0.700000, 0.600000},
                                 {0.600000, 0.700000, 0.600000},
                                 {0.200000, 0.600000, 0.200000}};
          memcpy(level.ambient, ambient, sizeof(ambient));
          fix_boss_logic_when_lights_off = 1;
        }
      }

      if (level.numofobjects < 0 || level.numofobjects >= 256)
      {
        fclose(fp);
        return;
      }
      for (count = 0; count < level.numofobjects; count++)
      {
        fread2(&level.object[count].type, 4, 1, fp);
        fread2(&level.object[count].texturenum, 4, 1, fp);
        fread2(&level.object[count].link, 4, 1, fp);
        fread2(level.object[count].position, 4, 3, fp);
        fread2(&level.object[count].angle, 4, 1, fp);
        fread2(level.object[count].size, 4, 2, fp);
        fread2(&level.object[count].mass, 4, 1, fp);
        fread2(&level.object[count].friction, 4, 1, fp);
        fread2(&level.object[count].lighttype, 4, 1, fp);
        fread2(level.object[count].lightcolor, 4, 3, fp);
        fread2(&level.object[count].lightintensity, 4, 1, fp);
        fread2(&level.object[count].ai, 4, 1, fp);
      }
      fread2(&level.numofropes, 4, 1, fp);
      if (level.numofropes < 0 || level.numofropes >= 1024)
      {
        fclose(fp);
        return;
      }
      for (count = 0; count < level.numofropes; count++)
      {
        fread2(&level.rope[count].type, 4, 1, fp);
        fread2(&level.rope[count].texturenum, 4, 1, fp);
        fread2(&level.rope[count].obj1, 4, 1, fp);
        fread2(&level.rope[count].obj1part, 4, 1, fp);
        fread2(&level.rope[count].obj2, 4, 1, fp);
        fread2(&level.rope[count].obj2part, 4, 1, fp);
      }
      /* Header validated: now drop the previous level's textures before
         this level's texture loop overwrites the slots. */
      prepareleveltextures();
      leveltexturesunloaded = 1;

      for (count = 1; count < 251; count++)
      {
        fread2(&texture[count].sizex, 4, 1, fp);
        if (texture[count].sizex < 0 || texture[count].sizex >= 1024)
        {
          fclose(fp);
          return;
        }
        if (texture[count].sizex != 0)
        {
          fread2(&texture[count].sizey, 4, 1, fp);
          fread2(&texture[count].magfilter, 4, 1, fp);
          fread2(&texture[count].minfilter, 4, 1, fp);
          free(texture[count].rgba[0]);
          texture[count].rgba[0] = (unsigned int *)malloc(texture[count].sizex * texture[count].sizey * 4);
          fread(texture[count].rgba[0], 4, texture[count].sizex * texture[count].sizey, fp);

          texture[count].mipmaplevels = 1;
          texture[count].format       = GL_RGBA;
          texture[count].alphamap     = 0;
          texture[count].normalmap    = 0;
          texture[count].glossmap     = 0;
          texture[count].wraps        = GL_CLAMP_TO_EDGE;
          texture[count].wrapt        = GL_CLAMP_TO_EDGE;
          texture[count].magfilter    = GL_LINEAR;
          texture[count].minfilter    = GL_LINEAR;

          if ((texture[count].sizex & (texture[count].sizex - 1)) == 0)
            if ((texture[count].sizey & (texture[count].sizey - 1)) == 0)
              setupleveltexture(count);
        }

        fread2(&block[count].numoflines, 4, 1, fp);
        if (block[count].numoflines < 0 || block[count].numoflines >= 64)
        {
          fclose(fp);
          return;
        }
        for (count2 = 0; count2 < block[count].numoflines; count2++)
          fread2(block[count].line[count2], 4, 8, fp);
        fread2(&block[count].friction, 4, 1, fp);
        fread2(&block[count].breakpoint, 4, 1, fp);
        fread2(&block[count].middamage, 4, 1, fp);
        fread2(&block[count].foredamage, 4, 1, fp);
        fread2(&block[count].density, 4, 1, fp);
        fread2(&block[count].drag, 4, 1, fp);
        fread2(&block[count].animation, 4, 1, fp);
        fread2(&block[count].animationspeed, 4, 1, fp);
      }
    }
    if (version == 11)
    {
      strcpy(editor.filename, filename);

      fread2(level.background, 1, 32, fp);
      fread2(&level.tileset, 4, 1, fp);
      fread2(&level.gametype, 4, 1, fp);
      fread2(&level.time, 4, 1, fp);
      fread2(level.area, 4, 64 * 4, fp);

      fread2(level.backgrid, 1, 256 * 256, fp);

      fread2(level.grid, 1, 256 * 256, fp);

      fread2(level.foregrid, 1, 256 * 256, fp);

      fread2(level.startposition, 4, 3, fp);
      fread2(level.ambient, 4, 12, fp);
      fread2(&level.numofobjects, 4, 1, fp);

      // EXL: Patch for lights off
      if (!lighting_enabled)
      {
        if ((strcmp(filename, "cave6.lvl") == 0) || (strcmp(filename, "twilight5.lvl") == 0))
        {
          float ambient[4][3] = {{0.150000, 0.250000, 0.150000},
                                 {0.600000, 0.700000, 0.600000},
                                 {0.600000, 0.700000, 0.600000},
                                 {0.200000, 0.600000, 0.200000}};
          memcpy(level.ambient, ambient, sizeof(ambient));
          fix_boss_logic_when_lights_off = 1;
        }
      }

      if (level.numofobjects < 0 || level.numofobjects >= 256)
      {
        fclose(fp);
        return;
      }
      for (count = 0; count < level.numofobjects; count++)
      {
        fread2(&level.object[count].type, 4, 1, fp);
        fread2(&level.object[count].texturenum, 4, 1, fp);
        fread2(&level.object[count].link, 4, 1, fp);
        fread2(level.object[count].position, 4, 3, fp);
        fread2(&level.object[count].angle, 4, 1, fp);
        fread2(level.object[count].size, 4, 2, fp);
        fread2(&level.object[count].mass, 4, 1, fp);
        fread2(&level.object[count].friction, 4, 1, fp);
        fread2(&level.object[count].lighttype, 4, 1, fp);
        fread2(level.object[count].lightcolor, 4, 3, fp);
        fread2(&level.object[count].lightintensity, 4, 1, fp);
        fread2(&level.object[count].ai, 4, 1, fp);
      }
      fread2(&level.numofropes, 4, 1, fp);
      if (level.numofropes < 0 || level.numofropes >= 1024)
      {
        fclose(fp);
        return;
      }
      for (count = 0; count < level.numofropes; count++)
      {
        fread2(&level.rope[count].type, 4, 1, fp);
        fread2(&level.rope[count].texturenum, 4, 1, fp);
        fread2(&level.rope[count].obj1, 4, 1, fp);
        fread2(&level.rope[count].obj1part, 4, 1, fp);
        fread2(&level.rope[count].obj2, 4, 1, fp);
        fread2(&level.rope[count].obj2part, 4, 1, fp);
      }
      /* Header validated: now drop the previous level's textures before
         this level's texture loop overwrites the slots. */
      prepareleveltextures();
      leveltexturesunloaded = 1;

      for (count = 1; count < 251; count++)
      {
        if (debug_level_saveload)
          printf("Loading %i as ", count);
        fread2(&texture[count].sizex, 4, 1, fp);
        if (texture[count].sizex < 0)
        {
          int filenameLength = abs(texture[count].sizex);
          char filename[256];
          memset(filename, 0, 256);
          fread2(filename, 1, filenameLength, fp);

          if (debug_level_saveload)
            printf("\"%s\"...\n", filename);
          loadtexturetga(count, filename, 0, GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE, GL_LINEAR, GL_LINEAR);
        }
        else
        {
          if (debug_level_saveload)
            printf("blob: ");
          memset(texture[count].filename, 0, sizeof(texture[count].filename));
          if (texture[count].sizex >= 1024)
          {
            if (debug_level_saveload)
              printf("Invalid blob!\n");
            fclose(fp);
            return;
          }
          if (texture[count].sizex == 0)
          {
            if (debug_level_saveload)
              printf("empty\n");
          }
          else
          {
            fread2(&texture[count].sizey, 4, 1, fp);
            fread2(&texture[count].magfilter, 4, 1, fp);
            fread2(&texture[count].minfilter, 4, 1, fp);
            free(texture[count].rgba[0]);
            texture[count].rgba[0] = (unsigned int *)malloc(texture[count].sizex * texture[count].sizey * 4);
            fread(texture[count].rgba[0], 4, texture[count].sizex * texture[count].sizey, fp);

            texture[count].mipmaplevels = 1;
            texture[count].format       = GL_RGBA;
            texture[count].alphamap     = 0;
            texture[count].normalmap    = 0;
            texture[count].glossmap     = 0;
            texture[count].wraps        = GL_CLAMP_TO_EDGE;
            texture[count].wrapt        = GL_CLAMP_TO_EDGE;
            texture[count].magfilter    = GL_LINEAR;
            texture[count].minfilter    = GL_LINEAR;

            if (debug_level_saveload)
              printf("%ix%i...\n", texture[count].sizex, texture[count].sizey);

            if ((texture[count].sizex & (texture[count].sizex - 1)) == 0)
              if ((texture[count].sizey & (texture[count].sizey - 1)) == 0)
                setupleveltexture(count);
          }
        }

        fread2(&block[count].numoflines, 4, 1, fp);
        if (block[count].numoflines < 0 || block[count].numoflines >= 64)
        {
          fclose(fp);
          return;
        }
        for (count2 = 0; count2 < block[count].numoflines; count2++)
          fread2(block[count].line[count2], 4, 8, fp);
        fread2(&block[count].friction, 4, 1, fp);
        fread2(&block[count].breakpoint, 4, 1, fp);
        fread2(&block[count].middamage, 4, 1, fp);
        fread2(&block[count].foredamage, 4, 1, fp);
        fread2(&block[count].density, 4, 1, fp);
        fread2(&block[count].drag, 4, 1, fp);
        fread2(&block[count].animation, 4, 1, fp);
        fread2(&block[count].animationspeed, 4, 1, fp);
      }
    }

    fclose(fp);

    /* Versions without a texture loop above (pre-7) still
       need the previous level's textures dropped before loading new ones. */
    if (!leveltexturesunloaded)
      prepareleveltextures();

    if (version < 7)
      loadtileset();
    else
    {
      lasttextureloaded[0] = 0;
      if (level.background[0] != 0)
        loadbackground(660, level.background);
    }

    loadtexturetga(251, "oneup.tga", 0, GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE, GL_LINEAR, GL_LINEAR);
    loadtexturetga(252, "tarball.tga", 0, GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE, GL_LINEAR, GL_LINEAR);
    loadtexturetga(253, "amber1.tga", 0, GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE, GL_LINEAR, GL_LINEAR);
    loadtexturetga(254, "amber2.tga", 0, GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE, GL_LINEAR, GL_LINEAR);
    loadtexturetga(255, "amber3.tga", 0, GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE, GL_LINEAR, GL_LINEAR);

#if defined(GISH_INSTRUMENT)
    perf_mark("atlas built: %d tiles", buildlevelatlas());
#else
    buildlevelatlas();
#endif

    perf_mark("loadlevel done %s gametype %d tileset %d", filename, level.gametype, level.tileset);
  }
}

void createlevel(void)
{
  int count, count2;

  memset(&level, 0, sizeof(level));

  for (count = 0; count < 256; count++)
    for (count2 = 0; count2 < 256; count2++)
      level.backgrid[count][count2] = 1;
  for (count = 0; count < 256; count++)
    for (count2 = 0; count2 < 256; count2++)
      level.grid[count][count2] = 2;
  for (count = 128 - 4; count < 128 + 4; count++)
    for (count2 = 128 - 8; count2 < 128 + 8; count2++)
      level.grid[count][count2] = 0;

  level.ambient[0][0] = 0.25f;
  level.ambient[0][1] = 0.25f;
  level.ambient[0][2] = 0.25f;

  level.ambient[1][0] = 0.5f;
  level.ambient[1][1] = 0.5f;
  level.ambient[1][2] = 0.5f;

  level.ambient[2][0] = 0.5f;
  level.ambient[2][1] = 0.5f;
  level.ambient[2][2] = 0.5f;

  level.ambient[3][0] = 1.0f;
  level.ambient[3][1] = 1.0f;
  level.ambient[3][2] = 1.0f;

  level.object[0].type        = 1;
  level.object[0].position[0] = 127.5f;
  level.object[0].position[1] = 127.5f;
  level.object[0].position[2] = 0.0f;
  level.numofobjects          = 1;

  prepareleveltextures();
  loadleveltextures();

  loadtexturetga(251, "oneup.tga", 0, GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE, GL_LINEAR, GL_LINEAR);
  loadtexturetga(252, "tarball.tga", 0, GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE, GL_LINEAR, GL_LINEAR);
  loadtexturetga(253, "amber1.tga", 0, GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE, GL_LINEAR, GL_LINEAR);
  loadtexturetga(254, "amber2.tga", 0, GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE, GL_LINEAR, GL_LINEAR);
  loadtexturetga(255, "amber3.tga", 0, GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE, GL_LINEAR, GL_LINEAR);

  editor.filename[0] = 0;
}

void getlevellines(int objectnum)
{
  int count, count2, count3;
  int min[2], max[2];
  int blocknum;
  float vec[3];
  float normal[3];

  numoflevellines = 0;

  for (count2 = 0; count2 < 2; count2++)
  {
    min[count2] = object[objectnum].position[count2];
    max[count2] = object[objectnum].position[count2];
  }

  for (count = 0; count < object[objectnum].numofparticles; count++)
  {
    for (count2 = 0; count2 < 2; count2++)
    {
      if (min[count2] > particle[object[objectnum].particle[count]].position[count2])
        min[count2] = particle[object[objectnum].particle[count]].position[count2];
      if (max[count2] < particle[object[objectnum].particle[count]].position[count2])
        max[count2] = particle[object[objectnum].particle[count]].position[count2];
    }
  }

  for (count = min[1]; count <= max[1]; count++)
    for (count2 = min[0]; count2 <= max[0]; count2++)
    {
      blocknum = level.grid[count][count2];
      if (level.gridmod[count][count2] != 0)
        blocknum = 0;
      for (count3 = 0; count3 < block[blocknum].numoflines; count3++)
        if (((level.gridflags[count][count2] >> count3) & 1) == 0)
        {
          vec[0] = (float)count2 + (block[blocknum].line[count3][0] + block[blocknum].line[count3][2]) * 0.5f;
          vec[1] = (float)count + (block[blocknum].line[count3][1] + block[blocknum].line[count3][3]) * 0.5f;
          vec[2] = 0.0f;
          vec[0] += (block[blocknum].line[count3][3] - block[blocknum].line[count3][1]) * 0.5f;
          vec[1] -= (block[blocknum].line[count3][2] - block[blocknum].line[count3][0]) * 0.5f;

          copyvector(normal, block[blocknum].normal[count3]);

          /* Each edge contributes two half-lines. */
          if (numoflevellines + 2 > (int)(sizeof(levelline) / sizeof(levelline[0])))
            return;
          levelline[numoflevellines].line[0][0] = vec[0];
          levelline[numoflevellines].line[0][1] = vec[1];
          levelline[numoflevellines].line[0][2] = 0.0f;
          levelline[numoflevellines].line[1][0] = (float)count2 + block[blocknum].line[count3][0];
          levelline[numoflevellines].line[1][1] = (float)count + block[blocknum].line[count3][1];
          levelline[numoflevellines].line[1][2] = 0.0f;
          copyvector(levelline[numoflevellines].normal, normal);
          levelline[numoflevellines].friction = block[blocknum].friction;
          levelline[numoflevellines].blocknum = blocknum;
          levelline[numoflevellines].blockx   = count2;
          levelline[numoflevellines].blocky   = count;
          numoflevellines++;

          levelline[numoflevellines].line[0][0] = vec[0];
          levelline[numoflevellines].line[0][1] = vec[1];
          levelline[numoflevellines].line[0][2] = 0.0f;
          levelline[numoflevellines].line[1][0] = (float)count2 + block[blocknum].line[count3][2];
          levelline[numoflevellines].line[1][1] = (float)count + block[blocknum].line[count3][3];
          levelline[numoflevellines].line[1][2] = 0.0f;
          copyvector(levelline[numoflevellines].normal, normal);
          levelline[numoflevellines].friction = block[blocknum].friction;
          levelline[numoflevellines].blocknum = blocknum;
          levelline[numoflevellines].blockx   = count2;
          levelline[numoflevellines].blocky   = count;
          numoflevellines++;
        }
    }
}

void setuplevellines(int xstart, int ystart, int xend, int yend)
{
  int count, count2, count3, count4;
  int blocknum, blocknum2;

  /* Partial calls only update shared-edge masks after a tile changes.
     The geometry belongs to the tileset and is constant for the level. */
  if (xstart <= 1 && ystart <= 1 && xend >= 254 && yend >= 254)
    for (int b = 0; b < 256; b++)
      for (int edge = 0; edge < block[b].numoflines; edge++)
      {
        float *line = block[b].line[edge], *n = block[b].normal[edge];
        n[0] = line[1] - line[3];
        n[1] = line[2] - line[0];
        n[2] = 0.0f;
        normalizevector(n, n);
      }

  if (xstart < 1)
    xstart = 1;
  if (ystart < 1)
    ystart = 1;
  if (xend > 254)
    xend = 254;
  if (yend > 254)
    yend = 254;

  for (count = ystart; count <= yend; count++)
    for (count2 = xstart; count2 <= xend; count2++)
    {
      level.gridflags[count][count2] = 0;

      blocknum = level.grid[count][count2];

      for (count3 = 0; count3 < block[blocknum].numoflines; count3++)
      {
        if (level.gridmod[count - 1][count2] == 0)
        {
          blocknum2 = level.grid[count - 1][count2];
          for (count4 = 0; count4 < block[blocknum2].numoflines; count4++)
            if (block[blocknum].line[count3][1] == 0.0f)
              if (block[blocknum].line[count3][3] == 0.0f)
                if (block[blocknum2].line[count4][1] == 1.0f)
                  if (block[blocknum2].line[count4][3] == 1.0f)
                    if (block[blocknum].line[count3][0] <= block[blocknum2].line[count4][2])
                      if (block[blocknum].line[count3][2] >= block[blocknum2].line[count4][0])
                        level.gridflags[count][count2] |= (1ULL << count3);
        }
        if (level.gridmod[count + 1][count2] == 0)
        {
          blocknum2 = level.grid[count + 1][count2];
          for (count4 = 0; count4 < block[blocknum2].numoflines; count4++)
            if (block[blocknum].line[count3][1] == 1.0f)
              if (block[blocknum].line[count3][3] == 1.0f)
                if (block[blocknum2].line[count4][1] == 0.0f)
                  if (block[blocknum2].line[count4][3] == 0.0f)
                    if (block[blocknum].line[count3][0] >= block[blocknum2].line[count4][2])
                      if (block[blocknum].line[count3][2] <= block[blocknum2].line[count4][0])
                        level.gridflags[count][count2] |= (1ULL << count3);
        }
        if (level.gridmod[count][count2 - 1] == 0)
        {
          blocknum2 = level.grid[count][count2 - 1];
          for (count4 = 0; count4 < block[blocknum2].numoflines; count4++)
            if (block[blocknum].line[count3][0] == 0.0f)
              if (block[blocknum].line[count3][2] == 0.0f)
                if (block[blocknum2].line[count4][0] == 1.0f)
                  if (block[blocknum2].line[count4][2] == 1.0f)
                    if (block[blocknum].line[count3][1] >= block[blocknum2].line[count4][3])
                      if (block[blocknum].line[count3][3] <= block[blocknum2].line[count4][1])
                        level.gridflags[count][count2] |= (1ULL << count3);
        }
        if (level.gridmod[count][count2 + 1] == 0)
        {
          blocknum2 = level.grid[count][count2 + 1];
          for (count4 = 0; count4 < block[blocknum2].numoflines; count4++)
            if (block[blocknum].line[count3][0] == 1.0f)
              if (block[blocknum].line[count3][2] == 1.0f)
                if (block[blocknum2].line[count4][0] == 0.0f)
                  if (block[blocknum2].line[count4][2] == 0.0f)
                    if (block[blocknum].line[count3][1] <= block[blocknum2].line[count4][3])
                      if (block[blocknum].line[count3][3] >= block[blocknum2].line[count4][1])
                        level.gridflags[count][count2] |= (1ULL << count3);
        }

        /*
        if ((block[level.grid[count-1][count2]].flags&1)==1)
        if (level.gridmod[count-1][count2]==0)
          {
          if (block[blocknum].line[count3][1]==0.0f)
          if (block[blocknum].line[count3][3]==0.0f)
          if (block[blocknum].line[count3][0]>block[blocknum].line[count3][2])
            level.gridflags[count][count2]|=(1<<count3);
          }
        if ((block[level.grid[count][count2-1]].flags&2)==2)
        if (level.gridmod[count][count2-1]==0)
          {
          if (block[blocknum].line[count3][0]==0.0f)
          if (block[blocknum].line[count3][2]==0.0f)
          if (block[blocknum].line[count3][1]<block[blocknum].line[count3][3])
            level.gridflags[count][count2]|=(1<<count3);
          }
        if ((block[level.grid[count+1][count2]].flags&4)==4)
        if (level.gridmod[count+1][count2]==0)
          {
          if (block[blocknum].line[count3][1]==1.0f)
          if (block[blocknum].line[count3][3]==1.0f)
          if (block[blocknum].line[count3][0]<block[blocknum].line[count3][2])
            level.gridflags[count][count2]|=(1<<count3);
          }
        if ((block[level.grid[count][count2+1]].flags&8)==8)
        if (level.gridmod[count][count2+1]==0)
          {
          if (block[blocknum].line[count3][0]==1.0f)
          if (block[blocknum].line[count3][2]==1.0f)
          if (block[blocknum].line[count3][1]>block[blocknum].line[count3][3])
            level.gridflags[count][count2]|=(1<<count3);
          }
        */
      }
      if (level.gridmod[count][count2] != 0)
        level.gridflags[count][count2] = ~0ULL;
    }
}

static void loadtileset(void)
{
  int count;
  int changeddir;
  char texfilename[32] = "text000.tga";
  char filepath[256];

  if (level.tileset == 0)
    strcpy(filepath, "tile01/texture/");
  if (level.tileset == 1)
    strcpy(filepath, "tile02/texture/");
  if (level.tileset == 2)
    strcpy(filepath, "tile03/texture/");
  if (level.tileset == 3)
    strcpy(filepath, "tile04/texture/");
  if (level.tileset == 4)
    strcpy(filepath, "tile05/texture/");
  if (level.tileset == 5)
    strcpy(filepath, "tile06/texture/");
  if (level.tileset == 6)
    strcpy(filepath, "tile07/texture/");
  if (level.tileset == 7)
    strcpy(filepath, "tile08/texture/");

  lasttextureloaded[0] = 0;

  loadbackground(660, "bg.tga");

  for (count = 1; count < 251; count++)
    loadblock(count);
  for (count = 0; count < 251; count++)
  {
    texfilename[4] = 48 + (count / 100) % 10;
    texfilename[5] = 48 + (count / 10) % 10;
    texfilename[6] = 48 + count % 10;
    if (game.levelnum != 6)
      loadtexturetga_internal(count, texfilename, 0, GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE, GL_LINEAR, GL_LINEAR,
                              filepath);
    else
      loadtexturetga_internal(count, texfilename, 0, GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE, GL_NEAREST, GL_NEAREST,
                              filepath);
  }
}

void loadleveltextures(void)
{
  loadtileset();
#if defined(GISH_INSTRUMENT)
  perf_mark("atlas built: %d tiles", buildlevelatlas());
#else
  buildlevelatlas();
#endif
}

int lineintersectline3(float *intersectpoint, float *normal, float *scale, float *startpoint, float *endpoint,
                       float *vertex1, float *vertex2)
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

  vec[0] = endpoint[0] - vertex1[0];
  vec[1] = endpoint[1] - vertex1[1];
  vec[2] = 0.0f;

  vec2[0] = vertex2[0] - vertex1[0];
  vec2[1] = vertex2[1] - vertex1[1];
  vec2[2] = 0.0f;

  if (dotproduct(vec, vec2) < 0.0f)
    return (0);

  vec[0] = endpoint[0] - vertex2[0];
  vec[1] = endpoint[1] - vertex2[1];
  vec[2] = 0.0f;

  vec2[0] = vertex1[0] - vertex2[0];
  vec2[1] = vertex1[1] - vertex2[1];
  vec2[2] = 0.0f;

  if (dotproduct(vec, vec2) < 0.0f)
    return (0);

  normalizevector(normal, normal);
  return (1);
}

int pointintersectlevel(float *intersectpoint, float *normal, float *scale, float *point)
{
  int count, count2, count3;
  int blocknum;
  int min[2], max[2];
  float vec[3], vec2[3], vec3[3];
  float intersectpointtemp[3];
  float normaltemp[3];
  float scaletemp;

  for (count = 0; count < 2; count++)
  {
    min[count] = point[count] - 1.0f;
    max[count] = point[count] + 1.0f;

    if (min[count] < 0)
      min[count] = 0;
    if (max[count] < 0)
      max[count] = 0;
    if (min[count] > 255)
      min[count] = 255;
    if (max[count] > 255)
      max[count] = 255;
  }

  *scale = 0.0f;

  for (count = min[1]; count <= max[1]; count++)
    for (count2 = min[0]; count2 <= max[0]; count2++)
    {
      blocknum = level.grid[count][count2];
      if (level.gridmod[count][count2] != 0)
        blocknum = 0;

      for (count3 = 0; count3 < block[blocknum].numoflines; count3++)
        if (((level.gridflags[count][count2] >> count3) & 1) == 0)
        {
          vec[0]  = (float)count2 + block[blocknum].line[count3][0];
          vec[1]  = (float)count + block[blocknum].line[count3][1];
          vec[2]  = 0.0f;
          vec2[0] = (float)count2 + block[blocknum].line[count3][2];
          vec2[1] = (float)count + block[blocknum].line[count3][3];
          vec2[2] = 0.0f;

          float *unit = block[blocknum].normal[count3];
          scaleaddvectors(vec3, point, unit, 0.25f);
          if (intersectedge(intersectpointtemp, normaltemp, &scaletemp, vec3, point, vec, vec2, unit))
            if (scaletemp > *scale)
            {
              collision.blocknum = blocknum;
              collision.blockx   = count2;
              collision.blocky   = count;
              collision.friction = block[blocknum].friction;
              copyvector(intersectpoint, intersectpointtemp);
              copyvector(normal, normaltemp);
              *scale = scaletemp;
            }
        }
    }
  if (*scale > 0.0f)
    return (1);

  return (0);
}

void encryptdata(unsigned int code, unsigned int codepair, int cryptdatasize)
{
  int count;

  if (bigendian)
    byteswapdata(cryptdatasize);

  for (count = 0; count < cryptdatasize; count++)
  {
    cryptdata[count] += code;
    cryptdata[count] = rotint(cryptdata[count], (code & 31));
    cryptdata[count] *= codepair;
  }

  if (bigendian)
    byteswapdata(cryptdatasize);
}

void decryptdata(unsigned int code, int cryptdatasize)
{
  int count;

  if (bigendian)
    byteswapdata(cryptdatasize);

  for (count = 0; count < cryptdatasize; count++)
  {
    cryptdata[count] *= code;
    cryptdata[count] = rotint(cryptdata[count], (code & 31));
    cryptdata[count] -= code;
  }

  if (bigendian)
    byteswapdata(cryptdatasize);
}

void byteswapdata(int cryptdatasize)
{
  int count;
  unsigned int temp;

  for (count = 0; count < cryptdatasize; count++)
  {
    temp = ((cryptdata[count] & 255) << 24) + (((cryptdata[count] >> 8) & 255) << 16);
    temp += (((cryptdata[count] >> 16) & 255) << 8) + ((cryptdata[count] >> 24) & 255);
    cryptdata[count] = temp;
  }
}
