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

#include "../game/config.h"
#include "../game/debug.h"
#include "../sdl/video.h"
#include "../sdl/endian.h"
#include "../sdl/file.h"
#include "../video/texture.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

char lasttextureloaded[32];
/* When texturemem is set, loadtexturetgapartial() reads the TGA from that
   buffer instead of from texture/<filename>.  The story screen uses it to keep
   the intro slides in RAM after reading ux0 once. */
unsigned char *texturemem = NULL;
int texturememlen         = 0;
_texture texture[2048];
_tgaheader tgaheader;

/* 1 = every texture is sampled with GL_NEAREST in both directions, ignoring
   the filters stored per texture.  The retro warp levels (64/65) turn it on
   because they scale the world down much further than the normal levels do,
   where GL_LINEAR/mipmapped sampling just blurs the pixel art. */
int nearestfiltering = 0;
/* A breakable tile can later be sampled as a debris sprite with local UVs. */
static unsigned char tileuploaded[256];

/* Re-apply the filtering of every texture that already has a GL name.
   GL_LINEAR/GL_NEAREST live in the texture object, not in the pixel data, so
   this needs no re-upload; nearest=0 restores the filters stored in each
   _texture.  Called once per level, never per frame. */
void settexturefiltering(int nearest)
{
  int count;

  for (count = 0; count < 2048; count++)
  {
    if (count < 256 && !tileuploaded[count])
      continue;
    if (!texture[count].glname || texture[count].sizex <= 0 || texture[count].sizey <= 0)
      continue;

    glBindTexture(GL_TEXTURE_2D, texture[count].glname);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, nearest ? GL_NEAREST : texture[count].magfilter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, nearest ? GL_NEAREST : texture[count].minfilter);

    if (texture[count].glnamenormal)
    {
      glBindTexture(GL_TEXTURE_2D, texture[count].glnamenormal);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, nearest ? GL_NEAREST : texture[count].magfilter);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, nearest ? GL_NEAREST : texture[count].minfilter);
    }

    if (texture[count].glnamegloss)
    {
      glBindTexture(GL_TEXTURE_2D, texture[count].glnamegloss);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, nearest ? GL_NEAREST : texture[count].magfilter);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, nearest ? GL_NEAREST : texture[count].minfilter);
    }
  }

  /* The atlas has no texture[] slot; switch its filtering here too. */
  if (levelatlas_glname)
  {
    glBindTexture(GL_TEXTURE_2D, levelatlas_glname);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, nearest ? GL_NEAREST : GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, nearest ? GL_NEAREST : GL_LINEAR);
  }
}

/* Release one texture slot completely: the CPU-side mip/normal/gloss copies
   and the GPU texture object itself.  glDeleteTextures is the part that
   matters for the PVR driver: it frees the device-memory allocation (and any
   ghost copy) instead of waiting for the slot to be overwritten by the next
   level.  The GL name is regenerated immediately so the slot stays usable. */
void unloadtexture(int texturenum)
{
  int count;

  if (texturenum < 0 || texturenum >= 2048)
    return;

  /* Nothing loaded in this slot: no CPU images to free, and its GL name is
     still the empty texture generated at startup.  Every loader sets
     sizex/sizey before allocating or uploading, and this function zeroes
     them only after freeing, so a zero size means truly empty. */
  if (texture[texturenum].sizex == 0 && texture[texturenum].sizey == 0)
    return;

  for (count = 0; count < 16; count++)
  {
    free(texture[texturenum].rgba[count]);
    texture[texturenum].rgba[count] = NULL;
    free(texture[texturenum].normal[count]);
    texture[texturenum].normal[count] = NULL;
    free(texture[texturenum].gloss[count]);
    texture[texturenum].gloss[count] = NULL;
  }

  if (texture[texturenum].glname && (texturenum >= 256 || tileuploaded[texturenum]))
  {
    glDeleteTextures(1, &texture[texturenum].glname);
    glGenTextures(1, &texture[texturenum].glname);
  }

  if (texture[texturenum].glnamenormal)
  {
    glDeleteTextures(1, &texture[texturenum].glnamenormal);
    texture[texturenum].glnamenormal = 0;
  }

  if (texture[texturenum].glnamegloss)
  {
    glDeleteTextures(1, &texture[texturenum].glnamegloss);
    texture[texturenum].glnamegloss = 0;
  }

  if (texturenum < 256)
    tileuploaded[texturenum] = 0;
  texture[texturenum].sizex        = 0;
  texture[texturenum].sizey        = 0;
  texture[texturenum].mipmaplevels = 0;
  texture[texturenum].format       = 0;
  texture[texturenum].isalpha      = 0;
  texture[texturenum].alphamap     = 0;
  texture[texturenum].normalmap    = 0;
  texture[texturenum].glossmap     = 0;
  texture[texturenum].filename[0]  = 0;
}

