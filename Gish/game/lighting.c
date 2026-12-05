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

#include "../game/lighting.h"

#include "../config.h"
#include "../game/block.h"
#include "../game/config.h"
#include "../game/game.h"
#include "../game/gameobject.h"
#include "../game/level.h"
#include "../game/prerender.h"
#include "../game/render.h"
#include "../math/vector.h"
#include "../physics/particle.h"
#include "../sdl/event.h"
#include "../video/texture.h"

#include <math.h>
#include <stdlib.h>

#if defined(GISH_INSTRUMENT)
#include "../sdl/sdl.h"
#endif

void setuplightingtextures(void)
{
  int count, count2;
  int texturenum;
  int red, green, blue, alpha;
  float vec[3];

  texturenum                       = 330;
  texture[texturenum].sizex        = 128;
  texture[texturenum].sizey        = 128;
  texture[texturenum].mipmaplevels = 1;
  texture[texturenum].format       = GL_RGBA;
  texture[texturenum].alphamap     = 0;
  texture[texturenum].normalmap    = 0;
  texture[texturenum].glossmap     = 0;
  texture[texturenum].wraps        = GL_CLAMP_TO_EDGE;
  texture[texturenum].wrapt        = GL_CLAMP_TO_EDGE;
  texture[texturenum].magfilter    = GL_LINEAR;
  texture[texturenum].minfilter    = GL_LINEAR;

  free(texture[texturenum].rgba[0]);
  texture[texturenum].rgba[0] = (unsigned int *)malloc(texture[texturenum].sizex * texture[texturenum].sizey * 4);

  for (count = 0; count < 128; count++)
    for (count2 = 0; count2 < 128; count2++)
    {
      vec[0] = ((float)count2 - 63.5f) / 64.0f;
      vec[1] = ((float)count - 63.5f) / 64.0f;
      vec[2] = sqrt(1.0f - (vec[0] * vec[0] + vec[1] * vec[1]));

      if (vec[2] < 0.0f)
        zerovector(vec);

      red   = 128.0f + vec[0] * 127.0f;
      green = 128.0f + vec[1] * 127.0f;
      blue  = 128.0f + vec[2] * 127.0f;
      alpha = 255;
#ifndef MAC
      texture[texturenum].rgba[0][count * 128 + count2] = (alpha << 24) + (blue << 16) + (green << 8) + red;
#endif
#ifdef MAC
      texture[texturenum].rgba[0][count * 128 + count2] = (red << 24) + (green << 16) + (blue << 8) + alpha;
#endif
    }

  setuptexture(texturenum);

  texturenum                       = 331;
  texture[texturenum].sizex        = 128;
  texture[texturenum].sizey        = 128;
  texture[texturenum].mipmaplevels = 1;
  texture[texturenum].format       = GL_ALPHA;
  texture[texturenum].alphamap     = 0;
  texture[texturenum].normalmap    = 0;
  texture[texturenum].glossmap     = 0;
  texture[texturenum].wraps        = GL_CLAMP_TO_EDGE;
  texture[texturenum].wrapt        = GL_CLAMP_TO_EDGE;
  texture[texturenum].magfilter    = GL_LINEAR;
  texture[texturenum].minfilter    = GL_LINEAR;

  free(texture[texturenum].rgba[0]);
  texture[texturenum].rgba[0] = (unsigned int *)malloc(texture[texturenum].sizex * texture[texturenum].sizey * 4);

  setuptexture(texturenum);

  texturenum                       = 332;
  texture[texturenum].sizex        = 128;
  texture[texturenum].sizey        = 128;
  texture[texturenum].mipmaplevels = 1;
  texture[texturenum].format       = GL_RGBA;
  texture[texturenum].alphamap     = 0;
  texture[texturenum].normalmap    = 0;
  texture[texturenum].glossmap     = 0;
  texture[texturenum].wraps        = GL_CLAMP_TO_EDGE;
  texture[texturenum].wrapt        = GL_CLAMP_TO_EDGE;
  texture[texturenum].magfilter    = GL_LINEAR;
  texture[texturenum].minfilter    = GL_LINEAR;

  free(texture[texturenum].rgba[0]);
  texture[texturenum].rgba[0] = (unsigned int *)malloc(texture[texturenum].sizex * texture[texturenum].sizey * 4);

  for (count = 0; count < 128; count++)
    for (count2 = 0; count2 < 128; count2++)
    {
      vec[0] = ((float)count2 - 63.5f) / 64.0f;
      vec[1] = ((float)count - 63.5f) / 64.0f;
      vec[2] = 1.0 - sqrt(vec[0] * vec[0] + vec[1] * vec[1]);

      if (vec[2] < 0.0f)
        zerovector(vec);

      red   = vec[2] * 255.0f;
      green = vec[2] * 255.0f;
      blue  = vec[2] * 255.0f;
      alpha = 255;
      // red&=(~31);
      // green&=(~31);
      // blue&=(~31);
#ifndef MAC
      texture[texturenum].rgba[0][count * 128 + count2] = (alpha << 24) + (blue << 16) + (green << 8) + red;
#endif
#ifdef MAC
      texture[texturenum].rgba[0][count * 128 + count2] = (red << 24) + (green << 16) + (blue << 8) + alpha;
#endif
    }

  setuptexture(texturenum);

  texturenum                       = 333;
  texture[texturenum].sizex        = 128;
  texture[texturenum].sizey        = 128;
  texture[texturenum].mipmaplevels = 1;
  texture[texturenum].format       = GL_RGB;
  texture[texturenum].alphamap     = 0;
  texture[texturenum].normalmap    = 0;
  texture[texturenum].glossmap     = 0;
  texture[texturenum].wraps        = GL_CLAMP_TO_EDGE;
  texture[texturenum].wrapt        = GL_CLAMP_TO_EDGE;
  texture[texturenum].magfilter    = GL_NEAREST;
  texture[texturenum].minfilter    = GL_NEAREST;

  free(texture[texturenum].rgba[0]);
  texture[texturenum].rgba[0] = (unsigned int *)malloc(texture[texturenum].sizex * texture[texturenum].sizey * 4);

  setuptexture(texturenum);

  texturenum                       = 334;
  texture[texturenum].sizex        = 256;
  texture[texturenum].sizey        = 256;
  texture[texturenum].mipmaplevels = 1;
  texture[texturenum].format       = GL_RGB;
  texture[texturenum].alphamap     = 0;
  texture[texturenum].normalmap    = 0;
  texture[texturenum].glossmap     = 0;
  texture[texturenum].wraps        = GL_CLAMP_TO_EDGE;
  texture[texturenum].wrapt        = GL_CLAMP_TO_EDGE;
  texture[texturenum].magfilter    = GL_NEAREST;
  texture[texturenum].minfilter    = GL_NEAREST;

  free(texture[texturenum].rgba[0]);
  texture[texturenum].rgba[0] = (unsigned int *)malloc(texture[texturenum].sizex * texture[texturenum].sizey * 4);

  setuptexture(texturenum);

  texturenum                       = 335;
  texture[texturenum].sizex        = 1;
  texture[texturenum].sizey        = 1;
  texture[texturenum].mipmaplevels = 1;
  texture[texturenum].format       = GL_RGB;
  texture[texturenum].alphamap     = 0;
  texture[texturenum].normalmap    = 0;
  texture[texturenum].glossmap     = 0;
  texture[texturenum].wraps        = GL_CLAMP_TO_EDGE;
  texture[texturenum].wrapt        = GL_CLAMP_TO_EDGE;
  texture[texturenum].magfilter    = GL_NEAREST;
  texture[texturenum].minfilter    = GL_NEAREST;

  free(texture[texturenum].rgba[0]);
  texture[texturenum].rgba[0] = (unsigned int *)malloc(texture[texturenum].sizex * texture[texturenum].sizey * 4);

  /* The local light colour used to be uploaded into this 1x1 texture with
     glTexSubImage2D() every frame, once per light.  ES 1.1 rejects an RGBA
     upload into an RGB texture, and when that happens the texel keeps
     whatever this malloc held, so every light draws the same arbitrary
     colour at full strength.  The format has to match the upload, and the
     texel is zeroed so a rejected upload shows nothing instead of a random
     blob.  The GLES specular pass no longer samples this texture at all (it
     passes the colour to the combiner as a texture-env constant instead), but
     the desktop path below still uses it. */
  texture[texturenum].rgba[0][0] = 0;
#if defined(GLES)
  texture[texturenum].format    = GL_RGBA;
#endif

  setuptexture(texturenum);
}

