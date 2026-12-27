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

#include "../game/game.h"

#include "../audio/audio.h"
#include "../config.h"
#include "../game/animation.h"
#include "../game/boss.h"
#include "../game/config.h"
#include "../game/custom.h"
#include "../game/editor.h"
#include "../game/english.h"
#include "../game/gameaudio.h"
#include "../game/gameobject.h"
#include "../game/level.h"
#include "../game/lighting.h"
#include "../game/logic.h"
#include "../game/mainmenu.h"
#include "../game/music.h"
#include "../game/objfunc.h"
#include "../game/options.h"
#include "../game/physics.h"
#include "../game/prerender.h"
#include "../game/random.h"
#include "../game/record.h"
#include "../game/render.h"
#include "../game/replay.h"
#include "../game/setup.h"
#include "../game/sprite.h"
#include "../input/joystick.h"
#include "../input/keyboard.h"
#include "../input/mouse.h"
#include "../math/vector.h"
#include "../menu/menu.h"
#include "../physics/bond.h"
#include "../physics/particle.h"
#include "../sdl/event.h"
#include "../sdl/sdl.h"
#include "../sdl/video.h"
#include "../video/glfunc.h"
#include "../video/opengl.h"
#include "../video/text.h"
#include "../video/texture.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#if defined(GISH_INSTRUMENT) && defined(__vita__)
#include <psp2/kernel/sysmem.h>
#include <psp2/power.h>
#endif

_view view;
_game game;

// EXL: Some Gish settings
int fps_enabled                    = 0;
int lighting_enabled               = 0;
int shadow_enabled                 = 0;
int touchcontrols                  = 0;
int cache_fix                      = 0;
int disable_frame                  = 0;
float z_zoom                       = 10.0f;
int fix_boss_logic_when_lights_off = 0;

int fps, fps_cache = 0, fps_renew = 0, fps_mean;

/* Render-time frame interpolation (config.txt: frameinterpolation=1).  The
   renderer draws between the previous and the current simulation step, so the
   stepped positions are saved here while the blended ones are drawn and put
   back once the frame's world drawing is done.  The sizes match particle[16384]
   (physics/particle.h) and object[512] (game/gameobject.h). */
static float particlepossave[16384][3];
static float objectpossave[512][3];

#if defined(GISH_INSTRUMENT)
/* ---------------------------------------------------------------------------
   PERF INSTRUMENTATION - simulation breakdown

   Compiled only when configured with -DGISH_INSTRUMENT=ON (see CMakeLists.txt).
   A release build contains none of this: no timers, no counters, no report
   strings.

   The render side is ticked inside gameloop(); the sim side is ticked inside
   simulation(), so these counters have to live at file scope.  Each slot is
   ticked once per simulation step, so the reported averages are ms per step.

   The perf lines are mirrored to <gishDataPath>perf.log as well, because a
   dropped Cat-A-Log connection silently loses whole sections of a session.

   Remove this block and every PERF_SIM/PERF_EMIT call before a public release.
   --------------------------------------------------------------------------- */

enum
{
  PERFSIM_PARTICLES = 0, /* particlesimulation, lifetime, gravity, particlecollision */
  PERFSIM_OBJWORLD,      /* objectcollision() loop    - objects vs level blocks   */
  PERFSIM_OBJOBJ,        /* objectcollisionobject()   - objects vs each other      */
  PERFSIM_CYCLE,         /* objectcycle() + objectanimation()                      */
  PERFSIM_BONDS,         /* bondsimulation2()                                      */
  PERFSIM_CHECKBONDS,    /* checkbonds()                                           */
  PERFSIM_OBJTTL,        /* objecttimetolive()                                     */
  PERFSIM_SPRITES,       /* spritesimulation() + spritetimetolive()                */
  PERFSIM_BOSS,          /* bosssimulation() + bosstimetolive()                    */
  PERFSIM_DAMAGE,        /* damage / particle-spawn loop at the end of simulation  */
  PERFSIM_LOGIC,         /* gamelogic(), ticked from the step loop in gameloop()   */
  PERFSIM_SLOTS
};

static Uint64 perf_simsec[PERFSIM_SLOTS], perf_simsec_max[PERFSIM_SLOTS];
static Uint64 perf_simtick;
static int perf_maxobjs, perf_maxbonds, perf_maxparts;
/* report-window sums of the object-pass counters filled by render.c */
static unsigned long long perf_obj_binds_sum, perf_obj_switches_sum, perf_obj_objs_sum;
static unsigned long long perf_obj_sec_sum[10], perf_obj_type1_sum, perf_obj_basedraws_sum,
    perf_obj_type1draws_sum, perf_obj_lightbody_sum, perf_obj_lightedge_sum;

#define PERF_SIM(i)                                                                                                    \
  do                                                                                                                   \
  {                                                                                                                    \
    Uint64 _sn = SDL_GetPerformanceCounter(), _sd = _sn - perf_simtick;                                                \
    perf_simsec[i] += _sd;                                                                                             \
    if (_sd > perf_simsec_max[i])                                                                                      \
      perf_simsec_max[i] = _sd;                                                                                        \
    perf_simtick = _sn;                                                                                                \
  } while (0)

/* PERF INSTRUMENTATION (temporary) - bondsimulation2() sub-timers.
   A probe charges the time since the previous probe to one slot.  Every probe
   costs one sceKernelGetProcessTimeWide() read (~0.2 us, 1 us resolution), so
   the empty calibration loop below measures that cost and it can be
   subtracted from the reported numbers. */
unsigned long long perf_bond_us[PERFBOND_SLOTS];
unsigned long long perf_bond_tick;
int                perf_bond_max;
long long          perf_bond_temps;
long long          perf_bond_itcnt[PERFBOND_TYPES];

void perf_bond_start(void) { perf_bond_tick = SDL_GetPerformanceCounter(); }

void perf_bond_probe(int slot)
{
  Uint64 now    = SDL_GetPerformanceCounter();
  perf_bond_us[slot] += now - perf_bond_tick;
  perf_bond_tick = now;
}

/* stderr -> Cat-A-Log.  Deliberately no file mirror: writing to ux0: costs
   many milliseconds and was visible in the profile as a hitch every 1-3 s.

   One write per report, not one per line: each line sent to Cat-A-Log is a
   blocking socket write costing ~2 ms, so six separate writes cost ~9 ms of
   one frame every second.  Lines are therefore formatted into one buffer and
   sent in a single fprintf. */
#if defined(GISH_INSTRUMENT)
static char perf_linebuf[4096];
static int  perf_linelen;

static void perfreport(const char *text) { TO_DEBUG_LOG("%s", text); }

/* One-off marker line, flushed immediately, so the log shows where a level
   starts and ends instead of making us guess from the counters.  In a release
   build game.h turns every call into a no-op, so this function is omitted. */
void perf_mark(const char *fmt, ...)
{
  char    buf[256];
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(buf, sizeof(buf), fmt, ap);
  va_end(ap);
  TO_DEBUG_LOG("MARK %s\n", buf);
}
#endif

/* append one perf line to the report buffer */
#define PERF_EMIT(...)                                                                                                 \
  do                                                                                                                   \
  {                                                                                                                    \
    int _n = snprintf(perf_linebuf + perf_linelen, sizeof(perf_linebuf) - (size_t)perf_linelen, __VA_ARGS__);           \
    if (_n > 0)                                                                                                        \
    {                                                                                                                  \
      perf_linelen += _n;                                                                                              \
      if (perf_linelen > (int)sizeof(perf_linebuf) - 1)                                                                \
        perf_linelen = (int)sizeof(perf_linebuf) - 1;                                                                  \
    }                                                                                                                  \
  } while (0)

/* Temporary diagnostic: measure the draw path the slow state actually uses.
   The previous probe timed one draw per glFinish() and found nothing, so this
   one queues a burst of draws and waits once at the end.  The decisive pair is
   same64 (64 draws, one texture) against dist64 (64 draws, 64 different
   textures): if only dist64 is slow, the cost is per texture switch, not per
   draw and not per texel.  dist64d repeats it with the level-light state
   (two units, stencil, additive blend).  bg12 draws the real 4x3 backdrop
   with its twelve distinct tiles and bg1 the same geometry with one tile, so
   the real background pass is compared directly with its own control.  Runs
   once per report, after the swap, so the extra work never lands in a
   measured frame. */
typedef struct
{
  int         tex;     /* first texture index, -1 = untextured */
  int         draws;   /* number of draws in the burst */
  int         texstep; /* added to the texture index after each draw */
  int         blend;
  int         stencil;
  int         dual;
  int         bg;   /* 4x3 full-screen tiles instead of one small quad */
  int         wrap; /* >0: cycle tex indices [tex, tex+wrap) instead of stepping past them */
  const char *label;
} _texprobe;