/* ---------------------------------------------------------------------------
   Level-tile atlas

   Every block texture in the shipped levels is exactly 32x32 RGBA (verified
   by parsing sewer1/cave4/4bath.lvl).  On the Vita driver a pass that binds 80
   different 32x32 textures costs ~34 ms, while the same 80 draws with one
   texture cost ~4 ms: the cost is per distinct texture change, not per byte,
   per draw or per bind call.  Packing the tiles into one texture turns each
   pass into one bind.

   Layout: 1024x512 RGBA, cells of 34x34 (one duplicated pixel around each
   32x32 tile so GL_LINEAR cannot bleed into the neighbour), 30 columns x 15
   rows = 450 cells; block numbers 0..255 fit.  Blocks whose texture is not
   32x32 keep their own texture and the 0..1 UVs (custom levels).
   --------------------------------------------------------------------------- */

#define LEVELATLAS_W 1024
#define LEVELATLAS_H 512
#define LEVELATLAS_CELL 34
#define LEVELATLAS_COLS 30
#define LEVELATLAS_PAD 1

GLuint levelatlas_glname;
int    levelatlas_ready;
int    levelatlas_use[256];
float  levelatlas_uv[256][4];
static unsigned int *levelatlas_pixels;

/* Free the CPU-side atlas buffer.  Only call this when the atlas built from
   it has already been drawn with (i.e. from unloadleveltextures() at the
   next level load): the PVR driver may defer reading the CPU pixels until
   first use, so glFinish() first drains the pipeline.  The GPU copy stays
   valid; buildlevelatlas() allocates a fresh buffer on the next build. */
void freelevelatlaspixels(void)
{
  if (levelatlas_pixels == NULL)
    return;

  glFinish();
  free(levelatlas_pixels);
  levelatlas_pixels = NULL;
}

/* Only tile slots are eligible. Pickups (251..255) also have standalone
   consumers. Animated level frames resolve to their own atlas cells. */
static int atlastile(int slot)
{
#if defined(GLES)
  return slot >= 1 && slot <= 250 && texture[slot].sizex == 32 && texture[slot].sizey == 32 &&
         texture[slot].rgba[0] && texture[slot].mipmaplevels == 1 &&
         !texture[slot].normalmap && !texture[slot].glossmap;
#else
  return 0;
#endif
}

void ensuretiletexture(int slot)
{
  if (atlastile(slot) && !tileuploaded[slot])
    setuptexture(slot);
}

void setupleveltexture(int slot)
{
  if (!atlastile(slot))
    setuptexture(slot);
}

int buildlevelatlas(void)
{
  int block, x, y, sx, sy, cellx, celly, used = 0;

  levelatlas_ready = 0;
  memset(levelatlas_use, 0, sizeof(levelatlas_use));
  for (block = 0; block < 256; block++)
  {
    levelatlas_uv[block][0] = 0.0f;
    levelatlas_uv[block][1] = 0.0f;
    levelatlas_uv[block][2] = 1.0f;
    levelatlas_uv[block][3] = 1.0f;
  }

  if (levelatlas_pixels == NULL)
    levelatlas_pixels = (unsigned int *)malloc((size_t)LEVELATLAS_W * LEVELATLAS_H * 4);
  if (levelatlas_pixels == NULL)
    goto fallback;

  memset(levelatlas_pixels, 0, (size_t)LEVELATLAS_W * LEVELATLAS_H * 4);

  for (block = 0; block < 256; block++)
  {
    if (!atlastile(block))
      continue;

    /* Opaque tile occlusion normally gets this metadata from setuptexture. */
    texture[block].isalpha = 0;
    for (int pixel = 0; pixel < 32 * 32; pixel++)
      if (((texture[block].rgba[0][pixel] >> (bigendian ? 0 : 24)) & 255) != 255)
      {
        texture[block].isalpha = texture[block].alphamap = 1;
        break;
      }

    cellx = (block % LEVELATLAS_COLS) * LEVELATLAS_CELL;
    celly = (block / LEVELATLAS_COLS) * LEVELATLAS_CELL;

    for (y = -LEVELATLAS_PAD; y < 32 + LEVELATLAS_PAD; y++)
      for (x = -LEVELATLAS_PAD; x < 32 + LEVELATLAS_PAD; x++)
      {
        sx = x < 0 ? 0 : (x > 31 ? 31 : x);
        sy = y < 0 ? 0 : (y > 31 ? 31 : y);
        levelatlas_pixels[(celly + LEVELATLAS_PAD + y) * LEVELATLAS_W
                          + (cellx + LEVELATLAS_PAD + x)]
            = texture[block].rgba[0][sy * 32 + sx];
      }

    levelatlas_use[block]      = 1;
    levelatlas_uv[block][0]    = (float)(cellx + LEVELATLAS_PAD) / (float)LEVELATLAS_W;
    levelatlas_uv[block][1]    = (float)(celly + LEVELATLAS_PAD) / (float)LEVELATLAS_H;
    levelatlas_uv[block][2]    = (float)(cellx + LEVELATLAS_PAD + 32) / (float)LEVELATLAS_W;
    levelatlas_uv[block][3]    = (float)(celly + LEVELATLAS_PAD + 32) / (float)LEVELATLAS_H;
    used++;
  }

  /* Upload to the atlas's dedicated GL name.  This mirrors setuptexture()
     for a single-level RGBA texture: clamp wraps, LINEAR unless the retro
     nearest-filtering override is on. */
  /* Do not attribute stale errors from earlier passes to this upload. */
  while (glGetError() != GL_NO_ERROR) {}
  if (levelatlas_glname)
    glDeleteTextures(1, &levelatlas_glname);
  levelatlas_glname = 0;
  glGenTextures(1, &levelatlas_glname);
  if (!levelatlas_glname)
    goto fallback;

  glActiveTextureARB(GL_TEXTURE0_ARB);
  glBindTexture(GL_TEXTURE_2D, levelatlas_glname);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, nearestfiltering ? GL_NEAREST : GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, nearestfiltering ? GL_NEAREST : GL_LINEAR);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, LEVELATLAS_W, LEVELATLAS_H, 0, GL_RGBA, GL_UNSIGNED_BYTE,
               levelatlas_pixels);

  if (glGetError() == GL_NO_ERROR)
  {
    levelatlas_ready = 1;
    return used;
  }