void setupframelighting_fix_cave6_boss(void)
{
  int count /*,count2*/;
  float vec[3];

  frame.numoflights = 0;
  for (count = 0; count < numofobjects; count++)
    if (frame.numoflights < 8)
      if (object[count].lighton)
      {
        if (object[count].lighttype >= 1 && object[count].lighttype <= 3)
        {
          // subtractvectors(vec,view.position,object[count].position);
          // vec[2]=0.0f;
          if (vectorlength(vec) < view.zoom + 2.0f + object[count].lightintensity * 0.5f)
          {
            // copyvector(frame.light[frame.numoflights].position,object[count].position);
            /*
            if (object[count].lighttype==3)
              {
              frame.light[frame.numoflights].position[0]+=((float)(rand()&255)/512.0f-0.25f);
              frame.light[frame.numoflights].position[1]+=((float)(rand()&255)/512.0f-0.25f);
              }
            */
            // copyvector(frame.light[frame.numoflights].color,object[count].lightcolor);
            // frame.light[frame.numoflights].intensity=object[count].lightintensity;
            /* boss.c only needs the light count.  Zero the rest of the entry
               so a mid-session switch to Lighting Off cannot render the data
               left behind by an earlier lit frame; this matches the zeroed
               state a fresh process starts with. */
            zerovector(frame.light[frame.numoflights].position);
            zerovector(frame.light[frame.numoflights].color);
            frame.light[frame.numoflights].intensity = 0.0f;
            frame.numoflights++;
          }
        }
      }
}

void setupframelighting(void)
{
  int count /*,count2*/;
  float vec[3];

  frame.numoflights = 0;
  for (count = 0; count < numofobjects; count++)
    if (frame.numoflights < 8)
      if (object[count].lighton)
      {
        if (object[count].lighttype >= 1 && object[count].lighttype <= 3)
        {
          subtractvectors(vec, view.position, object[count].position);
          vec[2] = 0.0f;
          if (vectorlength(vec) < view.zoom + 2.0f + object[count].lightintensity * 0.5f)
          {
            copyvector(frame.light[frame.numoflights].position, object[count].position);
            /*
            if (object[count].lighttype==3)
              {
              frame.light[frame.numoflights].position[0]+=((float)(rand()&255)/512.0f-0.25f);
              frame.light[frame.numoflights].position[1]+=((float)(rand()&255)/512.0f-0.25f);
              }
            */
            copyvector(frame.light[frame.numoflights].color, object[count].lightcolor);
            frame.light[frame.numoflights].intensity = object[count].lightintensity;
            frame.numoflights++;
          }
        }
      }

  // if (keyboard[SCAN_L])
  //  frame.numoflights=0;
}

/* ---------------------------------------------------------------------------
   Shadow quad batching

   rendershadows() only stamps stencil bits, so the order the extruded quads
   are drawn in cannot matter - a quad either sets its light's bit or leaves
   the buffer alone.  Every quad for one light can therefore be accumulated
   and issued as a single draw, instead of one glDrawArrays per edge (roughly
   1600 calls per frame, ~10 us each in Sony's GLES driver).  The buffer is
   flushed when it fills and once per light, before the stencil mask changes.
   --------------------------------------------------------------------------- */