static void perf_probe_textures(void)
{
  static const GLfloat pquad[8] = {-0.045f, -0.06f, 0.045f, -0.06f, 0.045f, 0.06f, -0.045f, 0.06f};
  static const GLfloat ptex[8]  = {0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f};
  static const _texprobe probes[] = {
      {-1, 1, 0, 0, 0, 0, 0, 0, "none"},
      {470, 1, 0, 0, 0, 0, 0, 0, "470"},
      {1, 64, 0, 0, 0, 0, 0, 0, "same64"},
      {1, 64, 1, 0, 0, 0, 0, 0, "dist64"},
      {1, 64, 1, 1, 1, 1, 0, 0, "dist64d"},
      /* R23: separate per-draw state cost from per-switch cost, split the
         state (dual unit vs stencil/blend), and test other texture sets. */
      {1, 64, 0, 1, 1, 1, 0, 0, "same64d"},     /* one tile, full light-pass state */
      {660, 64, 0, 1, 1, 1, 0, 0, "same660d"},  /* one backdrop tile, same state */
      {1, 64, 1, 1, 1, 0, 0, 0, "dist64b"},     /* +blend+stencil, single unit */
      {1, 64, 1, 0, 0, 1, 0, 0, "dist64u"},     /* +dual unit only */
      {1024, 64, 1, 1, 1, 1, 0, 32, "anim64d"}, /* animation frames 1024..1055 */
      {330, 64, 1, 1, 1, 1, 0, 6, "pers64d"},   /* persistent 330..335 */
      {660, 12, 1, 0, 0, 0, 1, 0, "bg12"},
      {660, 12, 0, 0, 0, 0, 1, 0, "bg1"},
  };
  GLfloat gquad[8];
  Uint64  pfreq, pstart;
  double  pms[sizeof(probes) / sizeof(probes[0])];
  GLint   pvp[4] = {0, 0, 0, 0}, pbind = 0, pmm = 0;
  GLboolean ptex2d, pblend, palpha, pstencil, pdepth, pscissor;
  int count, i, dual, tnum, bg, gi;
  float gx, gy;
  const int nprobes = (int)(sizeof(probes) / sizeof(probes[0]));

  pfreq = SDL_GetPerformanceFrequency();

  glGetIntegerv(GL_MATRIX_MODE, &pmm);
  glGetIntegerv(GL_VIEWPORT, pvp);
  glGetIntegerv(GL_TEXTURE_BINDING_2D, &pbind);
  ptex2d   = glIsEnabled(GL_TEXTURE_2D);
  pblend   = glIsEnabled(GL_BLEND);
  palpha   = glIsEnabled(GL_ALPHA_TEST);
  pstencil = glIsEnabled(GL_STENCIL_TEST);
  pdepth   = glIsEnabled(GL_DEPTH_TEST);
  pscissor = glIsEnabled(GL_SCISSOR_TEST);

  glDisable(GL_BLEND);
  glDisable(GL_ALPHA_TEST);
  glDisable(GL_STENCIL_TEST);
  glDisable(GL_DEPTH_TEST);
  glDisable(GL_SCISSOR_TEST);
  glViewport(0, 0, 725, 544);

  glMatrixMode(GL_PROJECTION);
  glPushMatrix();
  glLoadIdentity();
  glMatrixMode(GL_MODELVIEW);
  glPushMatrix();
  glLoadIdentity();
  glMatrixMode(GL_TEXTURE);
  glPushMatrix();
  glLoadIdentity();
  glMatrixMode(GL_MODELVIEW);

  glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
  glActiveTextureARB(GL_TEXTURE0_ARB);
  glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
  glActiveTextureARB(GL_TEXTURE1_ARB);
  glDisable(GL_TEXTURE_2D);
  glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
  glActiveTextureARB(GL_TEXTURE0_ARB);

  /* the stencil probes need a known buffer: NOTEQUAL 1 passes on 0 */
  glStencilMask(~0);
  glClearStencil(0);
  glClear(GL_STENCIL_BUFFER_BIT);
  glStencilMask(0);

  for (count = 0; count < nprobes; count++)
  {
    dual = probes[count].dual;
    bg   = probes[count].bg;

    glFinish();
    pstart = SDL_GetPerformanceCounter();

    if (probes[count].blend)
    {
      glEnable(GL_BLEND);
      glBlendFunc(GL_SRC_ALPHA, dual ? GL_ONE : GL_ONE_MINUS_SRC_ALPHA);
      glColor4f(1.0f, 1.0f, 1.0f, 0.5f);
    }
    else
    {
      glDisable(GL_BLEND);
      glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    }

    if (probes[count].stencil)
    {
      glEnable(GL_STENCIL_TEST);
      glStencilMask(1);
      glStencilFunc(GL_NOTEQUAL, 1, 1);
      glStencilOp(GL_KEEP, GL_KEEP, GL_KEEP);
    }
    else
      glDisable(GL_STENCIL_TEST);

    if (dual)
    {
      glActiveTextureARB(GL_TEXTURE1_ARB);
      glEnable(GL_TEXTURE_2D);
      glBindTexture(GL_TEXTURE_2D, texture[332].glname);
      glClientActiveTexture(GL_TEXTURE1);
      glEnableClientState(GL_TEXTURE_COORD_ARRAY);
      glTexCoordPointer(2, GL_FLOAT, 0, ptex);
      glActiveTextureARB(GL_TEXTURE0_ARB);
    }

    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    glTexCoordPointer(2, GL_FLOAT, 0, ptex);

    for (i = 0; i < probes[count].draws; i++)
    {
      tnum = probes[count].tex + i * probes[count].texstep;
      if (probes[count].wrap > 0)
        tnum = probes[count].tex + (i * probes[count].texstep) % probes[count].wrap;

      if (tnum < 0)
        glDisable(GL_TEXTURE_2D);
      else
      {
        glEnable(GL_TEXTURE_2D);
        ensuretiletexture(tnum);
        glBindTexture(GL_TEXTURE_2D, texture[tnum].glname);
      }

      if (bg)
      {
        /* the real backdrop layout: four columns, three rows, full screen */
        gi = i % 12;
        gx = -1.0f + (float)(gi % 4) * 0.5f;
        gy = -1.0f + (float)(gi / 4) * (2.0f / 3.0f);
        gquad[0] = gx;
        gquad[1] = gy;
        gquad[2] = gx + 0.5f;
        gquad[3] = gy;
        gquad[4] = gx + 0.5f;
        gquad[5] = gy + 2.0f / 3.0f;
        gquad[6] = gx;
        gquad[7] = gy + 2.0f / 3.0f;
        glVertexPointer(2, GL_FLOAT, 0, gquad);
      }
      else
        glVertexPointer(2, GL_FLOAT, 0, pquad);

      glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
    }

    glDisableClientState(GL_VERTEX_ARRAY);
    glDisableClientState(GL_TEXTURE_COORD_ARRAY);

    if (dual)
    {
      glClientActiveTexture(GL_TEXTURE1);
      glDisableClientState(GL_TEXTURE_COORD_ARRAY);
      glClientActiveTexture(GL_TEXTURE0);
      glActiveTextureARB(GL_TEXTURE1_ARB);
      glDisable(GL_TEXTURE_2D);
      glActiveTextureARB(GL_TEXTURE0_ARB);
    }

    glFinish();
    pms[count] = 1000.0 * (double)(SDL_GetPerformanceCounter() - pstart) / (double)pfreq;
  }

  glDisable(GL_BLEND);
  glDisable(GL_STENCIL_TEST);
  glStencilMask(0);

  glMatrixMode(GL_PROJECTION);
  glPopMatrix();
  glMatrixMode(GL_MODELVIEW);
  glPopMatrix();
  glMatrixMode(GL_TEXTURE);
  glPopMatrix();
  glMatrixMode((GLenum)pmm);

  glViewport(pvp[0], pvp[1], pvp[2], pvp[3]);
  glBindTexture(GL_TEXTURE_2D, (GLuint)pbind);
  if (!ptex2d)
    glDisable(GL_TEXTURE_2D);
  if (pblend)
    glEnable(GL_BLEND);
  if (palpha)
    glEnable(GL_ALPHA_TEST);
  if (pstencil)
    glEnable(GL_STENCIL_TEST);
  if (pdepth)
    glEnable(GL_DEPTH_TEST);
  if (pscissor)
    glEnable(GL_SCISSOR_TEST);

  PERF_EMIT("PROBE ms none %.2f | 470 %.2f | same64 %.2f | dist64 %.2f | dist64d %.2f | same64d %.2f | same660d %.2f | "
            "dist64b %.2f | dist64u %.2f | anim64d %.2f | pers64d %.2f | bg12 %.2f | bg1 %.2f\n",
            pms[0], pms[1], pms[2], pms[3], pms[4], pms[5], pms[6], pms[7], pms[8], pms[9], pms[10], pms[11], pms[12]);
  PERF_EMIT("PROBE names bg470 %u bg660 %u tile1 %u anim1024 %u pers330 %u pers332 %u\n",
            (unsigned)texture[470].glname, (unsigned)texture[660].glname, (unsigned)texture[1].glname,
            (unsigned)texture[1024].glname, (unsigned)texture[330].glname, (unsigned)texture[332].glname);
}

/* Temporary diagnostic: the GL state the next frame inherits, the clocks the
   app is actually running at, and how much texture storage is in use.  Called
   once per report, right after the swap, so it adds nothing measurable. */
static void perf_emit_glstate(void)
{
  GLint   active = 0, matrixmode = 0, err = 0;
  GLint   bind[3] = {0, 0, 0};
  GLint   enabled[3] = {0, 0, 0};
  GLint   env0 = 0, env1 = 0;
  GLint   blendsrc = 0, blenddst = 0;
  GLint   alphafunc = 0, stencilref = 0, stencilmask = 0, stencilwrite = 0;
  GLint   viewport[4] = {0, 0, 0, 0}, scissor[4] = {0, 0, 0, 0};
  GLboolean colormask[4] = {0, 0, 0, 0};
  GLint   depthwrite = 0;
  GLfloat alpharef = 0.0f;
  int     count, texcount = 0;
  unsigned long long texbytes = 0;

  err = glGetError();
  while (glGetError() != GL_NO_ERROR)
    ;

  glGetIntegerv(GL_ACTIVE_TEXTURE, &active);
  glGetIntegerv(GL_MATRIX_MODE, &matrixmode);
  for (count = 0; count < 3; count++)
  {
    glActiveTextureARB(GL_TEXTURE0_ARB + count);
    enabled[count] = glIsEnabled(GL_TEXTURE_2D);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &bind[count]);
  }
  glActiveTextureARB(GL_TEXTURE0_ARB);
  glGetTexEnviv(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, &env0);
  glActiveTextureARB(GL_TEXTURE1_ARB);
  glGetTexEnviv(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, &env1);
  glActiveTextureARB((GLenum)active);

  glGetIntegerv(GL_BLEND_SRC, &blendsrc);
  glGetIntegerv(GL_BLEND_DST, &blenddst);
  glGetIntegerv(GL_ALPHA_TEST_FUNC, &alphafunc);
  glGetFloatv(GL_ALPHA_TEST_REF, &alpharef);
  glGetIntegerv(GL_STENCIL_REF, &stencilref);
  glGetIntegerv(GL_STENCIL_VALUE_MASK, &stencilmask);
  glGetIntegerv(GL_STENCIL_WRITEMASK, &stencilwrite);
  glGetIntegerv(GL_VIEWPORT, viewport);
  glGetIntegerv(GL_SCISSOR_BOX, scissor);
  glGetBooleanv(GL_COLOR_WRITEMASK, colormask);
  glGetIntegerv(GL_DEPTH_WRITEMASK, &depthwrite);

  for (count = 0; count < 2048; count++)
    if (texture[count].sizex > 0 && texture[count].sizey > 0)
    {
      texcount++;
      texbytes += (unsigned long long)texture[count].sizex * (unsigned long long)texture[count].sizey * 4ULL;
    }

  PERF_EMIT("STATE glerr %d act %d en %d%d%d bind %d/%d/%d env %d/%d | blend %d %d/%d alpha %d %.2f | stencil %d ref %d mask %x wr %x | depth %d wr %d | vp %d,%d,%d,%d sc %d | mm %d cm %d%d%d%d\n",
            (int)err, (int)active,
            (int)enabled[0], (int)enabled[1], (int)enabled[2],
            (int)bind[0], (int)bind[1], (int)bind[2],
            (int)env0, (int)env1,
            (int)glIsEnabled(GL_BLEND), (int)blendsrc, (int)blenddst,
            (int)glIsEnabled(GL_ALPHA_TEST), (double)alpharef,
            (int)glIsEnabled(GL_STENCIL_TEST), (int)stencilref, (unsigned)stencilmask, (unsigned)stencilwrite,
            (int)glIsEnabled(GL_DEPTH_TEST), (int)depthwrite,
            (int)viewport[0], (int)viewport[1], (int)viewport[2], (int)viewport[3],
            (int)glIsEnabled(GL_SCISSOR_TEST),
            (int)matrixmode,
            (int)colormask[0], (int)colormask[1], (int)colormask[2], (int)colormask[3]);
  PERF_EMIT("STATE2 tex %d slots %.1f MB anims %d | hud %.3f area %d,%d zoom %.2f/%.2f | alpha func %d | scissor %d,%d,%d,%d\n",
            texcount, (double)texbytes / (1024.0 * 1024.0), numofanimations,
            (double)hudfrustumscale, renderareaw, renderareah,
            (double)view.zoomx, (double)view.zoomy,
            (int)alphafunc,
            (int)scissor[0], (int)scissor[1], (int)scissor[2], (int)scissor[3]);
#if defined(__vita__)
  PERF_EMIT("CLOCK arm %d gpu %d xbar %d\n",
            scePowerGetArmClockFrequency(), scePowerGetGpuClockFrequency(), scePowerGetGpuXbarClockFrequency());
  {
    SceKernelFreeMemorySizeInfo meminfo;
    meminfo.size = sizeof(meminfo);
    if (sceKernelGetFreeMemorySize(&meminfo) == 0)
      PERF_EMIT("MEM free user %d KB cdram %d KB phycont %d KB\n", meminfo.size_user / 1024,
                meminfo.size_cdram / 1024, meminfo.size_phycont / 1024);
  }
#endif

  /* The burst probes are back on (R22): same64 vs dist64 tells whether the
     per-switch penalty that R9 measured is present in whatever state the
     session is in right now, independently of which passes the level uses.
     Runs once per report, after the swap, so it never lands in a timed frame;
     its cost shows up in the SCENE "report" figure. */
  perf_probe_textures();
}