fallback:
  if (levelatlas_glname)
    glDeleteTextures(1, &levelatlas_glname);
  levelatlas_glname = 0;
  memset(levelatlas_use, 0, sizeof(levelatlas_use));
  for (block = 1; block <= 250; block++)
    if (atlastile(block))
      setuptexture(block);
  return 0;
}

int loadtexturetga_app(int texturenum, char *filename, int mipmap, int wraps, int wrapt, int magfilter, int minfilter)
{
  int count, count2;
  int red, green, blue, alpha;
  int changeddir;
  unsigned char origin;
  FILE *fp;
  char filepath[256];

  strcpy(filepath, "app0:/data/");
  strcat(filepath, filename);

  if (debug_texture_load)
    printf("Loading \"%s\" into #%i...\n", filename, texturenum);

  if ((fp = fopen(filepath, "rb")) == NULL)
  {
    fprintf(stderr, "Texture #%d \"%s\" FAILED fopen\n", texturenum, filename);

    return -1;
  }

  fseek(fp, 2, SEEK_CUR);
  fread2(&tgaheader.imagetypecode, 1, 1, fp);

  if (tgaheader.imagetypecode != 2 && tgaheader.imagetypecode != 3)
  {
    fprintf(stderr, "Texture #%d \"%s\" FAILED bad format\n", texturenum, filename);

    fclose(fp);

    return -2;
  }

  fseek(fp, 9, SEEK_CUR);
  fread2(&tgaheader.imagewidth, 2, 1, fp);
  fread2(&tgaheader.imageheight, 2, 1, fp);
  fread2(&tgaheader.pixeldepth, 1, 1, fp);
  fread2(&origin, 1, 1, fp);
  origin = (origin >> 4) & 3;

  texture[texturenum].isalpha = 0;

  for (count = 0; count < tgaheader.imageheight; count++)
    for (count2 = 0; count2 < tgaheader.imagewidth; count2++)
    {
      blue  = fgetc(fp);
      green = fgetc(fp);
      red   = fgetc(fp);
      if (tgaheader.pixeldepth == 32)
        alpha = fgetc(fp);
      else
        alpha = 255;

      if (alpha != 255)
        texture[texturenum].isalpha = 1;

      if (!bigendian)
      {
        if (origin == 0)
          tgaheader.imagedata[(tgaheader.imageheight - 1 - count) * tgaheader.imagewidth + count2]
              = (alpha << 24) + (blue << 16) + (green << 8) + red;
        if (origin == 1)
          tgaheader.imagedata[(tgaheader.imageheight - 1 - count) * tgaheader.imagewidth
                              + (tgaheader.imagewidth - 1 - count2)]
              = (alpha << 24) + (blue << 16) + (green << 8) + red;
        if (origin == 2)
          tgaheader.imagedata[count * tgaheader.imagewidth + count2]
              = (alpha << 24) + (blue << 16) + (green << 8) + red;
        if (origin == 3)
          tgaheader.imagedata[count * tgaheader.imagewidth + (tgaheader.imagewidth - 1 - count2)]
              = (alpha << 24) + (blue << 16) + (green << 8) + red;
      }
      else
      {
        if (origin == 0)
          tgaheader.imagedata[(tgaheader.imageheight - 1 - count) * tgaheader.imagewidth + count2]
              = (red << 24) + (green << 16) + (blue << 8) + alpha;
        if (origin == 1)
          tgaheader.imagedata[(tgaheader.imageheight - 1 - count) * tgaheader.imagewidth
                              + (tgaheader.imagewidth - 1 - count2)]
              = (red << 24) + (green << 16) + (blue << 8) + alpha;
        if (origin == 2)
          tgaheader.imagedata[count * tgaheader.imagewidth + count2]
              = (red << 24) + (green << 16) + (blue << 8) + alpha;
        if (origin == 3)
          tgaheader.imagedata[count * tgaheader.imagewidth + (tgaheader.imagewidth - 1 - count2)]
              = (red << 24) + (green << 16) + (blue << 8) + alpha;
      }
    }

  fclose(fp);

  if ((tgaheader.imagewidth & (tgaheader.imagewidth - 1)) != 0)
    return -3;
  if ((tgaheader.imageheight & (tgaheader.imageheight - 1)) != 0)
    return -4;

  texture[texturenum].sizex        = tgaheader.imagewidth;
  texture[texturenum].sizey        = tgaheader.imageheight;
  texture[texturenum].mipmaplevels = 1;
  texture[texturenum].format       = GL_RGBA;
  texture[texturenum].alphamap     = 0;
  texture[texturenum].normalmap    = 0;
  texture[texturenum].glossmap     = 0;
  texture[texturenum].wraps        = wraps;
  texture[texturenum].wrapt        = wrapt;
  texture[texturenum].magfilter    = magfilter;
  texture[texturenum].minfilter    = minfilter;

  free(texture[texturenum].rgba[0]);
  texture[texturenum].rgba[0] = (unsigned int *)malloc(texture[texturenum].sizex * texture[texturenum].sizey * 4);

  memcpy(texture[texturenum].rgba[0], tgaheader.imagedata, texture[texturenum].sizex * texture[texturenum].sizey * 4);

  memset(texture[texturenum].filename, 0, 256);
  strcpy(texture[texturenum].filename, filename);

  if (mipmap)
    generatemipmap(texturenum);
  setuptexture(texturenum);
  return 0;
}