#define SHADOWBATCH_QUADS 1024
static float shadowbatch_verts[SHADOWBATCH_QUADS * 18];
static int   shadowbatch_num;

static void shadowbatch_flush(void)
{
  if (shadowbatch_num == 0)
    return;

#if defined(GLES)
  glEnableClientState(GL_VERTEX_ARRAY);
  glVertexPointer(3, GL_FLOAT, 0, shadowbatch_verts);
  glDrawArrays(GL_TRIANGLES, 0, shadowbatch_num * 6);
  glDisableClientState(GL_VERTEX_ARRAY);
#endif

  shadowbatch_num = 0;
}

/* quad arrives as four (x,y,z) triples in fan order; stored as two triangles */
static void shadowbatch_add(const float *quad)
{
#if defined(GLES)
  static const int idx[6] = {0, 1, 2, 0, 2, 3};
  float *p;
  int i;

  if (shadowbatch_num >= SHADOWBATCH_QUADS)
    shadowbatch_flush();

  p = shadowbatch_verts + shadowbatch_num * 18;
  for (i = 0; i < 6; i++)
  {
    p[i * 3 + 0] = quad[idx[i] * 3 + 0];
    p[i * 3 + 1] = quad[idx[i] * 3 + 1];
    p[i * 3 + 2] = quad[idx[i] * 3 + 2];
  }
  shadowbatch_num++;
#else
  (void)quad;
#endif
}

void rendershadows(void)
{
  int count, count2, count3;
  int lightcount;
  int lightrange;
  int blocknum;
  float vec[3], vec2[3], vec3[3];
  float normal[3];
  // float scale;

  glDisable(GL_TEXTURE_2D);
  glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
  glEnable(GL_STENCIL_TEST);

  for (lightcount = 0; lightcount < frame.numoflights; lightcount++)
  {
    lightrange = frame.light[lightcount].intensity * 0.5f;

    glStencilMask((1 << lightcount));
    glStencilOp(GL_KEEP, GL_REPLACE, GL_REPLACE);
    glStencilFunc(GL_ALWAYS, (1 << lightcount), (1 << lightcount));

    for (count = view.position[1] - (view.zoomy + lightrange); count <= view.position[1] + (view.zoomy + lightrange);
         count++)
      if (count >= 0 && count < 256)
        for (count2 = view.position[0] - (view.zoomx + lightrange);
             count2 <= view.position[0] + (view.zoomx + lightrange); count2++)
          if (count2 >= 0 && count2 < 256)
          {
            blocknum = level.grid[count][count2];
            if (level.gridmod[count][count2] != 0)
              blocknum = 0;

            if (blocknum != 0)
            {
              for (count3 = 0; count3 < block[blocknum].numoflines; count3++)
                if (((level.gridflags[count][count2] >> count3) & 1) == 0)
                {
                  normal[0] = -(block[blocknum].line[count3][3] - block[blocknum].line[count3][1]);
                  normal[1] = (block[blocknum].line[count3][2] - block[blocknum].line[count3][0]);
                  normal[2] = 0.0f;
                  normalizevector(normal, normal);

                  vec[0] = (float)count2 + block[blocknum].line[count3][0];
                  vec[1] = (float)count + block[blocknum].line[count3][1];
                  vec[2] = 0.0f;
                  subtractvectors(vec2, frame.light[lightcount].position, vec);
                  if (dotproduct(vec2, normal) < 0.0f)
                  {
                    vec[0] = (float)count2 + block[blocknum].line[count3][2];
                    vec[1] = (float)count + block[blocknum].line[count3][3];
                    vec[2] = 0.0f;
                    subtractvectors(vec3, frame.light[lightcount].position, vec);

                    normalizevector(vec2, vec2);
                    normalizevector(vec3, vec3);

#if defined(GLES)
                    glEnableClientState(GL_VERTEX_ARRAY);
                    GLfloat quad[12];
#else
                    glBegin(GL_QUADS);
#endif
                    vec[0] = (float)count2 + block[blocknum].line[count3][0];
                    vec[1] = (float)count + block[blocknum].line[count3][1];
                    vec[2] = 0.0f;
#if defined(GLES)
                    quad[0] = vec[0];
                    quad[1] = vec[1];
                    quad[2] = vec[2];
#else
                    glVertex3fv(vec);
#endif

                    vec[0] = (float)count2 + block[blocknum].line[count3][2];
                    vec[1] = (float)count + block[blocknum].line[count3][3];
                    vec[2] = 0.0f;
#if defined(GLES)
                    quad[3] = vec[0];
                    quad[4] = vec[1];
                    quad[5] = vec[2];
#else
                    glVertex3fv(vec);
#endif
                    vec[0] = (float)count2 + block[blocknum].line[count3][2];
                    vec[1] = (float)count + block[blocknum].line[count3][3];
                    vec[2] = 0.0f;
                    scaleaddvectors(vec, vec, vec3, -frame.light[lightcount].intensity * 0.55f);
#if defined(GLES)
                    quad[6] = vec[0];
                    quad[7] = vec[1];
                    quad[8] = vec[2];
#else
                    glVertex3fv(vec);
#endif
                    vec[0] = (float)count2 + block[blocknum].line[count3][0];
                    vec[1] = (float)count + block[blocknum].line[count3][1];
                    vec[2] = 0.0f;
                    scaleaddvectors(vec, vec, vec2, -frame.light[lightcount].intensity * 0.55f);
#if defined(GLES)
                    quad[9]  = vec[0];
                    quad[10] = vec[1];
                    quad[11] = vec[2];
#else
                    glVertex3fv(vec);
#endif
#if defined(GLES)
                    shadowbatch_add(quad);
#else
                    glEnd();
#endif
                  }
                }
            }
          }

    for (count = 0; count < numofobjects; count++)
      if (object[count].timetolive >= 50)
      {
        if (object[count].type == 2)
        {
          for (count2 = 0; count2 < 4; count2++)
          {
            normal[0] = -(particle[object[count].particle[((count2 + 1) & 3)]].position[1]
                          - particle[object[count].particle[count2]].position[1]);
            normal[1] = (particle[object[count].particle[((count2 + 1) & 3)]].position[0]
                         - particle[object[count].particle[count2]].position[0]);
            normal[2] = 0.0f;
            normalizevector(normal, normal);

            subtractvectors(vec2, frame.light[lightcount].position, particle[object[count].particle[count2]].position);
            if (dotproduct(vec2, normal) < 0.0f)
            {
              subtractvectors(vec3, frame.light[lightcount].position,
                              particle[object[count].particle[((count2 + 1) & 3)]].position);

              normalizevector(vec2, vec2);
              normalizevector(vec3, vec3);

#if defined(GLES)
              glEnableClientState(GL_VERTEX_ARRAY);
              GLfloat quad[12];
#else
              glBegin(GL_QUADS);
#endif
              scaleaddvectors(vec, particle[object[count].particle[count2]].position, vec2, -0.0f);
#if defined(GLES)
              quad[0] = vec[0];
              quad[1] = vec[1];
              quad[2] = vec[2];
#else
              glVertex3fv(vec);
#endif
              scaleaddvectors(vec, particle[object[count].particle[((count2 + 1) & 3)]].position, vec3, -0.0f);
#if defined(GLES)
              quad[3] = vec[0];
              quad[4] = vec[1];
              quad[5] = vec[2];
#else
              glVertex3fv(vec);
#endif
              scaleaddvectors(vec, particle[object[count].particle[((count2 + 1) & 3)]].position, vec3,
                              -frame.light[lightcount].intensity * 0.55f);
#if defined(GLES)
              quad[6] = vec[0];
              quad[7] = vec[1];
              quad[8] = vec[2];
#else
              glVertex3fv(vec);
#endif
              scaleaddvectors(vec, particle[object[count].particle[count2]].position, vec2,
                              -frame.light[lightcount].intensity * 0.55f);
#if defined(GLES)
              quad[9]  = vec[0];
              quad[10] = vec[1];
              quad[11] = vec[2];
#else
              glVertex3fv(vec);
#endif
#if defined(GLES)
              shadowbatch_add(quad);
#else
              glEnd();
#endif
            }
          }
        }
      }

    shadowbatch_flush();
  }

  glDisable(GL_STENCIL_TEST);
  glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_FALSE);
  glEnable(GL_TEXTURE_2D);
}