#else /* !GISH_INSTRUMENT */

/* Release build: every instrumentation call site stays in the source but
   compiles to nothing, so physics.c/render.c need no #ifdefs of their own. */
#define PERF_SIM(i)    do { } while (0)
#define PERF_SEC(i)    do { } while (0)
#define PERF_EMIT(...) do { } while (0)

#endif /* GISH_INSTRUMENT */

/* Set when the in-game menu closes: player 1's inputs stay swallowed until
   the confirm button is released, so the press that dismissed the menu
   (usually also Jump) cannot leak straight into gameplay.  Cleared in
   getinputs(). */
static int swallowp1input;

void gameloop(void)
{
  int count, count2;
  int wasingamemenu;
  int savedkeepaspect;
  unsigned int simtimer;
  int simcount;
  int frametimer;
  /* Frame interpolation (frameinterpolation): viewposprev is where the camera
     was before the last simulation step, viewposdraw the stepped position the
     renderer works from, cameraalpha how far this frame is between them. */
  float viewposprev[2] = {0.0f, 0.0f};
  float viewposdraw[2] = {0.0f, 0.0f};
  float cameraalpha     = 1.0f;
  // float vec[3];
  // char filename[13]="text000.tga";
  int scorenum;
  // unsigned int x;

  game.godparticle = -1;

  game.oldschool = 0;
  if (game.levelnum == 64)
    game.oldschool = 1;
  if (game.levelnum == 65)
  {
    game.oldschool      = 2;
    game.oldschoolsound = -200;
  }
  if (game.levelnum == 66)
    game.oldschool = 3;

  /* Warp-zone levels (64/65/66) are authored for the 4:3 playfield only, so
     expand mode (keepaspect=2) has nothing to show outside it: force the 4:3
     layout for the level, exactly like Versus matches (vsmode.c), and restore
     the player's setting on exit so the menus come back in expand mode.
     keepaspect 0 (stretched) is left alone. */
  savedkeepaspect = config.keepaspect;
  if ((game.oldschool == 1 || game.oldschool == 2 || game.oldschool == 3) && config.keepaspect == 2)
  {
    config.keepaspect = 1;
    setupviewport();
  }

  srand(time(NULL));

  setuplevel();
  setupgame();

  /* Retro warp levels 64/65 sample every texture with GL_NEAREST.  These two
     levels show much more of the world at once than the normal ones, so the
     GL_LINEAR/mipmapped sampling blurs the pixel art; nearest keeps the
     texels sharp.  Textures uploaded later in the level pick the flag up in
     setuptexture(); the ones already on the GPU are switched here.  This runs
     once per level, never per frame. */
  nearestfiltering = (game.oldschool == 1 || game.oldschool == 2);
  if (nearestfiltering)
    settexturefiltering(1);

  simtimer = SDL_GetTicks();

  game.exit = GAMEEXIT_NONE;

  scorenum = -1;

  resetmenuitems();

  view.zoom = z_zoom;
  if (game.oldschool == 1)
    view.zoom = 10.0f;
  if (game.oldschool == 2)
    view.zoom = 16.0f;
  if (game.oldschool == 3)
    view.zoom = 26.0f;

  if (level.gametype == GAMETYPE_2COLLECTION)
    view.zoom = 24.0f;
  if (level.gametype == GAMETYPE_2RACING)
    view.zoom = 24.0f;
  if (level.gametype == GAMETYPE_4FOOTBALL || level.gametype == GAMETYPE_4SUMO)
    view.zoom = 14.0f;

#if defined(GISH_INSTRUMENT)
  /* PERF INSTRUMENTATION */
  static Uint64 perf_freq = 0, perf_prev = 0, perf_window = 0;
  static Uint64 perf_render = 0, perf_sim = 0, perf_sim_max = 0, perf_frame_max = 0;
  static Uint64 perf_sec[12], perf_sec_max[12], perf_tick = 0;
  /* GPU-side timing: on a few frames per report each pass ends with glFinish(),
     so the interval is "everything that pass asked the GPU to do", not just the
     driver call time.  This is the only way to see work that the CPU queues and
     never waits for. */
  static Uint64 perf_sec_gpu[12], perf_sec_gpu_max[12];
  static int    perf_gpu_frames = 0, perf_sync_frames = 0, perf_sync_active = 0;
  /* per-sub-pass split of renderlevelback(), accumulated over the synced frames */
  static Uint64 perf_lvlb_gpu[10];
  static int    perf_lvlb_gputiles[10], perf_lvlb_gpudraws[10], perf_lvlb_gpubinds[10];
  static int perf_frames = 0, perf_steps = 0, perf_catchup = 0;
  static int perf_maxleveltiles, perf_maxleveldraws, perf_maxlevelflush;
  static int perf_maxrenders, perf_maxlights;
  static Uint32 perf_tick0 = 0;
  if (perf_freq == 0)
  {
    perf_freq  = SDL_GetPerformanceFrequency();
    perf_tick0 = SDL_GetTicks();
  }
/* slots: 0=clear/bg 1=light 2=setupobj 3=shadow 4=lvlbak 5=part 6=obj 7=part2 8=lvl 9=lvlfore 10=rest 11=pixelation */
#define PERF_SEC(i)                                                                                                    \
  do                                                                                                                   \
  {                                                                                                                    \
    Uint64 _pn, _pd;                                                                                                   \
    if (perf_sync_active)                                                                                              \
      glFinish();                                                                                                      \
    _pn = SDL_GetPerformanceCounter();                                                                                 \
    _pd = _pn - perf_tick;                                                                                             \
    perf_sec[i] += _pd;                                                                                                \
    if (_pd > perf_sec_max[i])                                                                                         \
      perf_sec_max[i] = _pd;                                                                                           \
    if (perf_sync_active)                                                                                              \
    {                                                                                                                  \
      perf_sec_gpu[i] += _pd;                                                                                          \
      if (_pd > perf_sec_gpu_max[i])                                                                                   \
        perf_sec_gpu_max[i] = _pd;                                                                                     \
    }                                                                                                                  \
    perf_tick = _pn;                                                                                                   \
  } while (0)
#endif

  while ((game.exit < GAMEEXIT_EXITGAME || game.exitdelay > 0) && !windowinfo.shutdown)
  {
#if defined(GISH_INSTRUMENT)
    Uint64 perf_now, perf_t_sim0, perf_t_sim1;
#endif
    frametimer = SDL_GetTicks();
#if defined(GISH_INSTRUMENT)
    perf_now   = SDL_GetPerformanceCounter();
    perf_tick  = perf_now;

    /* a synced frame waits for the GPU at every pass boundary */
    perf_sync_active = (perf_sync_frames > 0);
    if (perf_sync_active)
    {
      perf_sync_frames--;
      perf_gpu_frames++;
    }

    /* level pass counters are filled by render.c during this frame */
    perf_leveltiles = 0;
    perf_leveldraws = 0;
    perf_levelbinds = 0;
    perf_levelflush = 0;
    /* object-pass counters are filled by renderobjects() during this frame */
    perf_obj_binds    = 0;
    perf_obj_switches = 0;
    perf_obj_objs     = 0;
    perf_obj_type1objs  = 0;
    perf_obj_basedraws  = 0;
    perf_obj_type1draws = 0;
    perf_obj_lightbody  = 0;
    perf_obj_lightedge  = 0;
    {
      int _i;
      for (_i = 0; _i < 10; _i++)
      {
        perf_lvlb_ticks[_i] = 0;
        perf_lvlb_tiles[_i] = 0;
        perf_lvlb_draws[_i] = 0;
        perf_lvlb_binds[_i] = 0;
        perf_obj_sec_ticks[_i] = 0;
      }
    }
    /* specular counters accumulate over the whole report window; only the
       per-frame total is zeroed here, so the peak stays per-frame */
    perf_spec_frame_ticks = 0;
#endif

    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glStencilMask(~0);
    glClearStencil(0);
    glClear(GL_COLOR_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_FALSE);
    glStencilMask(0);

    setuptextdisplay();
#if defined(GLES)
    glColor4f(level.ambient[3][0], level.ambient[3][1], level.ambient[3][2], 1.0f);
#else
    glColor3fv(level.ambient[3]);
#endif
    if (level.background[0] != 0)
      displaylevelbackground(660, level.background);
    PERF_SEC(0);

    if (game.over != 0 && level.gametype < GAMETYPE_2FOOTBALL)
      if (game.exit == GAMEEXIT_NONE)
      {
        if (game.over >= 3 && game.over <= 5)
        {
          game.exit      = GAMEXIT_WARPZONE;
          game.exitdelay = 100;
        }
        if (game.over == 2)
        {
          game.exit      = GAMEEXIT_WON;
          game.exitdelay = 100;
        }
        if (game.over == 1)
        {
          game.exit      = GAMEEXIT_DIED;
          game.exitdelay = 100;
          if (game.levelnum == 65)
            game.exitdelay = 200;
        }
      }

    numofmenuitems = 0;
    if (game.exit == GAMEEXIT_NONE)
    {
      createmenuitem("", 0, 0, 16, 1.0f, 1.0f, 1.0f, 1.0f);
      setmenuitem(MO_HOTKEY, SCAN_ESC);
      setmenuitem(MO_PADBUTTON, VBTN_START);
      setmenuitem(MO_NOSEL);
      setmenuitem(MO_SET, &game.exit, GAMEEXIT_INGAMEMENU);
    }
    if (game.exit == GAMEEXIT_INGAMEMENU)
    {
      count = 240;

      if (game.over == 0)
      {
        createmenuitem(TXT_RETURN_TO_GAME, (320 | TEXT_CENTER), count, 16, 1.0f, 1.0f, 1.0f, 1.0f);
        setmenuitem(MO_HOTKEY, SCAN_ESC);
        setmenuitem(MO_SET, &game.exit, GAMEEXIT_NONE);
      }
      else
        createmenuitemempty();
      count += 16;

      if (game.levelnum < 64)
      {
        if (level.gametype == GAMETYPE_CAMPAIGN && (game.levelnum > 0 || mappack.active) && !game.playreplay)
          createmenuitem(TXT_RESETLEVEL_MINUSONE, (320 | TEXT_CENTER), count, 16, 1.0f, 1.0f, 1.0f, 1.0f);
        else
          createmenuitem(TXT_RESETLEVEL, (320 | TEXT_CENTER), count, 16, 1.0f, 1.0f, 1.0f, 1.0f);
        setmenuitem(MO_HOTKEY, SCAN_R);
        if (level.gametype == GAMETYPE_CAMPAIGN)
          setmenuitem(MO_SET, &game.exit, GAMEEXIT_DIED);
        count += 16;
      }
      else
        createmenuitemempty();

      if (game.over == 0 && game.levelnum < 64 && level.gametype == GAMETYPE_CAMPAIGN && game.levelnum > 0
          && !game.playreplay)
        createmenuitem(TXT_EXITGAME_MINUSONE, (320 | TEXT_CENTER), count, 16, 1.0f, 1.0f, 1.0f, 1.0f);
      else
        createmenuitem(TXT_EXITGAME, (320 | TEXT_CENTER), count, 16, 1.0f, 1.0f, 1.0f, 1.0f);
      setmenuitem(MO_HOTKEY, SCAN_E);
      setmenuitem(MO_SET, &game.exit, GAMEEXIT_EXITGAME);
      count += 16;
    }
    if (game.exit == GAMEEXIT_DIED)
    {
      if (game.time > 0)
      {
        createmenuitem("       ", (320 | TEXT_CENTER), (240 | TEXT_CENTER), 20, 1.0f, 1.0f, 1.0f, 1.0f);
        setmenuitem(MO_SET, &game.exitdelay, 0);
      }
      else
      {
        createmenuitem(TXT_TIMEUP, (320 | TEXT_CENTER), (240 | TEXT_CENTER), 20, 1.0f, 1.0f, 1.0f, 1.0f);
        setmenuitem(MO_SET, &game.exitdelay, 0);
      }
    }
    if (game.exit == GAMEEXIT_WON)
    {
      createmenuitem(TXT_COMPLETE, 524 | TEXT_CENTER, 266, 20, 1.0f, 1.0f, 1.0f, 1.0f);
      setmenuitem(MO_IMAGE, 462);
      setmenuitem(MO_RESIZE, (320 | TEXT_CENTER), (240 | TEXT_CENTER), 256, 128);
      setmenuitem(MO_SET, &game.exitdelay, 0);
    }
    if (game.exit == GAMEXIT_WARPZONE)
    {
      if (game.levelnum != 34)
      {
        createmenuitem(TXT_WARPZONE, (320 | TEXT_CENTER), (240 | TEXT_CENTER), 24, 1.0f, 1.0f, 1.0f, 1.0f);
        setmenuitem(MO_SET, &game.exitdelay, 0);
      }
      else
      {
        // createmenuitem("OOPS!",(320|TEXT_CENTER),(240|TEXT_CENTER),24,1.0f,1.0f,1.0f,1.0f);
        // setmenuitem(MO_SET,&game.exitdelay,0);
        createmenuitem(TXT_OOPS, (320 | TEXT_CENTER), (240 | TEXT_CENTER), 24, 1.0f, 1.0f, 1.0f, 1.0f);
        setmenuitem(MO_IMAGE, 465);
        setmenuitem(MO_RESIZE, (320 | TEXT_CENTER), (240 | TEXT_CENTER), 256, 128);
        setmenuitem(MO_SET, &game.exitdelay, 0);
      }
    }

    checksystemmessages();
    checkkeyboard();
    checkmouse();
    checkjoystick();
    wasingamemenu = (game.exit == GAMEEXIT_INGAMEMENU);
    checkmenuitems();

    if (game.exit == GAMEEXIT_INGAMEMENU)
      if (level.gametype != GAMETYPE_CAMPAIGN)
        if (menuitem[1].active)
        {
          setuplevel();
          setupgame();

          game.exit          = GAMEEXIT_NONE;
          menuitem[1].active = 0;
        }

    /* Start dismisses the menu directly, without activating Return To Game:
       routing it through the item made Return flash bright for a frame. */
    if (wasingamemenu && game.exit == GAMEEXIT_INGAMEMENU && control[0].joysticknum != -1
        && padpressed(control[0].joysticknum, VBTN_START))
        game.exit = GAMEEXIT_NONE;

    if (wasingamemenu && game.exit == GAMEEXIT_NONE)
      swallowp1input = 1;

    if (game.dialog > 0)
    {
      if (game.levelnum != 68 || (game.dialog != 13 && game.dialog != 14))
      {
        if (game.dialogdelay > 0)
          game.dialogdelay--;

        count2 = 0;
        if (game.dialogdelay == 0)
          count2 = 1;
        for (count = 4; count < KEYALIAS_LENGTH; count++)
          if (keyboard[control[0].key[count]] && !prevkeyboard[control[0].key[count]])
            count2 = 1;
        if (control[0].joysticknum != -1)
          for (count = 4; count < 8; count++)
            if (control[0].button[count] != -1)
              if (joystick[control[0].joysticknum].button[control[0].button[count]]
                  && !prevjoystick[control[0].joysticknum].button[control[0].button[count]])
                count2 = 1;

        if (count2 == 1)
        {
          game.dialog--;
          game.dialogdelay = 1000;

          if (game.levelnum == 68)
            if (game.dialog == 4)
            {
              game.numoflives = 99;
              game.exit       = GAMEEXIT_WON;
              game.exitdelay  = 0;
            }
        }
      }
      else
      {
        count2 = 0;
        if (keyboard[control[0].key[KEYALIAS_DOWN]] && !prevkeyboard[control[0].key[KEYALIAS_DOWN]])
          count2 = 1;
        if (keyboard[control[0].key[KEYALIAS_UP]] && !prevkeyboard[control[0].key[KEYALIAS_UP]])
          count2 = 1;
        if (control[0].joysticknum != -1)
        {
          if (joystick[control[0].joysticknum].axis[1] >= 0.5f && prevjoystick[control[0].joysticknum].axis[1] < 0.5f)
            count2 = 1;
          if (joystick[control[0].joysticknum].axis[1] <= -0.5f && prevjoystick[control[0].joysticknum].axis[1] > -0.5f)
            count2 = 1;
        }
        if (count2 == 1)
        {
          if (game.dialog == 14)
            game.dialog = 13;
          else
            game.dialog = 14;
        }

        count2 = 0;
        for (count = 4; count < KEYALIAS_LENGTH; count++)
          if (keyboard[control[0].key[count]] && !prevkeyboard[control[0].key[count]])
            count2 = 1;
        if (control[0].joysticknum != -1)
          for (count = 4; count < 8; count++)
            if (control[0].button[count] != -1)
              if (joystick[control[0].joysticknum].button[control[0].button[count]]
                  && !prevjoystick[control[0].joysticknum].button[control[0].button[count]])
                count2 = 1;

        if (count2 == 1)
        {
          if (game.dialog == 14)
            game.dialog = 12;
          else
            game.dialog = 1;
        }
      }
    }
    checkmusic();

    if (game.levelnum >= 1 && game.levelnum <= 7)
      game.songnum = 0;
    if (game.levelnum >= 8 && game.levelnum <= 14)
      game.songnum = 1;
    if (game.levelnum >= 15 && game.levelnum <= 21)
      game.songnum = 2;
    if (game.levelnum >= 22 && game.levelnum <= 28)
      game.songnum = 3;
    if (game.levelnum >= 29 && game.levelnum <= 32)
      game.songnum = 4;
    if (game.bosslevel)
      game.songnum = 5;
    if (game.levelnum == 64)
      game.songnum = 6;
    if (game.levelnum == 67)
      game.songnum = 2;

    if (game.levelnum == 0)
    {
      if (game.songnum == -1)
        game.songnum = rand() % 5;
    }
    if (level.gametype == GAMETYPE_2SUMO)
      game.songnum = 7;
    /*
    if (level.gametype==GAMETYPE_2FOOTBALL)
      game.songnum=4;
    if (level.gametype==GAMETYPE_2SUMO)
      game.songnum=5;
    if (level.gametype==GAMETYPE_2GREED)
      game.songnum=4;
    */
    if (game.levelnum == 0)
      if (keyboard[SCAN_F5] && !prevkeyboard[SCAN_F5])
      {
        setuplevel();
        setupgame();
      }
#ifndef ANDROID_NDK
    if (keyboard[SCAN_P] && !prevkeyboard[SCAN_P] && game.exit == GAMEEXIT_NONE)
      game.pause ^= 1;
#else
    if (keyboard[SCAN_A] && !prevkeyboard[SCAN_A] && game.exit == GAMEEXIT_NONE)
      game.pause = 0;
#endif
    // if (keyboard[SCAN_R] && !prevkeyboard[SCAN_R])
    //  movie.record^=1;

    if (keyboard[SCAN_F] && !prevkeyboard[SCAN_F] && game.exit == GAMEEXIT_NONE)
      fps_enabled ^= 1;
    if (keyboard[SCAN_M] && !prevkeyboard[SCAN_M] && game.exit == GAMEEXIT_NONE)
      shadow_enabled ^= 1;

    if (keyboard[SCAN_9] || keyboard[SCAN_MINUS] || keyboard[SCAN_NUMMINUS])
      view.zoom *= 1.01f;
    if (view.zoom > 50.0f)
      view.zoom = 50.0f;
    if (keyboard[SCAN_0] || keyboard[SCAN_EQUALS] || keyboard[SCAN_NUMPLUS])
      view.zoom /= 1.01f;
    if (view.zoom < 4.0f)
      view.zoom = 4.0f;

    view.zoomy = view.zoom * 0.80f + 0.5f;
    // view.zoomy=view.zoom*0.5625f+0.5f;

    if (config.keepaspect == 2)
    {
      /* Expand mode: widen the world box to the render-area aspect, so one
         world unit stays the same number of pixels horizontally and
         vertically.  The vertical extent does not change - the extra width is
         the whole point.  view.zoomx follows, so the tile and light loops and
         the object culling in prerender.c cover the wider view. */
      float halfwidth = view.zoom * 0.75f * (float)renderareaw / (float)renderareah;

      view.zoomx = halfwidth + 0.5f;
      setuporthoviewport(0, 0, 640, 480, halfwidth, view.zoom * 0.75f, 20.0f);
    }
    else
    {
      view.zoomx = view.zoom + 0.5f;
      setuporthoviewport(0, 0, 640, 480, view.zoom, view.zoom * 0.75f, 20.0f);
    }
    // setuporthoviewport(0,0,640,480,view.zoom,view.zoom*0.5625f,20.0f);
    /* ---- simulation ------------------------------------------------------
       Runs before the render so the frame below draws the state this step just
       produced; the renderer then blends the camera between the previous and
       the current step (frameinterpolation). */
#if defined(GISH_INSTRUMENT)
    perf_t_sim0 = SDL_GetPerformanceCounter();
#endif
    simcount      = 0;
    game.simspeed = 20;
    if (game.turbomode)
      game.simspeed = 15;

    /* Optional frame limiter (config.txt: fpslimiter=1).  Waits until the next
       simulation tick is due before rendering, so the frame rate matches the
       sim rate (50 fps at the default 20 ms step) and every drawn frame is a
       fresh state.  Skipped in turbo mode: there the sim asks for 66.7 fps,
       which is already above the 60 Hz display, so a wait would only make the
       sim fall behind and the accumulator start running double steps. */
    if (config.fpslimiter && !game.turbomode)
      while (SDL_GetTicks() - simtimer <= game.simspeed)
        SDL_Delay(1);

    while (SDL_GetTicks() - simtimer > game.simspeed && simcount < 3)
    {
      simcount++;
      count    = SDL_GetTicks() - simtimer - game.simspeed;
      simtimer = SDL_GetTicks() - count;
      if (simcount == 3)
        simtimer = SDL_GetTicks();

      if (game.exitdelay > 0)
        if (!game.editing)
          game.exitdelay--;
      if (keyboard[SCAN_ESC])
        game.exitdelay = 0;

      if (game.exit == GAMEEXIT_NONE && !game.pause && game.dialog == 0 && !game.over)
      {
        getinputs();

        if (!game.playreplay)
          saveinputs();
        else
          loadinputs();

#if defined(GISH_INSTRUMENT)
        perf_simtick = SDL_GetPerformanceCounter();
#endif
        if (game.startdelay == 0)
          simulation();
        /* gamelogic() is what moves the camera: remember where it was. */
        viewposprev[0] = view.position[0];
        viewposprev[1] = view.position[1];
        gamelogic();
        PERF_SIM(PERFSIM_LOGIC);
      }
    }
#if defined(GISH_INSTRUMENT)
    perf_t_sim1 = SDL_GetPerformanceCounter();
    {
      Uint64 dt = perf_t_sim1 - perf_t_sim0;
      if (perf_prev != 0)
        perf_sim += dt;
      if (dt > perf_sim_max)
        perf_sim_max = dt;
      perf_steps  += simcount;
      if (simcount >= 3)
        perf_catchup++;
    }
#endif

    /* How far this frame is into the next simulation step, 0..1.  simtimer is
       the accumulator anchor, so (now - simtimer) is the leftover the loop
       above did not consume.  With the frame limiter on, the step and the frame
       already happen together, so there is nothing to blend.

       Nothing may blend while the simulation is held.  The stepped positions
       and the prev ones then both belong to the last step that ran, while the
       accumulator keeps wrapping every step period, so the blend would slide
       the camera and every object back and forth between those two positions -
       a paused scene would jitter.  Pause, the in-game menu, the death and
       level-complete fades (game.over/exit), the tutorial dialogs and the
       "get ready" start delay all stop the step, so they draw at the stepped
       position instead. */
    cameraalpha = 1.0f;
    if (config.frameinterpolation && !config.fpslimiter && game.simspeed != 0
        && game.exit == GAMEEXIT_NONE && !game.pause && game.dialog == 0
        && !game.over && game.startdelay == 0)
    {
      unsigned int elapsed = SDL_GetTicks() - simtimer;

      if (elapsed > game.simspeed)
        elapsed = game.simspeed;
      cameraalpha = (float)elapsed / (float)game.simspeed;
    }
    {
      float dx = view.position[0] - viewposprev[0];
      float dy = view.position[1] - viewposprev[1];

      /* Further than a few steps apart is a teleport (level change, warp zone,
         respawn), not motion: draw the new position straight away. */
      if (dx * dx + dy * dy > 16.0f)
        cameraalpha = 1.0f;
    }

    /* Blend the world for this frame.  prevposition is where each thing was
       before the last simulation step, its position where it is now, and
       cameraalpha how far this frame is between the two.  The stepped values
       are saved and put back after the last world draw, so the simulation and
       the game logic never see the blend. */
    viewposdraw[0] = view.position[0];
    viewposdraw[1] = view.position[1];
    if (cameraalpha < 1.0f)
    {
      float k = 1.0f - cameraalpha;

      view.position[0] = viewposdraw[0] - (viewposdraw[0] - viewposprev[0]) * k;
      view.position[1] = viewposdraw[1] - (viewposdraw[1] - viewposprev[1]) * k;

      for (count = 0; count < numofparticles; count++)
      {
        float dx = particle[count].position[0] - particle[count].prevposition[0];
        float dy = particle[count].position[1] - particle[count].prevposition[1];
        float dz = particle[count].position[2] - particle[count].prevposition[2];

        particlepossave[count][0] = particle[count].position[0];
        particlepossave[count][1] = particle[count].position[1];
        particlepossave[count][2] = particle[count].position[2];
        /* A jump this large is not motion (respawn, teleport): draw it as is. */
        if (dx * dx + dy * dy < 64.0f)
        {
          particle[count].position[0] -= dx * k;
          particle[count].position[1] -= dy * k;
          particle[count].position[2] -= dz * k;
        }
      }

      for (count = 0; count < numofobjects; count++)
      {
        float dx = object[count].position[0] - object[count].prevposition[0];
        float dy = object[count].position[1] - object[count].prevposition[1];
        float dz = object[count].position[2] - object[count].prevposition[2];

        objectpossave[count][0] = object[count].position[0];
        objectpossave[count][1] = object[count].position[1];
        objectpossave[count][2] = object[count].position[2];
        if (dx * dx + dy * dy < 16.0f)
        {
          object[count].position[0] -= dx * k;
          object[count].position[1] -= dy * k;
          object[count].position[2] -= dz * k;
        }
      }
    }

    setupviewpoint(view.position, view.orientation);

    /* Retro pixelation (config.txt: warpzonepixelation=, on by default).  When
       it is on, the level is drawn into a 256x256 (level 64) or 128x128 (level
       65) corner of the framebuffer, read back into a texture and drawn back
       magnified - see the copy and the quad below.  When it is off, the
       viewport set by setuporthoviewport() above is left alone, so the level
       renders full-screen at native resolution and the expensive read-back in
       glCopyTexImage2D never happens.

       The low-resolution render area is placed at the bottom-left corner of the
       render area, not of the framebuffer: the magnified quad below only covers
       the render area, so anything drawn outside it (the 4:3 side bars in
       keepaspect=1) would be left on screen as a stray patch. */
    if (config.warpzonepixelation)
    {
      if (game.oldschool == 1) // || game.oldschool==3)
        glViewport(renderareax, renderareay, 256, 256);
      if (game.oldschool == 2)
        glViewport(renderareax, renderareay, 128, 128);
    }

    soundsimulation(view.position, view.orientation);

    if (lighting_enabled)
    {
      setupframelighting();
    }
    else
    {
      /* Lighting off: drop the last lit frame's light list before anything
         reads it.  setupframelighting() is the only place that refills it, so
         without this a switch to Off between levels (Options menu) left the
         previous level's lights in place and the level light passes and
         rendershadows() kept drawing them.  A fresh process starts with this
         list zeroed, which is why Off only worked after a relaunch. */
      frame.numoflights = 0;

      if (fix_boss_logic_when_lights_off)
      { // cave6.lvl boss
        setupframelighting_fix_cave6_boss();
      }
    }
    PERF_SEC(1);

    setuprenderobjects();
    PERF_SEC(2);

    if (shadow_enabled)
      rendershadows();
    PERF_SEC(3);

    renderlevelback();
    PERF_SEC(4);

    renderparticles();
    PERF_SEC(5);

    // if (!keyboard[SCAN_B])
    renderobjects();
    PERF_SEC(6);

    renderparticles2();
    PERF_SEC(7);

    renderlevel();
    PERF_SEC(8);
    renderlevelfore();
    PERF_SEC(9);

    /* Retro pixelation read-back, only with warpzonepixelation=1.  This single
       glCopyTexImage2D dominates these two levels: the Vita driver reads the
       framebuffer back in software, so the frame costs tens of milliseconds.
       With the option off the level has already been rendered full-screen
       above, so there is nothing to read back or magnify.  The source rectangle
       is the same corner of the render area the viewport above used. */
    if (config.warpzonepixelation)
    {
      if (game.oldschool == 1) // || game.oldschool==3)
      {
        glBindTexture(GL_TEXTURE_2D, texture[334].glname);
        glCopyTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, renderareax, renderareay, 256, 256, 0);
      }
      if (game.oldschool == 2)
      {
        glBindTexture(GL_TEXTURE_2D, texture[333].glname);
        glCopyTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, renderareax, renderareay, 128, 128, 0);
      }

      if (game.oldschool == 1 || game.oldschool == 2) // || game.oldschool==3)
      {
        setuptextdisplay();

        /* The magnified quad is eye-space at z = -1 too, so in expand mode the
           widened HUD frustum would leave it at 75.5% of the width.  Scale it
           back out, exactly like the full-screen fades below.  The next
           setuptextdisplay() (after the retro block) resets the modelview. */
        glMatrixMode(GL_MODELVIEW);
        glScalef(hudfrustumscale, 1.0f, 1.0f);

        if (game.oldschool == 1) // || game.oldschool==3)
          glBindTexture(GL_TEXTURE_2D, texture[334].glname);
        if (game.oldschool == 2)
          glBindTexture(GL_TEXTURE_2D, texture[333].glname);

#if defined(GLES)
        glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
        glEnableClientState(GL_VERTEX_ARRAY);
        glEnableClientState(GL_TEXTURE_COORD_ARRAY);
        GLfloat quad[] = {-1.0f, 0.75f, -1.0f, 1.0f, 0.75f, -1.0f, 1.0f, -0.75f, -1.0f, -1.0f, -0.75f, -1.0f};
        GLfloat tx[]   = {0, 1, 1, 1, 1, 0, 0, 0};
        glVertexPointer(3, GL_FLOAT, 0, quad);
        glTexCoordPointer(2, GL_FLOAT, 0, tx);
        glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
        glDisableClientState(GL_TEXTURE_COORD_ARRAY);
        glDisableClientState(GL_VERTEX_ARRAY);
#else
        glBegin(GL_QUADS);

        glColor4f(1.0f, 1.0f, 1.0f, 1.0f);

        glTexCoord2f(0.0f, 1.0f);
        glVertex3f(-1.0f, 0.75f, -1.0f);

        glTexCoord2f(1.0f, 1.0f);
        glVertex3f(1.0f, 0.75f, -1.0f);

        glTexCoord2f(1.0f, 0.0f);
        glVertex3f(1.0f, -0.75f, -1.0f);

        glTexCoord2f(0.0f, 0.0f);
        glVertex3f(-1.0f, -0.75f, -1.0f);

        glEnd();
#endif
      }
    }
    /* the retro levels render into a 256x256 / 128x128 texture and blit it
       back fullscreen: its own section, it used to disappear inside "rest" */
    PERF_SEC(11);

    setuptextdisplay();

    if (fps_enabled)
    {
      fps_mean += fps;
      fps_renew--;
      if (fps_renew <= 0)
      {
        fps_cache = (float)fps_mean / 20.0;
        fps_renew = 20;
        fps_mean  = 0;
      }
      drawtext("/i", 40, 64, 16, 1.0f, 1.0f, 0.0f, 1.0f, fps_cache);
    }

    if (game.exit == GAMEEXIT_WON || game.exit == GAMEXIT_WARPZONE)
    {
      glDisable(GL_TEXTURE_2D);

      /* These quads are eye-space at z = -1, so the widened expand-mode HUD
         frustum would leave them at 75.5% of the screen width: scale the
         modelview back out.  hudfrustumscale is 1.0 outside expand mode. */
      glMatrixMode(GL_MODELVIEW);
      glScalef(hudfrustumscale, 1.0f, 1.0f);

#if !defined(GLES)
      glBegin(GL_QUADS);
#endif
      glColor4f(0.0f, 0.0f, 0.0f, (float)(100 - game.exitdelay) * 0.01f);
#if defined(GLES)
      glEnableClientState(GL_VERTEX_ARRAY);
      GLfloat quad[] = {-1.0f, 0.75f, -1.0f, 1.0f, 0.75f, -1.0f, 1.0f, -0.75f, -1.0f, -1.0f, -0.75f, -1.0f};
      glVertexPointer(3, GL_FLOAT, 0, quad);
      glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
      glDisableClientState(GL_VERTEX_ARRAY);
#else
      glVertex3f(-1.0f, 0.75f, -1.0f);
      glVertex3f(1.0f, 0.75f, -1.0f);
      glVertex3f(1.0f, -0.75f, -1.0f);
      glVertex3f(-1.0f, -0.75f, -1.0f);

      glEnd();
#endif
      glMatrixMode(GL_MODELVIEW);
      glLoadIdentity();
      glMatrixMode(GL_TEXTURE);
      glEnable(GL_TEXTURE_2D);
    }
    if (game.exit == GAMEEXIT_DIED)
    {
      glDisable(GL_TEXTURE_2D);

      glMatrixMode(GL_MODELVIEW);
      glScalef(hudfrustumscale, 1.0f, 1.0f);

#if !defined(GLES)
      glBegin(GL_QUADS);
#endif
      if (game.exitdelay > 50)
        glColor4f(0.5f, 0.0f, 0.0f, (float)(100 - game.exitdelay) * 0.01f);
      else
        glColor4f(1.0f - (float)(100 - game.exitdelay) * 0.01f, 0.0f, 0.0f, (float)(100 - game.exitdelay) * 0.01f);
#if defined(GLES)
      glEnableClientState(GL_VERTEX_ARRAY);
      GLfloat quad[] = {-1.0f, 0.75f, -1.0f, 1.0f, 0.75f, -1.0f, 1.0f, -0.75f, -1.0f, -1.0f, -0.75f, -1.0f};
      glVertexPointer(3, GL_FLOAT, 0, quad);
      glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
      glDisableClientState(GL_VERTEX_ARRAY);
#else
      glVertex3f(-1.0f, 0.75f, -1.0f);
      glVertex3f(1.0f, 0.75f, -1.0f);
      glVertex3f(1.0f, -0.75f, -1.0f);
      glVertex3f(-1.0f, -0.75f, -1.0f);

      glEnd();
#endif
      glMatrixMode(GL_MODELVIEW);
      glLoadIdentity();
      glMatrixMode(GL_TEXTURE);
      glEnable(GL_TEXTURE_2D);
    }

    if (game.oldschool == 0 && !game.bosslevel && level.gametype != GAMETYPE_2COLLECTION)
      rendersprites();

    /* The last draw that uses world positions is done: put the true stepped
       values back.  The simulation, the game logic and the next frame's step
       must all work from these, never from the blend. */
    if (cameraalpha < 1.0f)
    {
      for (count = 0; count < numofparticles; count++)
      {
        particle[count].position[0] = particlepossave[count][0];
        particle[count].position[1] = particlepossave[count][1];
        particle[count].position[2] = particlepossave[count][2];
      }
      for (count = 0; count < numofobjects; count++)
      {
        object[count].position[0] = objectpossave[count][0];
        object[count].position[1] = objectpossave[count][1];
        object[count].position[2] = objectpossave[count][2];
      }
      view.position[0] = viewposdraw[0];
      view.position[1] = viewposdraw[1];
    }

    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);

    if (!disable_frame)
    {
      if (config.keepaspect == 2)
      {
        /* 16:9 border, composed from the original 640x480 border.tga at draw
           time -- there is no second border texture.  The frame is the first
           553 columns followed by the last 295 (source 345..639), so those two
           source ranges overlap by 208 columns and that band is drawn twice,
           which widens the frame without resampling it.

           The expand viewport is 847.45 design units wide (960px at 1.1328
           px/unit), so the 848-unit composition is 0.55 units wider than the
           screen and 0.28 units are clipped at each edge.  That overlap is
           deliberate: a composition narrower than the viewport leaves the
           clear colour showing as a hairline crack along the bezel.

           The run is centred on its own middle (848/2 = 424) by shifting it
           left 104 units.  drawbackgroundsub() masks negative x with 0xFFFF,
           so the shift is done with the modelview instead of negative
           coordinates.

           Drawn as 5 pieces per row (split at the 256-texel tile boundaries):
           dst 0..255, 256..511, 512..552 from the first range, then
           553..719, 720..847 from the second.  No two quads overlap, so the
           semi-transparent rim shadow is blended exactly once. */
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
        glTranslatef(-104.0f / 320.0f, 0.0f, 0.0f);

        /* top row: source y 0..255, texture v 0..1 */
        drawbackgroundsub(640, 0, 0, 256, 256, 0.0f, 0.0f, 1.0f, 1.0f, 640, 480);
        drawbackgroundsub(641, 256, 0, 256, 256, 0.0f, 0.0f, 1.0f, 1.0f, 640, 480);
        drawbackgroundsub(642, 512, 0, 41, 256, 0.0f, 0.0f, 41.0f / 256.0f, 1.0f, 640, 480);
        drawbackgroundsub(641, 553, 0, 167, 256, 89.0f / 256.0f, 0.0f, 1.0f, 1.0f, 640, 480);
        drawbackgroundsub(642, 720, 0, 128, 256, 0.0f, 0.0f, 128.0f / 256.0f, 1.0f, 640, 480);
        /* bottom row: source y 256..479, texture v 0..224/256 */
        drawbackgroundsub(643, 0, 256, 256, 224, 0.0f, 0.0f, 1.0f, 224.0f / 256.0f, 640, 480);
        drawbackgroundsub(644, 256, 256, 256, 224, 0.0f, 0.0f, 1.0f, 224.0f / 256.0f, 640, 480);
        drawbackgroundsub(645, 512, 256, 41, 224, 0.0f, 0.0f, 41.0f / 256.0f, 224.0f / 256.0f, 640, 480);
        drawbackgroundsub(644, 553, 256, 167, 224, 89.0f / 256.0f, 0.0f, 1.0f, 224.0f / 256.0f, 640, 480);
        drawbackgroundsub(645, 720, 256, 128, 224, 0.0f, 0.0f, 128.0f / 256.0f, 224.0f / 256.0f, 640, 480);

        glLoadIdentity();
        glMatrixMode(GL_TEXTURE); /* the state the rest of the HUD expects */
      }
      else
      {
        drawbackground(640, 0, 0, 256, 256, 640, 480);
        drawbackground(641, 256, 0, 256, 256, 640, 480);
        drawbackground(642, 512, 0, 256, 256, 640, 480);
        drawbackground(643, 0, 256, 256, 256, 640, 480);
        drawbackground(644, 256, 256, 256, 256, 640, 480);
        drawbackground(645, 512, 256, 256, 256, 640, 480);
      }
    }

    // if (game.turbomode)
    //  drawbackground(529,28,64,64,32,640,480);

    gamedisplay();

    drawmenuitems();

    if (game.exit == GAMEEXIT_DIED || game.exit == GAMEEXIT_WON || game.exit == GAMEXIT_WARPZONE)
      if (game.exitdelay < 20)
      {
        glDisable(GL_TEXTURE_2D);

        glMatrixMode(GL_MODELVIEW);
        glScalef(hudfrustumscale, 1.0f, 1.0f);
#if !defined(GLES)
        glBegin(GL_QUADS);
#endif
        glColor4f(0.0f, 0.0f, 0.0f, (float)(20 - game.exitdelay) * 0.05f);
#if defined(GLES)
        glEnableClientState(GL_VERTEX_ARRAY);
        GLfloat quad[] = {-1.0f, 0.75f, -1.0f, 1.0f, 0.75f, -1.0f, 1.0f, -0.75f, -1.0f, -1.0f, -0.75f, -1.0f};
        glVertexPointer(3, GL_FLOAT, 0, quad);
        glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
        glDisableClientState(GL_VERTEX_ARRAY);
#else
        glVertex3f(-1.0f, 0.75f, -1.0f);
        glVertex3f(1.0f, 0.75f, -1.0f);
        glVertex3f(1.0f, -0.75f, -1.0f);
        glVertex3f(-1.0f, -0.75f, -1.0f);

        glEnd();
#endif
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
        glMatrixMode(GL_TEXTURE);
        glEnable(GL_TEXTURE_2D);
      }
    if (movie.record)
    {
      if (movie.framenum < game.framenum / 2)
        recordframe();
      drawtext("RECORD", 0, 64, 16, 1.0f, 0.0f, 0.0f, 1.0f);
    }

    if (game.playreplay)
    {
      hudpushright();
      drawtext(TXT_REPLAY, (612 | TEXT_END), 64, 16, 1.0f, 1.0f, 0.0f, 1.0f);
      hudpop();
    }

    if (game.pause && game.exit == GAMEEXIT_NONE)
    {
      drawtext(TXT_PAUSED, (320 | TEXT_CENTER), 240, 16, 1.0f, 1.0f, 1.0f, 1.0f);
      drawtext(TXT_PRESS_P, (320 | TEXT_CENTER), 256, 12, 1.0f, 1.0f, 1.0f, 1.0f);
    }

    if (game.exit != GAMEEXIT_NONE || game.godmode)
      drawmousecursor(768 + font.cursornum, mouse.x, mouse.y, 16, 1.0f, 1.0f, 1.0f, 1.0f);

    PERF_SEC(10);

    if (game.levelnum == 0 && game.editing)
      if (keyboard[SCAN_F1] && !prevkeyboard[SCAN_F1])
      {
        game.songnum = -1;
        checkmusic();

        for (count = numofsounds - 1; count >= 0; count--)
          deletesound(count);

        setuptextdisplay();

        drawtext(TXT_LOADINGEDITOR, (320 | TEXT_CENTER), 240, 16, 1.0f, 1.0f, 1.0f, 1.0f);

#if defined(PC_GLES)
        eglSwapBuffers(eglDisplay, eglSurface);
#else
        SDL_GL_SwapWindow(globalwindow);
#endif

        for (count = 0; count < 20; count++)
          if (animation[count].loaded == 0)
            animation[count].loaded = 2;

        loadanimations();

        editlevel();

        savelevel("backup.lvl");

        simtimer = SDL_GetTicks();
      }