int loadtexturetga_internal(int texturenum, char *filename, int mipmap, int wraps, int wrapt, int magfilter,
                            int minfilter, char *path)
{
  int count, count2;
  int red, green, blue, alpha;
  int changeddir;
  unsigned char origin;
  FILE *fp;
  char filepath[256];

  strcpy(filepath, gishDataPath);
  strcat(filepath, path);
  strcat(filepath, filename);

  if (debug_texture_load)
    printf("Loading \"%s\" into #%i...\n", filename, texturenum);

  if ((fp = fopen(filepath, "rb")) == NULL)
  {
    fprintf(stderr, "Texture #%d \"%s\" FAILED fopen\n", texturenum, filename);

    return -1;
  }

  fseek(fp, 2, SEEK_CUR);
  fread2(&tgaheader.imagetypecode, 1, 1, fp);

  if (tgaheader.imagetypecode != 2 && tgaheader.imagetypecode != 3)
  {
    fprintf(stderr, "Texture #%d \"%s\" FAILED bad format\n", texturenum, filename);

    fclose(fp);

    return -2;
  }

  fseek(fp, 9, SEEK_CUR);
  fread2(&tgaheader.imagewidth, 2, 1, fp);
  fread2(&tgaheader.imageheight, 2, 1, fp);
  fread2(&tgaheader.pixeldepth, 1, 1, fp);
  fread2(&origin, 1, 1, fp);
  origin = (origin >> 4) & 3;

  texture[texturenum].isalpha = 0;

  for (count = 0; count < tgaheader.imageheight; count++)
    for (count2 = 0; count2 < tgaheader.imagewidth; count2++)
    {
      blue  = fgetc(fp);
      green = fgetc(fp);
      red   = fgetc(fp);
      if (tgaheader.pixeldepth == 32)
        alpha = fgetc(fp);
      else
        alpha = 255;

      if (alpha != 255)
        texture[texturenum].isalpha = 1;

      if (!bigendian)
      {
        if (origin == 0)
          tgaheader.imagedata[(tgaheader.imageheight - 1 - count) * tgaheader.imagewidth + count2]
              = (alpha << 24) + (blue << 16) + (green << 8) + red;
        if (origin == 1)
          tgaheader.imagedata[(tgaheader.imageheight - 1 - count) * tgaheader.imagewidth
                              + (tgaheader.imagewidth - 1 - count2)]
              = (alpha << 24) + (blue << 16) + (green << 8) + red;
        if (origin == 2)
          tgaheader.imagedata[count * tgaheader.imagewidth + count2]
              = (alpha << 24) + (blue << 16) + (green << 8) + red;
        if (origin == 3)
          tgaheader.imagedata[count * tgaheader.imagewidth + (tgaheader.imagewidth - 1 - count2)]
              = (alpha << 24) + (blue << 16) + (green << 8) + red;
      }
      else
      {
        if (origin == 0)
          tgaheader.imagedata[(tgaheader.imageheight - 1 - count) * tgaheader.imagewidth + count2]
              = (red << 24) + (green << 16) + (blue << 8) + alpha;
        if (origin == 1)
          tgaheader.imagedata[(tgaheader.imageheight - 1 - count) * tgaheader.imagewidth
                              + (tgaheader.imagewidth - 1 - count2)]
              = (red << 24) + (green << 16) + (blue << 8) + alpha;
        if (origin == 2)
          tgaheader.imagedata[count * tgaheader.imagewidth + count2]
              = (red << 24) + (green << 16) + (blue << 8) + alpha;
        if (origin == 3)
          tgaheader.imagedata[count * tgaheader.imagewidth + (tgaheader.imagewidth - 1 - count2)]
              = (red << 24) + (green << 16) + (blue << 8) + alpha;
      }
    }

  fclose(fp);

  if ((tgaheader.imagewidth & (tgaheader.imagewidth - 1)) != 0)
    return -3;
  if ((tgaheader.imageheight & (tgaheader.imageheight - 1)) != 0)
    return -4;

  texture[texturenum].sizex        = tgaheader.imagewidth;
  texture[texturenum].sizey        = tgaheader.imageheight;
  texture[texturenum].mipmaplevels = 1;
  texture[texturenum].format       = GL_RGBA;
  texture[texturenum].alphamap     = 0;
  texture[texturenum].normalmap    = 0;
  texture[texturenum].glossmap     = 0;
  texture[texturenum].wraps        = wraps;
  texture[texturenum].wrapt        = wrapt;
  texture[texturenum].magfilter    = magfilter;
  texture[texturenum].minfilter    = minfilter;

  free(texture[texturenum].rgba[0]);
  texture[texturenum].rgba[0] = (unsigned int *)malloc(texture[texturenum].sizex * texture[texturenum].sizey * 4);

  memcpy(texture[texturenum].rgba[0], tgaheader.imagedata, texture[texturenum].sizex * texture[texturenum].sizey * 4);

  memset(texture[texturenum].filename, 0, 256);
  strcpy(texture[texturenum].filename, filename);

  if (mipmap)
    generatemipmap(texturenum);
  setupleveltexture(texturenum);
  return 0;
}