#if defined(GLES)
/* Port of the desktop specular pass: a 32-triangle fan over the object hull,
   where unit 0 runs dot3(normal map 330, per-vertex light direction) and unit
   1 multiplies the result by the light's tint, passed as a texture-env
   constant.  The dot product itself stays on the GPU; only the light direction
   and the normal-map coordinate are worked out per vertex, exactly as the
   desktop immediate-mode loop does.

   Every piece of state the fan needs is set here explicitly instead of being
   inherited: a stale texture unit used to leave unit 0 in MODULATE, and the
   fan then came out as the normal map itself - a bright gradient over the
   whole object.  Vertex alpha is 0 as a second line of defence: if the
   combiner is ever ignored, alpha ends up 0, the alpha test discards the fan,
   and the pass disappears instead of flooding the object. */
#define SPEC_FLOATS 9 /* position 3 + colour 4 + texcoord 2 */

/* Sub-pixel offsets, in pixels relative to the pixel centre, used when
   config.specularaa is on.  The fan is emitted once per offset on a 2x2 grid
   and each copy gets a quarter of the tint, so a rim pixel that survives the
   alpha test in only some of the copies ends up part grey instead of
   all-or-nothing.  That is the only way to antialias a binary alpha-test edge:
   MSAA samples triangle coverage, and this edge is in the middle of the
   triangles, while alpha-to-coverage is ignored by this driver. */
#define SPECULAR_SUBSAMPLES 4

static float specularverts[SPECULAR_SUBSAMPLES * 32 * 3 * SPEC_FLOATS];

static const float specularoffset[SPECULAR_SUBSAMPLES][2] =
{
  { -0.25f, -0.25f },
  {  0.25f, -0.25f },
  { -0.25f,  0.25f },
  {  0.25f,  0.25f }
};

/* Normal-map coordinate of each hull vertex.  It depends on the hull only, so
   it is rebuilt once per object rather than once per light per triangle. */
static float specularuv[32][2];

/* Encoded light direction at each hull vertex plus the centre: one evaluation
   per vertex instead of one per triangle. */
static float specularcol[33][3];

#if defined(GISH_INSTRUMENT)
/* ---------------------------------------------------------------------------
   PERF INSTRUMENTATION (temporary) - specular pass.

   renderobjectspecular() runs inside renderobjects(), so its cost used to be
   hidden inside the single "obj" PERF slot.  These counters are accumulated
   for every call in a frame and emitted on the SPEC line from game.c; a
   release build compiles all of them out.

   ticks are CPU time: light-vector/vertex-array construction plus the time
   spent inside the driver calls, not GPU execution time.  The split between
   build and draw is what shows whether the 4x geometry of specular AA is
   costing CPU or submission; the peak is the worst single frame in the
   report window, i.e. the number that matches a dropped frame.
   --------------------------------------------------------------------------- */
unsigned long long perf_spec_ticks;      /* whole pass, all objects       */
unsigned long long perf_spec_frame_ticks;/* same, one frame only          */
unsigned long long perf_spec_peak_ticks; /* worst single frame            */
unsigned long long perf_spec_build_ticks;/* light calc + vertex fill      */
unsigned long long perf_spec_draw_ticks; /* state setup + glDrawArrays    */
int                perf_spec_objs;       /* objects that entered the pass */
int                perf_spec_pairs;      /* object x light fans drawn     */
int                perf_spec_draws;      /* glDrawArrays calls            */
int                perf_spec_verts;      /* vertices submitted            */
#endif