#if defined(PC_GLES)
    eglSwapBuffers(eglDisplay, eglSurface);
#else
    SDL_GL_SwapWindow(globalwindow);
#endif

    if ((SDL_GetTicks() - frametimer) != 0)
      fps = 1000 / (SDL_GetTicks() - frametimer);
#if defined(GISH_INSTRUMENT)
    {
      Uint64 perf_end  = SDL_GetPerformanceCounter();
      Uint64 frameus   = perf_end - perf_now; /* "frame" is the global light/scene struct */
      if (perf_prev != 0)
      {
        /* Include both sides of simulation, through presentation. */
        perf_render += frameus - (perf_t_sim1 - perf_t_sim0);
        perf_frames++;
        perf_obj_binds_sum += (unsigned long long)perf_obj_binds;
        perf_obj_switches_sum += (unsigned long long)perf_obj_switches;
        perf_obj_objs_sum += (unsigned long long)perf_obj_objs;
        {
          int _i;
          for (_i = 0; _i < 10; _i++)
            perf_obj_sec_sum[_i] += perf_obj_sec_ticks[_i];
        }
        perf_obj_type1_sum += (unsigned long long)perf_obj_type1objs;
        perf_obj_basedraws_sum += (unsigned long long)perf_obj_basedraws;
        perf_obj_type1draws_sum += (unsigned long long)perf_obj_type1draws;
        perf_obj_lightbody_sum += (unsigned long long)perf_obj_lightbody;
        perf_obj_lightedge_sum += (unsigned long long)perf_obj_lightedge;
        if (perf_sync_active)
        {
          int _i;
          for (_i = 0; _i < 10; _i++)
          {
            perf_lvlb_gpu[_i] += perf_lvlb_ticks[_i];
            perf_lvlb_gputiles[_i] += perf_lvlb_tiles[_i];
            perf_lvlb_gpudraws[_i] += perf_lvlb_draws[_i];
            perf_lvlb_gpubinds[_i] += perf_lvlb_binds[_i];
          }
        }
        if (frameus > perf_frame_max)
          perf_frame_max = frameus;
        /* PERF INSTRUMENTATION (temporary): peak scene/draw numbers */
        if (perf_leveltiles > perf_maxleveltiles)
          perf_maxleveltiles = perf_leveltiles;
        if (perf_leveldraws > perf_maxleveldraws)
          perf_maxleveldraws = perf_leveldraws;
        if (perf_levelflush > perf_maxlevelflush)
          perf_maxlevelflush = perf_levelflush;
        if (numofobjectrenders > perf_maxrenders)
          perf_maxrenders = numofobjectrenders;
        if (frame.numoflights > perf_maxlights)
          perf_maxlights = frame.numoflights;
        /* specular pass: perf_spec_frame_ticks is just this frame, while
           perf_spec_ticks accumulates over the whole report window */
        if (perf_spec_frame_ticks > perf_spec_peak_ticks)
          perf_spec_peak_ticks = perf_spec_frame_ticks;
        /* One report every second: at 1 s the report's own ~20 ms cost is
           noise next to the 50 ms frames we are chasing, and the extra
           resolution is what lets us see a level start. */
        if (perf_end - perf_window >= perf_freq * 1)
        {
          double k   = 1000.0 / (double)perf_freq;
          double n   = (double)perf_frames;
          double avg = k * (double)(perf_end - perf_window) / n;
          double r   = k * (double)perf_render / n;
          double s   = k * (double)perf_sim / n;
          double v[12];
          int i;
          int nsteps = perf_steps > 0 ? perf_steps : 1;
          double sv[PERFSIM_SLOTS], wv[PERFSIM_SLOTS], stot = 0.0;
          static Uint64 perf_rep_max  = 0; /* worst report cost seen      */
          static Uint64 perf_rep_prev = 0; /* cost of the previous report */
          Uint64        perf_rep0;
          Uint32        perf_tickms;
          double        perf_winms = k * (double)(perf_end - perf_window);
          for (i = 0; i < 12; i++)
            v[i] = k * (double)perf_sec[i] / n;
          for (i = 0; i < PERFSIM_SLOTS; i++)
          {
            sv[i] = k * (double)perf_simsec[i] / (double)nsteps;
            wv[i] = k * (double)perf_simsec_max[i];
            stot += sv[i];
          }
          /* cost of producing this report itself - the one thing that can make
             logging look like a game hitch */
          perf_rep0  = SDL_GetPerformanceCounter();
          perf_linelen = 0;
          PERF_EMIT("PERF %d fps | frame %.2f (max %.2f) | render %.2f | sim %.2f (max %.2f) | wait %.2f | steps %d catchup %d\n",
                    perf_frames, avg, k * (double)perf_frame_max, r, s,
                    k * (double)perf_sim_max, avg - r - s, perf_steps, perf_catchup);
          PERF_EMIT("PERF2 bg %.2f light %.2f setup %.2f shad %.2f | lvlb %.2f part %.2f obj %.2f part2 %.2f | lvl %.2f lvlf %.2f pix %.2f rest %.2f\n",
                    v[0], v[1], v[2], v[3], v[4], v[5], v[6], v[7], v[8], v[9], v[11], v[10]);
          PERF_EMIT("PERF3 worst-ms bg %.2f setup %.2f lvlb %.2f obj %.2f lvl %.2f lvlf %.2f pix %.2f rest %.2f\n",
                    k * (double)perf_sec_max[0], k * (double)perf_sec_max[2],
                    k * (double)perf_sec_max[4], k * (double)perf_sec_max[6],
                    k * (double)perf_sec_max[8], k * (double)perf_sec_max[9],
                    k * (double)perf_sec_max[11], k * (double)perf_sec_max[10]);
          /* Object pass per frame: how many objects were rendered, how many
             texture binds that took, and how many were switches to a different
             texture (the thing the driver's per-switch cost is charged for). */
          PERF_EMIT("OBJPASS objs %.1f binds %.1f switches %.1f | perobj binds %.2f switches %.2f\n",
                    (double)perf_obj_objs_sum / n, (double)perf_obj_binds_sum / n,
                    (double)perf_obj_switches_sum / n,
                    perf_obj_objs_sum ? (double)perf_obj_binds_sum / (double)perf_obj_objs_sum : 0.0,
                    perf_obj_objs_sum ? (double)perf_obj_switches_sum / (double)perf_obj_objs_sum : 0.0);
          /* R23: where renderobjects() spends the frame, and how many draws
             each part submits.  "draw ..." figures are the time spent inside
             the glDrawArrays call itself (a subset of the matching part);
             "bind" is the time inside glBindTexture calls. */
          PERF_EMIT("OBJSUB ms/frame type1 %.2f | base %.2f setup %.2f light %.2f tail %.2f | of which draw base %.2f "
                    "light %.2f type1 %.2f bind %.2f | draws base %.1f lbody %.1f ledge %.1f type1 %.1f | type1objs %.1f\n",
                    k * (double)perf_obj_sec_sum[0] / n, k * (double)perf_obj_sec_sum[1] / n,
                    k * (double)perf_obj_sec_sum[2] / n, k * (double)perf_obj_sec_sum[3] / n,
                    k * (double)perf_obj_sec_sum[4] / n, k * (double)perf_obj_sec_sum[6] / n,
                    k * (double)perf_obj_sec_sum[5] / n, k * (double)perf_obj_sec_sum[7] / n,
                    k * (double)perf_obj_sec_sum[8] / n, (double)perf_obj_basedraws_sum / n,
                    (double)perf_obj_lightbody_sum / n, (double)perf_obj_lightedge_sum / n,
                    (double)perf_obj_type1draws_sum / n, (double)perf_obj_type1_sum / n);
          /* GPU-side split of the same passes.  Only a few frames per report are
             synced, so these are averages over those frames, not over the window.
             A pass whose GPU figure is far above its PERF2 figure is one where
             the CPU only queues work; a pass where both are high is one where
             the driver is actually waiting. */
          if (perf_gpu_frames > 0)
          {
            double g[12];
            int    gi;
            for (gi = 0; gi < 12; gi++)
              g[gi] = k * (double)perf_sec_gpu[gi] / (double)perf_gpu_frames;
            PERF_EMIT("GPUSEC n %d | bg %.2f light %.2f setup %.2f shad %.2f | lvlb %.2f obj %.2f lvl %.2f lvlf %.2f | "
                      "rest %.2f pix %.2f | sum %.2f\n",
                      perf_gpu_frames, g[0], g[1], g[2], g[3], g[4], g[6], g[8], g[9], g[10], g[11],
                      g[0] + g[1] + g[2] + g[3] + g[4] + g[5] + g[6] + g[7] + g[8] + g[9] + g[10] + g[11]);
          }
          /* Which sub-pass of renderlevelback() carries the cost: the ambient
             pass (one texture unit) or the per-light passes (two units,
             stencil, additive blend). */
          if (perf_gpu_frames > 0)
          {
            char lb[400];
            int  ln = 0, li;
            for (li = 0; li < 10; li++)
            {
              if (perf_lvlb_gputiles[li] == 0 && perf_lvlb_gpudraws[li] == 0 &&
                  perf_lvlb_gpubinds[li] == 0)
                continue;
              ln += snprintf(lb + ln, sizeof(lb) - (size_t)ln, "%s%s%d %.2fms %dt %dd %db", ln ? " | " : "",
                             li == 0 ? "amb" : "L", li == 0 ? 0 : li - 1,
                             k * (double)perf_lvlb_gpu[li] / (double)perf_gpu_frames,
                             perf_lvlb_gputiles[li] / perf_gpu_frames, perf_lvlb_gpudraws[li] / perf_gpu_frames,
                             perf_lvlb_gpubinds[li] / perf_gpu_frames);
              if (ln >= (int)sizeof(lb) - 48)
                break;
            }
            PERF_EMIT("LVLBPASS mode %d | %s\n", perf_lvlb_mode, ln ? lb : "(none)");
          }
          /* Fixed-work CPU benchmarks: if these are slower in the slow state,
             the machine itself is slow (contention or throttling), not the
             game's code.  alu1M is a dependent integer chain (clock bound),
             memcpy8MB is 16 x 512 KB copies (memory bound). */
          {
            static unsigned char cpu_a[512 * 1024], cpu_b[512 * 1024];
            static volatile unsigned int cpu_sink;
            Uint64       c0, c1, c2;
            unsigned int acc = 12345u, ci;
            int          m;
            c0 = SDL_GetPerformanceCounter();
            for (ci = 0; ci < 1000000u; ci++)
              acc = acc * 1664525u + 1013904223u;
            c1 = SDL_GetPerformanceCounter();
            for (m = 0; m < 16; m++)
              memcpy(cpu_b, cpu_a, sizeof(cpu_a));
            c2 = SDL_GetPerformanceCounter();
            cpu_sink = acc + cpu_b[0];
            PERF_EMIT("CPUB alu1M %.2f | memcpy8MB %.2f\n", k * (double)(c1 - c0), k * (double)(c2 - c1));
          }
          /* re-arm: sync the next three frames */
          for (i = 0; i < 12; i++)
          {
            perf_sec_gpu[i]     = 0;
            perf_sec_gpu_max[i] = 0;
          }
          for (i = 0; i < 10; i++)
          {
            perf_lvlb_gpu[i]      = 0;
            perf_lvlb_gputiles[i] = 0;
            perf_lvlb_gpudraws[i] = 0;
            perf_lvlb_gpubinds[i] = 0;
          }
          perf_gpu_frames  = 0;
          perf_sync_frames = 3;
          /* A/B cycling disabled for R10: keep normal rendering. */
          perf_lvlb_mode = 0;
          /* Specular pass, previously invisible inside the "obj" slot.  The
             two split figures are the CPU array build and the driver call; the
             sample count is 0 when Speculars is off, 1 with AA off, 4 with the
             2x2 supersampling on, so an Options toggle is visible in the line
             without needing two builds. */
          PERF_EMIT("SPEC ms/frame %.2f (max %.2f, %.1f%% frame) | build %.2f draw %.2f | objs %.1f pairs %.1f draws %.1f verts %.0f | samples %d\n",
                    k * (double)perf_spec_ticks / n,
                    k * (double)perf_spec_peak_ticks,
                    avg > 0.0 ? 100.0 * (k * (double)perf_spec_ticks / n) / avg : 0.0,
                    k * (double)perf_spec_build_ticks / n,
                    k * (double)perf_spec_draw_ticks / n,
                    (double)perf_spec_objs / n,
                    (double)perf_spec_pairs / n,
                    (double)perf_spec_draws / n,
                    (double)perf_spec_verts / n,
                    config.specular ? (config.specularaa ? 4 : 1) : 0);
          PERF_EMIT("SIM2 ms/step objworld %.2f objobj %.2f bonds %.2f parts %.2f | cycle %.2f check %.2f ttl %.2f | sprite %.2f boss %.2f dmg %.2f | logic %.2f | sum %.2f\n",
                    sv[PERFSIM_OBJWORLD], sv[PERFSIM_OBJOBJ], sv[PERFSIM_BONDS], sv[PERFSIM_PARTICLES],
                    sv[PERFSIM_CYCLE], sv[PERFSIM_CHECKBONDS], sv[PERFSIM_OBJTTL],
                    sv[PERFSIM_SPRITES], sv[PERFSIM_BOSS], sv[PERFSIM_DAMAGE],
                    sv[PERFSIM_LOGIC], stot);
          PERF_EMIT("SIM3 worst-ms objworld %.2f objobj %.2f bonds %.2f parts %.2f | cycle %.2f check %.2f ttl %.2f | sprite %.2f boss %.2f dmg %.2f | logic %.2f\n",
                    wv[PERFSIM_OBJWORLD], wv[PERFSIM_OBJOBJ], wv[PERFSIM_BONDS], wv[PERFSIM_PARTICLES],
                    wv[PERFSIM_CYCLE], wv[PERFSIM_CHECKBONDS], wv[PERFSIM_OBJTTL],
                    wv[PERFSIM_SPRITES], wv[PERFSIM_BOSS], wv[PERFSIM_DAMAGE],
                    wv[PERFSIM_LOGIC]);
          PERF_EMIT("BOND ms/step pre %.2f copy %.2f glob %.2f temp %.2f rest %.2f calib %.3f | ctmp avg %.0f peak %d | "
                    "it/step t0 %.0f t1 %.0f t2 %.0f t4 %.0f t5 %.0f bro %.0f\n",
                    k * (double)perf_bond_us[PERFBOND_PRE] / (double)nsteps,
                    k * (double)perf_bond_us[PERFBOND_COPY] / (double)nsteps,
                    k * (double)perf_bond_us[PERFBOND_GLOBAL] / (double)nsteps,
                    k * (double)perf_bond_us[PERFBOND_TEMP] / (double)nsteps,
                    k * (double)perf_bond_us[PERFBOND_REST] / (double)nsteps,
                    k * (double)perf_bond_us[PERFBOND_CALIB] / (double)nsteps,
                    (double)perf_bond_temps / (double)nsteps, perf_bond_max,
                    (double)perf_bond_itcnt[0] / (double)nsteps,
                    (double)perf_bond_itcnt[1] / (double)nsteps,
                    (double)perf_bond_itcnt[2] / (double)nsteps,
                    (double)perf_bond_itcnt[4] / (double)nsteps,
                    (double)perf_bond_itcnt[5] / (double)nsteps,
                    (double)perf_bond_itcnt[6] / (double)nsteps);
          /* SDL_GetTicks vs the hi-res counter over the same window: the step
             loop runs on the former, every ms figure below on the latter. */
          perf_tickms = SDL_GetTicks() - perf_tick0;
          perf_tick0  = SDL_GetTicks();
          PERF_EMIT("SCENE max objs %d bonds %d parts %d | tiles %d draws %d flush %d | renders %d lights %d | level %d zoom %.1f old %d | report %.2f (max %.2f) | ticks %u/%.0f\n",
                    perf_maxobjs, perf_maxbonds, perf_maxparts,
                    perf_maxleveltiles, perf_maxleveldraws, perf_maxlevelflush,
                    perf_maxrenders, perf_maxlights,
                    game.levelnum, (double)view.zoom, game.oldschool,
                    k * (double)perf_rep_prev, k * (double)perf_rep_max,
                    (unsigned)perf_tickms, perf_winms);
          perf_emit_glstate();
          perfreport(perf_linebuf);
          perf_rep_prev = SDL_GetPerformanceCounter() - perf_rep0;
          if (perf_rep_prev > perf_rep_max)
            perf_rep_max = perf_rep_prev;
          perf_frames = perf_steps = perf_catchup = 0;
          perf_render = perf_sim = perf_sim_max = perf_frame_max = 0;
          perf_maxobjs = perf_maxbonds = perf_maxparts = 0;
          perf_maxleveltiles = perf_maxleveldraws = perf_maxlevelflush = 0;
          perf_maxrenders = perf_maxlights = 0;
          perf_obj_binds_sum = perf_obj_switches_sum = perf_obj_objs_sum = 0;
          perf_obj_type1_sum = perf_obj_basedraws_sum = perf_obj_type1draws_sum = 0;
          perf_obj_lightbody_sum = perf_obj_lightedge_sum = 0;
          for (i = 0; i < 10; i++)
            perf_obj_sec_sum[i] = 0;
          perf_spec_ticks       = 0;
          perf_spec_frame_ticks = 0;
          perf_spec_peak_ticks  = 0;
          perf_spec_build_ticks = 0;
          perf_spec_draw_ticks  = 0;
          perf_spec_objs = perf_spec_pairs = perf_spec_draws = perf_spec_verts = 0;
          for (i = 0; i < 12; i++)
            perf_sec[i] = perf_sec_max[i] = 0;
          for (i = 0; i < PERFSIM_SLOTS; i++)
            perf_simsec[i] = perf_simsec_max[i] = 0;
          for (i = 0; i < PERFBOND_SLOTS; i++)
            perf_bond_us[i] = 0;
          for (i = 0; i < PERFBOND_TYPES; i++)
            perf_bond_itcnt[i] = 0;
          perf_bond_max   = 0;
          perf_bond_temps = 0;
          perf_window     = perf_end;
        }
      }
      else
      {
        perf_window = perf_end;
      }
      perf_prev = perf_end;
    }