int loadtexturetga(int texturenum, char *filename, int mipmap, int wraps, int wrapt, int magfilter, int minfilter)
{
  return loadtexturetga_internal(texturenum, filename, mipmap, wraps, wrapt, magfilter, minfilter, "texture/");
}

int loadtexturetga_anim(int texturenum, char *filename, int mipmap, int wraps, int wrapt, int magfilter, int minfilter)
{
  return loadtexturetga_internal(texturenum, filename, mipmap, wraps, wrapt, magfilter, minfilter, "animation/");
}

/* Converts one decoded TGA scanline into tgaheader.imagedata.  Shared by the
   file and memory paths so both honour the origin bits the same way. */
static void decodetgarow(const unsigned char *scanline, int width, int bytesperpixel, int row, int origin)
{
  int count;
  int red, green, blue, alpha;
  const unsigned char *pixel;

  for (count = 0; count < width; count++)
  {
    pixel = scanline + count * bytesperpixel;

    blue  = pixel[0];
    green = pixel[1];
    red   = pixel[2];
    if (bytesperpixel == 4)
      alpha = pixel[3];
    else
      alpha = 255;

    if (!bigendian)
    {
      if (origin == 0)
        tgaheader.imagedata[(tgaheader.imageheight - 1 - row) * tgaheader.imagewidth + count]
            = (alpha << 24) + (blue << 16) + (green << 8) + red;
      if (origin == 1)
        tgaheader.imagedata[(tgaheader.imageheight - 1 - row) * tgaheader.imagewidth
                            + (tgaheader.imagewidth - 1 - count)]
            = (alpha << 24) + (blue << 16) + (green << 8) + red;
      if (origin == 2)
        tgaheader.imagedata[row * tgaheader.imagewidth + count]
            = (alpha << 24) + (blue << 16) + (green << 8) + red;
      if (origin == 3)
        tgaheader.imagedata[row * tgaheader.imagewidth + (tgaheader.imagewidth - 1 - count)]
            = (alpha << 24) + (blue << 16) + (green << 8) + red;
    }
    else
    {
      if (origin == 0)
        tgaheader.imagedata[(tgaheader.imageheight - 1 - row) * tgaheader.imagewidth + count]
            = (red << 24) + (green << 16) + (blue << 8) + alpha;
      if (origin == 1)
        tgaheader.imagedata[(tgaheader.imageheight - 1 - row) * tgaheader.imagewidth
                            + (tgaheader.imagewidth - 1 - count)]
            = (red << 24) + (green << 16) + (blue << 8) + alpha;
      if (origin == 2)
        tgaheader.imagedata[row * tgaheader.imagewidth + count]
            = (red << 24) + (green << 16) + (blue << 8) + alpha;
      if (origin == 3)
        tgaheader.imagedata[row * tgaheader.imagewidth + (tgaheader.imagewidth - 1 - count)]
            = (red << 24) + (green << 16) + (blue << 8) + alpha;
    }
  }
}