/* Edge normal of the hull at vertex i, mapped into the normal map's 0..1
   range - the same expression the desktop loop uses. */
static void specularnormal(float *out, float vertex[][3], int i)
{
  float vec[3], vec2[3];
  int prev = (i - 1) & 31;
  int next = (i + 1) & 31;

  vec2[0] = vertex[i][1] - vertex[next][1];
  vec2[1] = vertex[next][0] - vertex[i][0];
  vec2[2] = 0.0f;
  vec[0]  = vertex[prev][1] - vertex[i][1];
  vec[1]  = vertex[i][0] - vertex[prev][0];
  vec[2]  = 0.0f;

  normalizevector(vec2, vec2);
  normalizevector(vec, vec);
  addvectors(vec2, vec2, vec);
  normalizevector(vec2, vec2);

  out[0] = 0.5f + vec2[0] * 0.5f;
  out[1] = 0.5f + vec2[1] * 0.5f;
}

/* The encoded light direction the desktop pass feeds to the combiner:
   0.5 + 0.5 * normalize(normalize(light - p) + z). */
static void speclightvector(float *out, float *lightpos, float *p)
{
  float vec[3];

  subtractvectors(vec, lightpos, p);
  if (vec[0] * vec[0] + vec[1] * vec[1] + vec[2] * vec[2] < 1.0e-6f)
  {
    out[0] = 0.5f;
    out[1] = 0.5f;
    out[2] = 0.5f;
    return;
  }
  normalizevector(vec, vec);
  addvectors(vec, vec, zaxis);
  normalizevector(vec, vec);

  out[0] = 0.5f + vec[0] * 0.5f;
  out[1] = 0.5f + vec[1] * 0.5f;
  out[2] = 0.5f + vec[2] * 0.5f;
}