#endif /* GISH_INSTRUMENT */
  }

  if (config.keepaspect != savedkeepaspect)
  {
    config.keepaspect = savedkeepaspect;
    setupviewport();
  }

  if (nearestfiltering)
  {
    nearestfiltering = 0;
    settexturefiltering(0);
  }
  game.songnum = -1;
  checkmusic();

  for (count = numofsounds - 1; count >= 0; count--)
    deletesound(count);

  resetmenuitems();
}

void simulation(void)
{
  int count, count2;
  float vec[3], vec2[3];
  // float intersectpoint[3];
  // float normal[3];
  float scale;

  game.framenum++;

  if (game.godmode)
    if (!game.playreplay)
    {
      vec[0] = view.position[0] + (float)(mouse.x - 320) / 32.0f;
      vec[1] = view.position[1] + (float)(240 - mouse.y) / 32.0f;
      vec[2] = 0.0f;

      if (mouse.lmb)
      {
        if (game.godparticle == -1)
        {
          game.godparticle = numofparticles;
          createparticle(16, vec, NULL, 10000.0f, -1, 10000);

          for (count = 0; count < numofparticles; count++)
            if (count != game.godparticle)
              if (particle[count].type == 3)
              {
                subtractvectors(vec2, vec, particle[count].position);
                if (vectorlength(vec2) < 3.0f)
                  createbond(count, game.godparticle, 16, -1);
              }
        }
        else
        {
          subtractvectors(vec2, vec, particle[game.godparticle].position);
          scaleaddvectors2(vec2, vec2, particle[game.godparticle].velocity, -4.0f);

          scale = vectorlength(vec2);
          normalizevector(vec2, vec2);
          scale *= 0.01f;

          scaleaddvectors2(particle[game.godparticle].velocity, particle[game.godparticle].velocity, vec2, scale);
        }
      }
      else
      {
        if (game.godparticle != -1)
        {
          deleteparticle(game.godparticle);
          game.godparticle = -1;
        }
      }
    }

  particlesimulation();
  particletimetolive();

  // physicstemp.numofbonds=0;

  for (count = 0; count < numofobjects; count++)
    object[count].prevhitpoints = object[count].hitpoints;

  if (level.gametype != GAMETYPE_2RACING)
    for (count = 0; count < numofparticles; count++)
      particle[count].velocity[1] -= particle[count].gravity;

  for (count = 0; count < numofparticles; count++)
    if (particle[count].levelcollision)
      particlecollision(count);
  PERF_SIM(PERFSIM_PARTICLES);

  for (count = 0; count < numofobjects; count++)
  {
    objectcollision(count);
  }
  PERF_SIM(PERFSIM_OBJWORLD);

  buildcollisiongrid();
  for (count = 0; count < numofobjects; count++)
  {
    objectcollisionobject(count);
  }
  PERF_SIM(PERFSIM_OBJOBJ);

  objectcycle();
  objectanimation();
  PERF_SIM(PERFSIM_CYCLE);

  bondsimulation2();
  PERF_SIM(PERFSIM_BONDS);

  checkbonds();
  PERF_SIM(PERFSIM_CHECKBONDS);

  objecttimetolive();
  PERF_SIM(PERFSIM_OBJTTL);

  spritesimulation();
  spritetimetolive();
  PERF_SIM(PERFSIM_SPRITES);

  bosssimulation();
  bosstimetolive();
  PERF_SIM(PERFSIM_BOSS);

  for (count = 0; count < numofobjects; count++)
  {
    if (object[count].type == 1)
    {
      if (object[count].hitpoints < 0)
        object[count].hitpoints = 0;

      if (object[count].hitpoints < object[count].prevhitpoints)
      {
        for (count2 = 0; count2 <= (object[count].prevhitpoints - object[count].hitpoints) / 20; count2++)
        {
          vec[0] = (float)((rnd() & 255) - 127) / 1270.0f;
          vec[1] = (float)((rnd() & 255) - 127) / 1270.0f;
          vec[2] = 0.0f;
          addvectors(vec, vec, object[count].velocity);

          createparticle(5, object[count].position, vec, 0.25f, -1, 100 + (rnd() & 63));
          particle[numofparticles - 1].rendersize = 0.125 + (float)(rnd() & 127) / 1000.0f;
          if (count == 0)
            particle[numofparticles - 1].texturenum = 368;
          else if (count == 1)
            particle[numofparticles - 1].texturenum = 363;
          else if (count == 2)
            particle[numofparticles - 1].texturenum = 383 + 40;
          else
            particle[numofparticles - 1].texturenum = 383 + 60;
        }
        object[count].frame      = 12;
        object[count].framedelay = 0.0f;
        playsound(16, object[count].position, NULL, 0.5f, 0, 1.0f, count, 2);
#ifdef ANDROID_NDK
        doVibrateFromJNI(10);
#endif
      }
    }
  }
  PERF_SIM(PERFSIM_DAMAGE);

#if defined(GISH_INSTRUMENT)
  /* peak scene size in this window */
  if (numofobjects > perf_maxobjs)
    perf_maxobjs = numofobjects;
  if (numofbonds > perf_maxbonds)
    perf_maxbonds = numofbonds;
  if (numofparticles > perf_maxparts)
    perf_maxparts = numofparticles;
#endif
}