/* Cuts the tile (startx,starty)-(startx+sizex,starty+sizey) out of the image
   currently in tgaheader and uploads it as texture[texturenum]. */
static void setuppartialtexture(int texturenum, int startx, int starty, int sizex, int sizey)
{
  int count, count2;

  texture[texturenum].sizex        = sizex;
  texture[texturenum].sizey        = sizey;
  texture[texturenum].mipmaplevels = 1;
  texture[texturenum].format       = GL_RGBA;
  texture[texturenum].alphamap     = 0;
  texture[texturenum].normalmap    = 0;
  texture[texturenum].glossmap     = 0;
  texture[texturenum].wraps        = GL_CLAMP;
  texture[texturenum].wrapt        = GL_CLAMP;
  texture[texturenum].magfilter    = GL_LINEAR;
  texture[texturenum].minfilter    = GL_LINEAR;

  free(texture[texturenum].rgba[0]);
  texture[texturenum].rgba[0] = (unsigned int *)malloc(texture[texturenum].sizex * texture[texturenum].sizey * 4);

  for (count = 0; count < texture[texturenum].sizey; count++)
    if (count < tgaheader.imageheight)
      for (count2 = 0; count2 < texture[texturenum].sizex; count2++)
        if (count2 < tgaheader.imagewidth)
        {
          texture[texturenum].rgba[0][count * texture[texturenum].sizex + count2]
              = tgaheader.imagedata[(starty + count) * tgaheader.imagewidth + (startx + count2)];
          if (!bigendian)
          {
            if ((texture[texturenum].rgba[0][count * texture[texturenum].sizex + count2] >> 24) != 255)
              texture[texturenum].alphamap = 1;
          }
          else
          {
            if ((texture[texturenum].rgba[0][count * texture[texturenum].sizex + count2] & 255) != 255)
              texture[texturenum].alphamap = 1;
          }
        }

  setuptexture(texturenum);
}

void loadtexturetgapartial(int texturenum, char *filename, int startx, int starty, int sizex, int sizey)
{
  int count;
  int bytesperpixel;
  int width;
  unsigned char origin;
  unsigned char scanline[1024 * 4];
  FILE *fp;

  char filepath[256];

  strcpy(filepath, gishDataPath);
  strcat(filepath, "texture/");
  strcat(filepath, filename);

  if (strcmp(lasttextureloaded, filename) != 0)
  {

    /* texturemem lets a caller supply the TGA bytes instead of a file; the
       stream behaves the same for everything below, including fclose. */
    if (texturemem != NULL)
      fp = fmemopen(texturemem, texturememlen, "rb");
    else
      fp = fopen(filepath, "rb");

    if (fp == NULL)
    {
      if (debug_texture_load)
        fprintf(stderr, "Texture Load Failed: %d\n", texturenum);

      return;
    }

    fseek(fp, 2, SEEK_CUR);
    fread2(&tgaheader.imagetypecode, 1, 1, fp);
    if (tgaheader.imagetypecode != 2 && tgaheader.imagetypecode != 3)
    {
      if (debug_texture_load)
        printf("Texture Bad Format: %d\n", texturenum);

      fclose(fp);

      return;
    }

    fseek(fp, 9, SEEK_CUR);
    fread2(&tgaheader.imagewidth, 2, 1, fp);
    fread2(&tgaheader.imageheight, 2, 1, fp);
    fread2(&tgaheader.pixeldepth, 1, 1, fp);
    fread2(&origin, 1, 1, fp);
    origin = (origin >> 4) & 3;

    /* One fread per scanline instead of three fgetc() per pixel.  The old
       loop made 1.44 million stdio calls for an 800x600 slide and was the
       bulk of the stall when a story image was decoded. */
    width         = tgaheader.imagewidth;
    bytesperpixel = (tgaheader.pixeldepth == 32 ? 4 : 3);

    for (count = 0; count < tgaheader.imageheight; count++)
    {
      if (fread(scanline, bytesperpixel, width, fp) != (size_t)width)
        break;

      decodetgarow(scanline, width, bytesperpixel, count, origin);
    }

    fclose(fp);

    strcpy(lasttextureloaded, filename);
  }

  setuppartialtexture(texturenum, startx, starty, sizex, sizey);
}