static void renderobjectspecular_gles(int objectnum)
{
  int count, lightcount, sample, samples;
  float vec[3];
  float scale;
  float spectint[4];
  float pixel;
#if defined(GISH_INSTRUMENT)
  Uint64 spec_t0, spec_t1;
#endif

  if (frame.numoflights < 1)
    return;

  samples = config.specularaa ? SPECULAR_SUBSAMPLES : 1;
#if defined(GISH_INSTRUMENT)
  perf_spec_objs++;
#endif

  /* One pixel in world units.  The world box is 2 * (0.75 * view.zoom) units
     tall and spans the whole render height, so this is the same factor for
     every aspect mode.  It converts the sub-pixel offsets above into world
     space (objects are drawn with rotation and translation only, no scale). */
  pixel = (view.zoom * 1.5f) / (float)windowinfo.resolutiony;

  /* Hull normals do not depend on the light. */
  for (count = 0; count < 32; count++)
    specularnormal(specularuv[count], objectrender[objectnum].vertex, count);

  /* Unit 0 becomes dot3(normal map, light direction), the desktop setup spelled
     with the ES 1.1 names.  Unit 0 is made active first: the combiner state
     belongs to whichever unit is active, and inheriting that is what used to
     break the pass. */
  glActiveTextureARB(GL_TEXTURE0_ARB);
  glEnable(GL_TEXTURE_2D);
  glBindTexture(GL_TEXTURE_2D, texture[330].glname);
  glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_COMBINE);
  glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_RGB, GL_DOT3_RGBA);
  glTexEnvi(GL_TEXTURE_ENV, GL_SRC0_RGB, GL_TEXTURE);
  glTexEnvi(GL_TEXTURE_ENV, GL_SRC1_RGB, GL_PRIMARY_COLOR);

  /* Unit 1 multiplies that dot by the light's tint.  The tint is a
     texture-env constant, not a texture: it is a plain per-unit RGBA value
     that goes straight into the combiner hardware, so a light now costs one
     glTexEnvfv() instead of a 1x1 texture upload.  The upload was the
     problem - the driver services a full-size sub-upload by allocating fresh
     device memory and copying into it asynchronously, and it does not
     initialise that memory first, so a fan drawn before the copy landed read
     garbage and the highlight flashed.  A constant cannot be read
     half-written.

     The seed desktop pass used a 1x1 texture only because glColor is already
     carrying the per-vertex light direction; the value it stored is exactly
     this light colour * min(1, intensity / distance^2).  Alpha stays 1 so the
     alpha test still sees the raw dot. */
  glActiveTextureARB(GL_TEXTURE1_ARB);
  glEnable(GL_TEXTURE_2D);
  glBindTexture(GL_TEXTURE_2D, texture[335].glname);
  glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_COMBINE);
  glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_RGB, GL_MODULATE);
  glTexEnvi(GL_TEXTURE_ENV, GL_SRC0_RGB, GL_PREVIOUS);
  glTexEnvi(GL_TEXTURE_ENV, GL_SRC1_RGB, GL_CONSTANT);
  glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_ALPHA, GL_MODULATE);
  glTexEnvi(GL_TEXTURE_ENV, GL_SRC0_ALPHA, GL_PREVIOUS);
  glTexEnvi(GL_TEXTURE_ENV, GL_SRC1_ALPHA, GL_CONSTANT);

  for (lightcount = 0; lightcount < frame.numoflights; lightcount++)
  {
#if defined(GISH_INSTRUMENT)
    spec_t0 = SDL_GetPerformanceCounter();
#endif
    for (count = 0; count < 33; count++)
      speclightvector(specularcol[count], frame.light[lightcount].position,
                      objectrender[objectnum].vertex[count]);

    /* Same fan as the immediate-mode loop below: rim, next rim, centre.
       With specularaa on, the whole fan is emitted once per sub-pixel offset
       and every copy is displaced by a fraction of a pixel.  Only the
       positions move; colours and normal-map coordinates are shared. */
    for (sample = 0; sample < samples; sample++)
    {
      float ox = 0.0f;
      float oy = 0.0f;

      if (samples > 1)
      {
        ox = specularoffset[sample][0] * pixel;
        oy = specularoffset[sample][1] * pixel;
      }

      for (count = 0; count < 32; count++)
      {
        float *vtx = specularverts + ((sample * 32) + count) * 3 * SPEC_FLOATS;
        int next   = (count + 1) & 31;

        vtx[0] = objectrender[objectnum].vertex[count][0] + ox;
        vtx[1] = objectrender[objectnum].vertex[count][1] + oy;
        vtx[2] = objectrender[objectnum].vertex[count][2];
        vtx[3] = specularcol[count][0];
        vtx[4] = specularcol[count][1];
        vtx[5] = specularcol[count][2];
        vtx[6] = 0.0f;
        vtx[7] = specularuv[count][0];
        vtx[8] = specularuv[count][1];

        vtx[9]  = objectrender[objectnum].vertex[next][0] + ox;
        vtx[10] = objectrender[objectnum].vertex[next][1] + oy;
        vtx[11] = objectrender[objectnum].vertex[next][2];
        vtx[12] = specularcol[next][0];
        vtx[13] = specularcol[next][1];
        vtx[14] = specularcol[next][2];
        vtx[15] = 0.0f;
        vtx[16] = specularuv[next][0];
        vtx[17] = specularuv[next][1];

        vtx[18] = objectrender[objectnum].vertex[32][0] + ox;
        vtx[19] = objectrender[objectnum].vertex[32][1] + oy;
        vtx[20] = objectrender[objectnum].vertex[32][2];
        vtx[21] = specularcol[32][0];
        vtx[22] = specularcol[32][1];
        vtx[23] = specularcol[32][2];
        vtx[24] = 0.0f;
        vtx[25] = 0.5f;
        vtx[26] = 0.5f;
      }
    }

#if defined(GISH_INSTRUMENT)
    spec_t1              = SDL_GetPerformanceCounter();
    perf_spec_build_ticks += spec_t1 - spec_t0;
#endif

    subtractvectors(vec, frame.light[lightcount].position, objectrender[objectnum].vertex[32]);
    scale = frame.light[lightcount].intensity / (vec[0] * vec[0] + vec[1] * vec[1]);
    if (scale > 1.0f)
      scale = 1.0f;
    scalevector(vec, frame.light[lightcount].color, scale);

    /* Divided by the sample count so the copies sum back to the single-pass
       brightness where all of them pass the alpha test.  Alpha stays 1: it is
       what the alpha test reads, not part of the colour. */
    spectint[0] = vec[0] / (float)samples;
    spectint[1] = vec[1] / (float)samples;
    spectint[2] = vec[2] / (float)samples;
    spectint[3] = 1.0f;
    glActiveTextureARB(GL_TEXTURE1_ARB);
    glTexEnvfv(GL_TEXTURE_ENV, GL_TEXTURE_ENV_COLOR, spectint);

    /* The dot lands in alpha; the alpha test keeps only the saturated part of
       the gradient, which is what the desktop build does and is why the spot
       has a hard, unantialiased edge.  With specularaa on this is unchanged -
       the antialiasing comes from the sub-pixel copies above, each carrying a
       quarter of the tint, so a rim pixel that passes in one, two or three of
       them is a quarter, half or three quarters as bright. */
    glEnable(GL_ALPHA_TEST);
    glAlphaFunc(GL_GREATER, 31.0f / 32.0f);
    glBlendFunc(GL_ONE, GL_ONE);

    glEnable(GL_STENCIL_TEST);
    glStencilMask((1 << lightcount));
    glStencilOp(GL_KEEP, GL_KEEP, GL_KEEP);
    glStencilFunc(GL_NOTEQUAL, (1 << lightcount), (1 << lightcount));

    glClientActiveTexture(GL_TEXTURE0);
    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_COLOR_ARRAY);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    glVertexPointer(3, GL_FLOAT, SPEC_FLOATS * sizeof(float), specularverts);
    glColorPointer(4, GL_FLOAT, SPEC_FLOATS * sizeof(float), specularverts + 3);
    glTexCoordPointer(2, GL_FLOAT, SPEC_FLOATS * sizeof(float), specularverts + 7);

    /* Unit 1 does not sample its texture any more; the coordinates cost
       nothing to keep and the vertex layout stays as it was. */
    glClientActiveTexture(GL_TEXTURE1);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    glTexCoordPointer(2, GL_FLOAT, SPEC_FLOATS * sizeof(float), specularverts + 7);
    glClientActiveTexture(GL_TEXTURE0);

    glDrawArrays(GL_TRIANGLES, 0, samples * 32 * 3);
#if defined(GISH_INSTRUMENT)
    perf_spec_pairs++;
    perf_spec_draws++;
    perf_spec_verts += samples * 32 * 3;
    perf_spec_draw_ticks += SDL_GetPerformanceCounter() - spec_t1;
#endif

    glDisableClientState(GL_COLOR_ARRAY);
    glDisableClientState(GL_VERTEX_ARRAY);
    glDisableClientState(GL_TEXTURE_COORD_ARRAY);
    glClientActiveTexture(GL_TEXTURE1);
    glDisableClientState(GL_TEXTURE_COORD_ARRAY);
    glClientActiveTexture(GL_TEXTURE0);

    glDisable(GL_STENCIL_TEST);
    glDisable(GL_ALPHA_TEST);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
  }

  /* Hand the units back the way renderobjects() expects them: unit 1 back on
     the light gradient but off again, since the eye quad drawn next must not
     be modulated by it (the per-object lighting pass re-enables it). */
  glActiveTextureARB(GL_TEXTURE1_ARB);
  glBindTexture(GL_TEXTURE_2D, texture[332].glname);
  glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
  glDisable(GL_TEXTURE_2D);
  glActiveTextureARB(GL_TEXTURE0_ARB);
  glEnable(GL_TEXTURE_2D);
  glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
}