void getinputs(void)
{
  int count;

  for (count = 0; count < 4; count++)
  {
    object[count].axis[0] = 0.0f;
    object[count].axis[1] = 0.0f;
    object[count].button  = 0;
  }

  if (swallowp1input)
  {
    int padnum = control[0].joysticknum;

    if (padnum < 0 || padnum >= numofjoysticks)
      padnum = 0;
    if (padnum >= numofjoysticks || !joystick[padnum].button[menuconfirmbutton()])
      swallowp1input = 0;
  }

  for (count = 0; count < CONTROLS_LENGTH; count++)
  {
    if (count == 0 && swallowp1input)
      continue;
    if (keyboard[control[count].key[KEYALIAS_LEFT]])
      object[count].axis[0] -= 1.0f;
    if (keyboard[control[count].key[KEYALIAS_RIGHT]])
      object[count].axis[0] += 1.0f;
    if (keyboard[control[count].key[KEYALIAS_DOWN]])
      object[count].axis[1] -= 1.0f;
    if (keyboard[control[count].key[KEYALIAS_UP]])
      object[count].axis[1] += 1.0f;
    if (keyboard[control[count].key[KEYALIAS_STICK]])
      object[count].button |= 1;
    if (keyboard[control[count].key[KEYALIAS_JUMP]])
      object[count].button |= 2;
    if (keyboard[control[count].key[KEYALIAS_SLIDE]])
      object[count].button |= 4;
    if (keyboard[control[count].key[KEYALIAS_HEAVY]])
      object[count].button |= 8;

    if (control[count].joysticknum != -1)
    {
      object[count].axis[0] += joystick[control[count].joysticknum].axis[0];
      object[count].axis[1] += joystick[control[count].joysticknum].axis[1];

      if (control[count].button[0] != -1)
        if (joystick[control[count].joysticknum].button[control[count].button[0]])
          object[count].axis[0] -= 1.0f;
      if (control[count].button[1] != -1)
        if (joystick[control[count].joysticknum].button[control[count].button[1]])
          object[count].axis[0] += 1.0f;
      if (control[count].button[2] != -1)
        if (joystick[control[count].joysticknum].button[control[count].button[2]])
          object[count].axis[1] -= 1.0f;
      if (control[count].button[3] != -1)
        if (joystick[control[count].joysticknum].button[control[count].button[3]])
          object[count].axis[1] += 1.0f;

      if (control[count].button[4] != -1)
        if (joystick[control[count].joysticknum].button[control[count].button[4]])
          object[count].button |= 1;
      if (control[count].button[5] != -1)
        if (joystick[control[count].joysticknum].button[control[count].button[5]])
          object[count].button |= 2;
      if (control[count].button[6] != -1)
        if (joystick[control[count].joysticknum].button[control[count].button[6]])
          object[count].button |= 4;
      if (control[count].button[7] != -1)
        if (joystick[control[count].joysticknum].button[control[count].button[7]])
          object[count].button |= 8;
    }
    if (object[count].axis[0] < -1.0f)
      object[count].axis[0] = -1.0f;
    if (object[count].axis[0] > 1.0f)
      object[count].axis[0] = 1.0f;
    if (object[count].axis[1] < -1.0f)
      object[count].axis[1] = -1.0f;
    if (object[count].axis[1] > 1.0f)
      object[count].axis[1] = 1.0f;
  }
}