void generatemipmap(int texturenum)
{
  int count, count2, count3, count4;
  int mipmaplevel;
  int mipmaplevelmax;
  unsigned int red, green, blue, alpha, temp;

  if (texture[texturenum].format != GL_RGBA)
    return;

  mipmaplevelmax = 1;
  while ((texture[texturenum].sizex >> mipmaplevelmax) != 0)
    mipmaplevelmax++;

  texture[texturenum].mipmaplevels = mipmaplevelmax;

  for (mipmaplevel = 1; mipmaplevel < mipmaplevelmax; mipmaplevel++)
  {
    free(texture[texturenum].rgba[mipmaplevel]);
    texture[texturenum].rgba[mipmaplevel] = (unsigned int *)malloc((texture[texturenum].sizex >> mipmaplevel)
                                                                   * (texture[texturenum].sizey >> mipmaplevel) * 4);
    if (texture[texturenum].normalmap)
    {
      free(texture[texturenum].normal[mipmaplevel]);
      texture[texturenum].normal[mipmaplevel] = (unsigned int *)malloc(
          (texture[texturenum].sizex >> mipmaplevel) * (texture[texturenum].sizey >> mipmaplevel) * 4);
    }
    for (count = 0; count < (texture[texturenum].sizey >> mipmaplevel); count++)
      for (count2 = 0; count2 < (texture[texturenum].sizex >> mipmaplevel); count2++)
      {
        red   = 0;
        green = 0;
        blue  = 0;
        alpha = 0;
        for (count3 = 0; count3 < 2; count3++)
          for (count4 = 0; count4 < 2; count4++)
          {
            temp = texture[texturenum]
                       .rgba[mipmaplevel - 1][(count * 2 + count3) * (texture[texturenum].sizex >> (mipmaplevel - 1))
                                              + (count2 * 2 + count4)];
            red += temp & 0xFF;
            green += (temp >> 8) & 0xFF;
            blue += (temp >> 16) & 0xFF;
            alpha += (temp >> 24) & 0xFF;
          }

        red >>= 2;
        green >>= 2;
        blue >>= 2;
        alpha >>= 2;
        texture[texturenum].rgba[mipmaplevel][count * (texture[texturenum].sizex >> mipmaplevel) + count2]
            = (alpha << 24) + (blue << 16) + (green << 8) + red;

        if (texture[texturenum].normalmap)
        {
          red   = 0;
          green = 0;
          blue  = 0;
          alpha = 0;
          for (count3 = 0; count3 < 2; count3++)
            for (count4 = 0; count4 < 2; count4++)
            {
              temp
                  = texture[texturenum]
                        .normal[mipmaplevel - 1][(count * 2 + count3) * (texture[texturenum].sizex >> (mipmaplevel - 1))
                                                 + (count2 * 2 + count4)];
              red += temp & 0xFF;
              green += (temp >> 8) & 0xFF;
              blue += (temp >> 16) & 0xFF;
              alpha += (temp >> 24) & 0xFF;
            }

          red >>= 2;
          green >>= 2;
          blue >>= 2;
          alpha >>= 2;
          texture[texturenum].normal[mipmaplevel][count * (texture[texturenum].sizex >> mipmaplevel) + count2]
              = (alpha << 24) + (blue << 16) + (green << 8) + red;
        }
      }
  }
}