void renderobjectspecular(int objectnum)
{
  if (!config.specular)
    return;
#if defined(GISH_INSTRUMENT)
  {
    Uint64 t0 = SDL_GetPerformanceCounter();
    renderobjectspecular_gles(objectnum);
    Uint64 dt = SDL_GetPerformanceCounter() - t0;
    perf_spec_ticks += dt;
    perf_spec_frame_ticks += dt;
  }
#else
  renderobjectspecular_gles(objectnum);
#endif
}
#else

void renderobjectspecular(int objectnum)
{
  int count /*,count2*/;
  int lightcount;
  float vec[3], vec2[3] /*,vec3[3]*/;
  // float normal[3];
  // float windowsize;
  float scale;
  char tempcolor[4];

  if (windowinfo.bitsperpixel != 32)
    return;
  if (!config.specular)
    return;
  if (!glext.texture_env_dot3)
    return;

  for (lightcount = 0; lightcount < frame.numoflights; lightcount++)
  {
#if !defined(GLES)
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_COMBINE_ARB);
    glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_RGB_ARB, GL_DOT3_RGBA_ARB);
    glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE0_RGB_ARB, GL_TEXTURE);
    glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE1_RGB_ARB, GL_PRIMARY_COLOR_ARB);
#endif
    // glColorMask(GL_FALSE,GL_FALSE,GL_FALSE,GL_TRUE);

    glEnable(GL_ALPHA_TEST);

    glEnable(GL_STENCIL_TEST);
    glStencilMask((1 << lightcount));
    glStencilOp(GL_KEEP, GL_KEEP, GL_KEEP);
    glStencilFunc(GL_NOTEQUAL, (1 << lightcount), (1 << lightcount));

    glBlendFunc(GL_ONE, GL_ONE);

    glBindTexture(GL_TEXTURE_2D, texture[330].glname);

    glActiveTextureARB(GL_TEXTURE1_ARB);

    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, texture[335].glname);

    glAlphaFunc(GL_GREATER, 1.0f - 1.0f / 32.0f);

    subtractvectors(vec, frame.light[lightcount].position, objectrender[objectnum].vertex[32]);
    scale = frame.light[lightcount].intensity / (vec[0] * vec[0] + vec[1] * vec[1]);

    if (scale > 1.0f)
      scale = 1.0f;
    scalevector(vec, frame.light[lightcount].color, scale);

    tempcolor[0] = vec[0] * 255.0f;
    tempcolor[1] = vec[1] * 255.0f;
    tempcolor[2] = vec[2] * 255.0f;
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, tempcolor);

    for (count = 0; count < 32; count++)
    {
      glBegin(GL_TRIANGLES);

      subtractvectors(vec, frame.light[lightcount].position, objectrender[objectnum].vertex[count]);
      normalizevector(vec, vec);
      addvectors(vec, vec, zaxis);
      normalizevector(vec, vec);
      vec[0] = 0.5f + vec[0] * 0.5f;
      vec[1] = 0.5f + vec[1] * 0.5f;
      vec[2] = 0.5f + vec[2] * 0.5f;
      glColor3fv(vec);

      vec2[0] = objectrender[objectnum].vertex[((count + 0) & 31)][1]
                - objectrender[objectnum].vertex[((count + 1) & 31)][1];
      vec2[1] = objectrender[objectnum].vertex[((count + 1) & 31)][0]
                - objectrender[objectnum].vertex[((count + 0) & 31)][0];
      vec2[2] = 0.0f;
      vec[0] = objectrender[objectnum].vertex[((count - 1) & 31)][1]
               - objectrender[objectnum].vertex[((count + 0) & 31)][1];
      vec[1] = objectrender[objectnum].vertex[((count + 0) & 31)][0]
               - objectrender[objectnum].vertex[((count - 1) & 31)][0];
      vec[2] = 0.0f;
      normalizevector(vec2, vec2);
      normalizevector(vec, vec);
      addvectors(vec2, vec2, vec);
      normalizevector(vec2, vec2);
      glTexCoord2f(0.5f + vec2[0] * 0.5f, 0.5f + vec2[1] * 0.5f);
      glMultiTexCoord2fARB(GL_TEXTURE1_ARB, 0.0f, 0.0f);
      glVertex3fv(objectrender[objectnum].vertex[count]);

      subtractvectors(vec, frame.light[lightcount].position, objectrender[objectnum].vertex[((count + 1) & 31)]);
      normalizevector(vec, vec);
      addvectors(vec, vec, zaxis);
      normalizevector(vec, vec);
      vec[0] = 0.5f + vec[0] * 0.5f;
      vec[1] = 0.5f + vec[1] * 0.5f;
      vec[2] = 0.5f + vec[2] * 0.5f;
      glColor3fv(vec);

      vec2[0] = objectrender[objectnum].vertex[((count + 1) & 31)][1]
                - objectrender[objectnum].vertex[((count + 2) & 31)][1];
      vec2[1] = objectrender[objectnum].vertex[((count + 2) & 31)][0]
                - objectrender[objectnum].vertex[((count + 1) & 31)][0];
      vec2[2] = 0.0f;
      vec[0] = objectrender[objectnum].vertex[((count + 0) & 31)][1]
               - objectrender[objectnum].vertex[((count + 1) & 31)][1];
      vec[1] = objectrender[objectnum].vertex[((count + 1) & 31)][0]
               - objectrender[objectnum].vertex[((count + 0) & 31)][0];
      vec[2] = 0.0f;
      normalizevector(vec2, vec2);
      normalizevector(vec, vec);
      addvectors(vec2, vec2, vec);
      normalizevector(vec2, vec2);
      glTexCoord2f(0.5f + vec2[0] * 0.5f, 0.5f + vec2[1] * 0.5f);
      glMultiTexCoord2fARB(GL_TEXTURE1_ARB, 0.0f, 0.0f);
      glVertex3fv(objectrender[objectnum].vertex[((count + 1) & 31)]);

      subtractvectors(vec, frame.light[lightcount].position, objectrender[objectnum].vertex[32]);
      normalizevector(vec, vec);
      addvectors(vec, vec, zaxis);
      normalizevector(vec, vec);
      vec[0] = 0.5f + vec[0] * 0.5f;
      vec[1] = 0.5f + vec[1] * 0.5f;
      vec[2] = 0.5f + vec[2] * 0.5f;
      glColor3fv(vec);

      glTexCoord2f(0.5f, 0.5f);
      glMultiTexCoord2fARB(GL_TEXTURE1_ARB, 0.0f, 0.0f);
      glVertex3fv(objectrender[objectnum].vertex[32]);

      glEnd();
    }
    /*
    glAlphaFunc(GL_GREATER,1.0f-1.0f/32.0f-1.0f/32.0f);

    subtractvectors(vec,frame.light[lightcount].position,objectrender[objectnum].vertex[32]);
    scale=frame.light[lightcount].intensity/(vec[0]*vec[0]+vec[1]*vec[1]);
    if (scale>1.0f)
      scale=1.0f;
    scalevector(vec,frame.light[lightcount].color,scale);

    tempcolor[0]=vec[0]*192.0f;
    tempcolor[1]=vec[1]*192.0f;
    tempcolor[2]=vec[2]*192.0f;
    glTexSubImage2D(GL_TEXTURE_2D,0,0,0,1,1,GL_RGBA,GL_UNSIGNED_BYTE,tempcolor);

    for (count=0;count<32;count++)
      {
      glBegin(GL_TRIANGLES);

      subtractvectors(vec,frame.light[lightcount].position,objectrender[objectnum].vertex[count]);
      normalizevector(vec,vec);
      addvectors(vec,vec,zaxis);
      normalizevector(vec,vec);
      vec[0]=0.5f+vec[0]*0.5f;
      vec[1]=0.5f+vec[1]*0.5f;
      vec[2]=0.5f+vec[2]*0.5f;
      glColor3fv(vec);

      vec2[0]=objectrender[objectnum].vertex[((count+0)&31)][1]-objectrender[objectnum].vertex[((count+1)&31)][1];
      vec2[1]=objectrender[objectnum].vertex[((count+1)&31)][0]-objectrender[objectnum].vertex[((count+0)&31)][0];
      vec2[2]=0.0f;
      vec[0]=objectrender[objectnum].vertex[((count-1)&31)][1]-objectrender[objectnum].vertex[((count+0)&31)][1];
      vec[1]=objectrender[objectnum].vertex[((count+0)&31)][0]-objectrender[objectnum].vertex[((count-1)&31)][0];
      vec[2]=0.0f;
      normalizevector(vec2,vec2);
      normalizevector(vec,vec);
      addvectors(vec2,vec2,vec);
      normalizevector(vec2,vec2);
      glTexCoord2f(0.5f+vec2[0]*0.5f,0.5f+vec2[1]*0.5f);
      glMultiTexCoord2fARB(GL_TEXTURE1_ARB,0.0f,0.0f);
      glVertex3fv(objectrender[objectnum].vertex[count]);

      subtractvectors(vec,frame.light[lightcount].position,objectrender[objectnum].vertex[((count+1)&31)]);
      normalizevector(vec,vec);
      addvectors(vec,vec,zaxis);
      normalizevector(vec,vec);
      vec[0]=0.5f+vec[0]*0.5f;
      vec[1]=0.5f+vec[1]*0.5f;
      vec[2]=0.5f+vec[2]*0.5f;
      glColor3fv(vec);

      vec2[0]=objectrender[objectnum].vertex[((count+1)&31)][1]-objectrender[objectnum].vertex[((count+2)&31)][1];
      vec2[1]=objectrender[objectnum].vertex[((count+2)&31)][0]-objectrender[objectnum].vertex[((count+1)&31)][0];
      vec2[2]=0.0f;
      vec[0]=objectrender[objectnum].vertex[((count+0)&31)][1]-objectrender[objectnum].vertex[((count+1)&31)][1];
      vec[1]=objectrender[objectnum].vertex[((count+1)&31)][0]-objectrender[objectnum].vertex[((count+0)&31)][0];
      vec[2]=0.0f;
      normalizevector(vec2,vec2);
      normalizevector(vec,vec);
      addvectors(vec2,vec2,vec);
      normalizevector(vec2,vec2);
      glTexCoord2f(0.5f+vec2[0]*0.5f,0.5f+vec2[1]*0.5f);
      glMultiTexCoord2fARB(GL_TEXTURE1_ARB,0.0f,0.0f);
      glVertex3fv(objectrender[objectnum].vertex[((count+1)&31)]);

      subtractvectors(vec,frame.light[lightcount].position,objectrender[objectnum].vertex[32]);
      normalizevector(vec,vec);
      addvectors(vec,vec,zaxis);
      normalizevector(vec,vec);
      vec[0]=0.5f+vec[0]*0.5f;
      vec[1]=0.5f+vec[1]*0.5f;
      vec[2]=0.5f+vec[2]*0.5f;
      glColor3fv(vec);

      glTexCoord2f(0.5f,0.5f);
      glMultiTexCoord2fARB(GL_TEXTURE1_ARB,0.0f,0.0f);
      glVertex3fv(objectrender[objectnum].vertex[32]);

      glEnd();
      }
    */

    glDisable(GL_TEXTURE_2D);
    glActiveTextureARB(GL_TEXTURE0_ARB);

    glDisable(GL_ALPHA_TEST);

    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);

    glDisable(GL_STENCIL_TEST);

    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
  }
}
#endif