void setuptexture(int texturenum)
{
  int count, count2;
  if (texturenum < 256)
    tileuploaded[texturenum] = 1;
  /* nearestfiltering overrides the per-texture filters (see above) */
  int magfilter = nearestfiltering ? GL_NEAREST : texture[texturenum].magfilter;
  int minfilter = nearestfiltering ? GL_NEAREST : texture[texturenum].minfilter;

  glBindTexture(GL_TEXTURE_2D, texture[texturenum].glname);

  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, texture[texturenum].wraps);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, texture[texturenum].wrapt);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, magfilter);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, minfilter);

  texture[texturenum].isalpha = 0;

  for (count = 0; count < texture[texturenum].sizey; count++)
    for (count2 = 0; count2 < texture[texturenum].sizex; count2++)
    {
      if (!bigendian)
      {
        if ((texture[texturenum].rgba[0][count * texture[texturenum].sizex + count2] >> 24) != 255)
        {
          texture[texturenum].isalpha  = 1;
          texture[texturenum].alphamap = 1;
        }
      }
      else
      {
        if ((texture[texturenum].rgba[0][count * texture[texturenum].sizex + count2] & 255) != 255)
        {
          texture[texturenum].isalpha  = 1;
          texture[texturenum].alphamap = 1;
        }
      }
    }

  for (count = 0; count < texture[texturenum].mipmaplevels; count++)
  {
    glTexImage2D(GL_TEXTURE_2D, count, texture[texturenum].format, (texture[texturenum].sizex >> count),
                 (texture[texturenum].sizey >> count), 0, texture[texturenum].format, GL_UNSIGNED_BYTE,
                 texture[texturenum].rgba[count]);
    // printf("GL RES %x\n", glGetError());
  }

  if (texture[texturenum].normalmap)
  {
    glBindTexture(GL_TEXTURE_2D, texture[texturenum].glnamenormal);
    // printf("GL RES %x\n", glGetError());

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, texture[texturenum].wraps);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, texture[texturenum].wrapt);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, magfilter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, minfilter);

    for (count = 0; count < texture[texturenum].mipmaplevels; count++)
    {
      glTexImage2D(GL_TEXTURE_2D, count, GL_RGBA, (texture[texturenum].sizex >> count),
                   (texture[texturenum].sizey >> count), 0, GL_RGBA, GL_UNSIGNED_BYTE,
                   texture[texturenum].normal[count]);
      // printf("GL RES %x\n", glGetError());
    }
  }
  if (texture[texturenum].glossmap)
  {
    glBindTexture(GL_TEXTURE_2D, texture[texturenum].glnamegloss);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, texture[texturenum].wraps);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, texture[texturenum].wrapt);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, magfilter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, minfilter);

    for (count = 0; count < texture[texturenum].mipmaplevels; count++)
    {
      glTexImage2D(GL_TEXTURE_2D, count, GL_ALPHA, (texture[texturenum].sizex >> count),
                   (texture[texturenum].sizey >> count), 0, GL_ALPHA, GL_UNSIGNED_BYTE,
                   texture[texturenum].gloss[count]);
      // printf("GL RES %x\n", glGetError());
    }
  }
}

/* R24: full GL context reset.  The residual slow state (PERF_BUG.md §4
   R22/R23) survives every game-level purge, but a fresh process is always
   fast, so the state lives in the driver context.  Delete the context and
   create a fresh one on the same window, regenerate every texture name
   (the old ones die with the context; loaders never generate their own),
   and re-upload every resident texture from its retained CPU copy.  The
   atlas name is zeroed: the next buildlevelatlas() regenerates and
   re-uploads it from the new level's tiles. */
void resetglcontext(void)
{
  int   count;
  int   reuploaded = 0;
  void *oldctx     = gishglcontext;

  glFinish();

  /* Delete the old context BEFORE creating the new one: on Vita PVR_PSP2
     holding two 4x MSAA EGL contexts simultaneously on the same window can
     exhaust CDRAM/driver memory and fail creation silently. */
  if (oldctx)
    SDL_GL_DeleteContext(oldctx);

  /* Mirror the attributes main() sets before SDL_CreateWindow. */
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 1);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
  SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, config.stencilbits);
  SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS, gl_window_msaa ? 1 : 0);
  SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, gl_window_msaa ? 4 : 0);

  gishglcontext = SDL_GL_CreateContext(globalwindow);
  TO_DEBUG_LOG("GLRESET old %p new %p err=[%s]\n", oldctx, (void *)gishglcontext, SDL_GetError());
  if (!gishglcontext)
    return;

  loadglextentions();
  glDisable(GL_DEPTH_TEST);
  glDepthMask(GL_FALSE);

  for (count = 0; count < 2048; count++)
  {
    glGenTextures(1, &texture[count].glname);
    if (texture[count].glnamenormal)
      glGenTextures(1, &texture[count].glnamenormal);
    if (texture[count].glnamegloss)
      glGenTextures(1, &texture[count].glnamegloss);
  }
  levelatlas_glname = 0;
  levelatlas_ready  = 0;

  for (count = 0; count < 2048; count++)
    if (texture[count].sizex > 0 && texture[count].sizey > 0 && texture[count].rgba[0] != NULL)
    {
      setuptexture(count);
      reuploaded++;
    }

  TO_DEBUG_LOG("GLRESET reuploaded %d textures\n", reuploaded);
}

/* Force the driver to allocate the external ZS buffer while MSAA is still
   enabled on a fresh render surface.  The buffer size and the ZLS extent /
   stencil offset are latched from the AA mode at the first mid-scene kick
   and never resized afterwards; the retro pixelation frames run with
   GL_MULTISAMPLE disabled (game.c), so without this the buffer would be
   allocated 1x NOAA and later AA-mode ZS accesses would overrun it (GPU
   hang on the next level load).  With the buffer AA-sized and the extent
   registers AA, the unmultisampled frames' ZS accesses stay inside the
   allocation.  Called from prepareleveltextures() on every fresh surface. */
void primeglzsbuffer(void)
{
  unsigned char pixel[4];

  if (!gl_window_msaa)
    return;

  glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
  glClear(GL_COLOR_BUFFER_BIT);
  glReadPixels(0, 0, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
}
