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

#include "../sdl/sdl.h"
#include "../video/opengl.h"

#include <limits.h>
#include <stdio.h>

#if defined(LINUX) || defined(__vita__)
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/types.h>
#if defined(__vita__)
#include <sys/syslimits.h>
#endif
#ifdef __HAIKU__
#include <FindDirectory.h>
#endif
#endif

#include "../game/config.h"
#include "../game/options.h"
#include "../game/socket.h"
#include "../input/keyboard.h"
#include "../input/mouse.h"
#include "../menu/menu.h"
#include "../parser/parser.h"
#include "../sdl/event.h"
#include "../sdl/video.h"
#include "../video/text.h"

#ifdef ANDROID_NDK
#include "../android/a_utils.h"
#endif

_config config;

char *stringconcat(const char *s1, const char *s2)
{
  char *result = malloc(strlen(s1) + strlen(s2) + 1);
  strcpy(result, s1);
  strcat(result, s2);
  return result;
}

#ifdef __HAIKU__
char *getHaikuSettingsPath()
{
  char path[PATH_MAX];
  find_directory(B_USER_SETTINGS_DIRECTORY, -1, false, path, sizeof(path));
  strcat(path, "/Gish/");
  return strdup(path);
}
#endif

char *userpath(char *result, char *path)
{
#if defined(LINUX) || defined(__vita__)
#if defined(PANDORA)
  const char *home = getenv("PWD");
#elif defined(ANDROID_NDK)
  const char *home  = SDL_AndroidGetInternalStoragePath();
#elif defined(__vita__)
  const char *home = "ux0:/data/gish/";
#elif defined(__HAIKU__)
  const char *home = getHaikuSettingsPath();
#else
  const char *home = getenv("HOME");
#endif

  if (!home)
    return path;

  if (snprintf(result, PATH_MAX, "%s/.gish", home) < 0)
    return path;

  /* Ignore failure. May exist already. */
  mkdir(result, S_IRWXU | S_IRWXG | S_IRWXO);

  if (snprintf(result, PATH_MAX, "%s/.gish/%s", home, path) < 0)
    return path;

  return result;
#else
  return path;
#endif
}

void loadconfig(void)
{
  int count, count2;
  char tempstr[32];
  char path[PATH_MAX];

#if defined(PANDORA)
  config.resolutionx  = 800;
  config.resolutiony  = 480;
  config.bitsperpixel = 16;
  config.depthbits    = 16;
#elif defined(GCW)
  config.resolutionx  = 320;
  config.resolutiony  = 240;
  config.bitsperpixel = 16;
  config.depthbits    = 16;
#elif defined(__vita__)
  config.resolutionx  = 960;
  config.resolutiony  = 544;
  config.bitsperpixel = 16;
  config.depthbits    = 16;
#else
  config.resolutionx  = 800;
  config.resolutiony  = 600;
  config.bitsperpixel = 32;
  config.depthbits    = 24;
#endif
  config.stencilbits = 8;
  config.sound       = 1;
  config.music       = 1;
  /* 0 = stretch the game to the whole screen, 1 = 4:3 strip (default),
     2 = expand: full screen with a wider world box and square pixels */
  config.keepaspect  = 1;
  config.turbomode   = 0;
  config.lighting    = 1;
  config.shadows     = 1;
  /* Specular: 1 = the per-object light reflexes (dot3 over the normal map) are
     drawn, 0 = they are skipped.  Kept as a config switch because it is the
     one pass that depends on the driver's fixed-function texture combiner; if
     a build ever shows wrong highlights it can be turned off from config.txt. */
  config.specular = 1;
  /* Specular anti-aliasing: 1 = the highlight fan is emitted four times on a
     2x2 sub-pixel grid with a quarter of the tint each, so the alpha-tested
     rim renders in 25%/50%/75% steps instead of a staircase.  The interior is
     unchanged - all four copies pass the alpha test there and the quartered
     tints sum back to the single-pass brightness, which was verified on
     hardware by comparing two screenshots of the same frame: interior pixels
     248..253 with the switch off, 250..252 with it on, and rim pixels at
     62/125/186 against a 251 interior, i.e. 25/50/75%.
     0 = one pass, the original alpha-tested edge, which is what the desktop
     build draws.  On by default: it costs about 2-3% of a frame with a single
     light in view. */
  config.specularaa = 1;
  /* Retro warp levels 64/65: 1 = the original low-resolution pixelation
     effect (renders into a small corner of the framebuffer, then reads it back
     into a texture and magnifies it).  Those frames run unmultisampled (see
     prepareleveltextures in level.c), which keeps them at full frame rate.
     0 = render those levels full-screen at native resolution. */
  config.warpzonepixelation = 1;
  /* Frame limiter: 1 = pace rendering to the simulation rate (50 fps with the
     default 20 ms step) so every drawn frame is a fresh sim state.  0 = render
     as fast as the display allows (default, the original behaviour). */
  config.fpslimiter = 0;
  /* Frame interpolation: 1 = the renderer blends the camera, the objects and
     the particles between the previous and the current simulation step instead
     of drawing the stepped positions (default).  0 = draw the raw stepped
     state, the original behaviour. */
  config.frameinterpolation = 1;
  /* Multisample anti-aliasing: 1 = ask the GLES driver for a 4x multisampled
     framebuffer (default).  The Vita's tile-based GPU keeps the samples in
     tile memory and resolves them on write-back, which is much cheaper than on
     an immediate-mode desktop GPU.  Measured on hardware at level 0: with the
     ES4 clock halved to 111 MHz both settings still hold 59.8 fps, so the 4x
     samples fit inside the headroom a CPU-bound frame (13.0 of 16.7 ms) leaves.
     0 = no MSAA. */
  config.msaa = 1;
#ifndef ANDROID_NDK
  config.joystick = 1;
#ifdef __vita__
  config.fullscreen = 1;
#else
  config.fullscreen = 0;
#endif
#else
  config.joystick     = 0;
  config.fullscreen   = 1;
#endif

  option.sound       = 1;
  option.music       = 1;
  option.soundvolume = 1.0f;
  option.musicvolume = 0.5f;

  control[0].key[KEYALIAS_LEFT]  = SCAN_LEFT;
  control[0].key[KEYALIAS_RIGHT] = SCAN_RIGHT;
  control[0].key[KEYALIAS_DOWN]  = SCAN_DOWN;
  control[0].key[KEYALIAS_UP]    = SCAN_UP;

  control[0].key[KEYALIAS_STICK] = SCAN_A;
  control[0].key[KEYALIAS_JUMP]  = SCAN_SPACE;
  control[0].key[KEYALIAS_SLIDE] = SCAN_S;
  control[0].key[KEYALIAS_HEAVY] = SCAN_D;

  control[0].joysticknum = 0;
  control[0].axis[0]     = 0;
  control[0].axis[1]     = 1;

  control[0].button[0] = 7;
  control[0].button[1] = 9;
  control[0].button[2] = 6;
  control[0].button[3] = 8;
  control[0].button[4] = 3;
  control[0].button[5] = 2;
  control[0].button[6] = 1;
  control[0].button[7] = 5;

  control[0].button[8] = 11;

  /* Vita port: players 2-4 start with a copy of player 1's pad bindings, so a
     second controller assigned in the 4 Player menu is playable immediately
     (d-pad on the movement rows instead of stick-only, and the same face
     buttons).  They still start with no pad assigned: game.c reads
     joystick[control[n].joysticknum] without a range check once it is not -1,
     and a Vita has only the built-in controller.  Key bindings are left alone -
     there is no keyboard here and the KEY column is gone (options.c). */
  for (count = 1; count < CONTROLS_LENGTH; count++)
  {
    control[count].joysticknum = -1;
    control[count].axis[0]     = 0;
    control[count].axis[1]     = 1;
    for (count2 = 0; count2 < 16; count2++)
      control[count].button[count2] = control[0].button[count2];
  }

  loadtextfile(userpath(path, "config.txt"));
  optionreadint(&config.resolutionx, "screenwidth=");
  optionreadint(&config.resolutiony, "screenheight=");
  optionreadint(&config.bitsperpixel, "bitsperpixel=");
  optionreadint(&config.depthbits, "depthbits=");
  optionreadint(&config.stencilbits, "stencilbits=");
  optionreadint(&config.fullscreen, "fullscreen=");
  optionreadint(&config.sound, "sound=");
  optionreadint(&config.music, "music=");
  optionreadint(&config.joystick, "joystick=");
  optionreadint(&config.keepaspect, "keepaspect=");
  optionreadint(&config.turbomode, "turbomode=");
  optionreadint(&config.lighting, "lighting=");
  optionreadint(&config.shadows, "shadows=");
  optionreadint(&config.specular, "specular=");
  optionreadint(&config.specularaa, "specularaa=");
  optionreadint(&config.warpzonepixelation, "warpzonepixelation=");
  optionreadint(&config.fpslimiter, "fpslimiter=");
  optionreadint(&config.frameinterpolation, "frameinterpolation=");
  optionreadint(&config.msaa, "msaa=");

  optionreadint(&option.sound, "soundon=");
  optionreadint(&option.music, "musicon=");
  count = -1;
  optionreadint(&count, "soundvolume=");
  if (count != -1)
    option.soundvolume = (float)count / 100.0f;
  count = -1;
  optionreadint(&count, "musicvolume=");
  if (count != -1)
    option.musicvolume = (float)count / 100.0f;

  for (count = 0; count < CONTROLS_LENGTH; count++)
  {
    for (count2 = 0; count2 < KEYALIAS_LENGTH; count2++)
    {
      sprintf(tempstr, "player%dkey%d=", count + 1, count2 + 1);
      optionreadint((int *)&control[count].key[count2], tempstr);
    }

    sprintf(tempstr, "player%djoysticknum=", count + 1);
    optionreadint(&control[count].joysticknum, tempstr);

    for (count2 = 0; count2 < 4; count2++)
    {
      sprintf(tempstr, "player%daxis%d=", count + 1, count2 + 1);
      optionreadint(&control[count].axis[count2], tempstr);
    }
    for (count2 = 0; count2 < 16; count2++)
    {
      sprintf(tempstr, "player%dbutton%d=", count + 1, count2 + 1);
      optionreadint(&control[count].button[count2], tempstr);
    }
  }

  //  windowinfo.resolutionx=config.resolutionx;
  //  windowinfo.resolutiony=config.resolutiony;
  windowinfo.resolutionx  = 960;
  windowinfo.resolutiony  = 544;
  windowinfo.bitsperpixel = config.bitsperpixel;
  windowinfo.depthbits    = config.depthbits;
  windowinfo.stencilbits  = config.stencilbits;
  windowinfo.fullscreen   = config.fullscreen;
}

void saveconfig(void)
{
  int count, count2;
  char tempstr[32];
  FILE *fp;
  char path[PATH_MAX];

  config.resolutionx  = windowinfo.resolutionx;
  config.resolutiony  = windowinfo.resolutiony;
  config.bitsperpixel = windowinfo.bitsperpixel;
  config.depthbits    = windowinfo.depthbits;
  config.stencilbits  = windowinfo.stencilbits;
  config.fullscreen   = windowinfo.fullscreen;

  if ((fp = fopen(userpath(path, "config.txt"), "wb")) == NULL)
    return;

  //  optionwriteint(fp, &config.resolutionx,"screenwidth=");
  //  optionwriteint(fp, &config.resolutiony,"screenheight=");
  //  optionwriteint(fp, &config.bitsperpixel,"bitsperpixel=");
  //  optionwriteint(fp, &config.depthbits,"depthbits=");
  //  optionwriteint(fp, &config.stencilbits,"stencilbits=");
  //  optionwriteint(fp, &config.fullscreen,"fullscreen=");
  optionwriteint(fp, &config.sound, "sound=");
  optionwriteint(fp, &config.music, "music=");
  optionwriteint(fp, &config.joystick, "joystick=");
  optionwriteint(fp, &config.keepaspect, "keepaspect=");
  optionwriteint(fp, &config.turbomode, "turbomode=");
  optionwriteint(fp, &config.lighting, "lighting=");
  optionwriteint(fp, &config.shadows, "shadows=");
  optionwriteint(fp, &config.specular, "specular=");
  optionwriteint(fp, &config.specularaa, "specularaa=");
  /* Must be written: saveconfig() rewrites config.txt from scratch on every
     boot, so an option that is only read would erase the user's setting. */
  optionwriteint(fp, &config.warpzonepixelation, "warpzonepixelation=");
  optionwriteint(fp, &config.fpslimiter, "fpslimiter=");
  optionwriteint(fp, &config.frameinterpolation, "frameinterpolation=");
  optionwriteint(fp, &config.msaa, "msaa=");

  optionwriteint(fp, &option.sound, "soundon=");
  optionwriteint(fp, &option.music, "musicon=");
  count = option.soundvolume * 100.0f;
  optionwriteint(fp, &count, "soundvolume=");
  count = option.musicvolume * 100.0f;
  optionwriteint(fp, &count, "musicvolume=");

  for (count = 0; count < CONTROLS_LENGTH; count++)
  {
    for (count2 = 0; count2 < KEYALIAS_LENGTH; count2++)
    {
      sprintf(tempstr, "player%dkey%d=", count + 1, count2 + 1);
      optionwriteint(fp, (int *)&control[count].key[count2], tempstr);
    }

    sprintf(tempstr, "player%djoysticknum=", count + 1);
    optionwriteint(fp, &control[count].joysticknum, tempstr);

    for (count2 = 0; count2 < 4; count2++)
    {
      sprintf(tempstr, "player%daxis%d=", count + 1, count2 + 1);
      optionwriteint(fp, &control[count].axis[count2], tempstr);
    }
    for (count2 = 0; count2 < 16; count2++)
    {
      sprintf(tempstr, "player%dbutton%d=", count + 1, count2 + 1);
      optionwriteint(fp, &control[count].button[count2], tempstr);
    }
  }

  fclose(fp);
}

void pleasedisabletouchcontrols(void)
{
  int count = 0;
  resetmenuitems();
  while (!menuitem[0].active && !windowinfo.shutdown)
  {
    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    numofmenuitems = 0;
    createmenuitem("Exit", 8, 8, 16, 1.0f, 1.0f, 1.0f, 1.0f);
    setmenuitem(MO_HOTKEY, SCAN_ESC);

    checksystemmessages();
    checkkeyboard();
    checkmouse();
    checkmenuitems();

    setuptextdisplay();

    count = 224;
    drawtext("Touch Controls Enabled", (320 | TEXT_CENTER), count, 16, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 16;
    count += 16;
    drawtext("Please disable touch controls", (320 | TEXT_CENTER), count, 16, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 16;
    drawtext("mode in game laucher to", (320 | TEXT_CENTER), count, 16, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 16;
    drawtext("setup the Gish options.", (320 | TEXT_CENTER), count, 16, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 16;

    drawmenuitems();

#if defined(PC_GLES)
    eglSwapBuffers(eglDisplay, eglSurface);
#else
    SDL_GL_SwapWindow(globalwindow);
#endif
  }

  resetmenuitems();
}

void notsupportedmenu(void)
{
  int count;
  char *glvendor;
  char *glrenderer;
  char *glversion;
  char *ext;
  FILE *fp;
  char path[PATH_MAX];

  glvendor   = (char *)glGetString(GL_VENDOR);
  glrenderer = (char *)glGetString(GL_RENDERER);
  glversion  = (char *)glGetString(GL_VERSION);
  ext        = (char *)glGetString(GL_EXTENSIONS);

  resetmenuitems();

  while (!menuitem[0].active && !windowinfo.shutdown)
  {
    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    numofmenuitems = 0;
    createmenuitem("Exit", 8, 8, 16, 1.0f, 1.0f, 1.0f, 1.0f);
    setmenuitem(MO_HOTKEY, SCAN_ESC);
    count = 352;
    createmenuitem("NVIDIA Drivers", (320 | TEXT_CENTER), count, 16, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 16;
    createmenuitem("ATI Drivers", (320 | TEXT_CENTER), count, 16, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 16;
    createmenuitem("Intel Drivers", (320 | TEXT_CENTER), count, 16, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 16;

    checksystemmessages();
    checkkeyboard();
    checkmouse();
    checkmenuitems();

    setuptextdisplay();

    count = 224;
    drawtext("Multitexture required", (320 | TEXT_CENTER), count, 16, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 16;
    count += 16;
    drawtext("Make sure you have the", (320 | TEXT_CENTER), count, 16, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 16;
    drawtext("latest video card drivers", (320 | TEXT_CENTER), count, 16, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 16;
    drawtext("for your computer", (320 | TEXT_CENTER), count, 16, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 16;

    count = 432;
    drawtext("GL_VERSION: /s", 8, count, 12, 1.0f, 1.0f, 1.0f, 1.0f, glversion);
    count += 12;
    drawtext("GL_VENDOR: /s", 8, count, 12, 1.0f, 1.0f, 1.0f, 1.0f, glvendor);
    count += 12;
    drawtext("GL_RENDERER: /s", 8, count, 12, 1.0f, 1.0f, 1.0f, 1.0f, glrenderer);
    count += 12;

    drawmenuitems();

    drawmousecursor(768 + font.cursornum, mouse.x, mouse.y, 16, 1.0f, 1.0f, 1.0f, 1.0f);

#if defined(PC_GLES)
    eglSwapBuffers(eglDisplay, eglSurface);
#else
    SDL_GL_SwapWindow(globalwindow);
#endif

    if (menuitem[1].active)
    {
      launchwebpage("www.nvidia.com/content/drivers/drivers.asp");
      menuitem[1].active = 0;
    }
    if (menuitem[2].active)
    {
      launchwebpage("ati.amd.com/support/driver.html");
      menuitem[2].active = 0;
    }
    if (menuitem[3].active)
    {
      launchwebpage("downloadcenter.intel.com");
      menuitem[3].active = 0;
    }
  }

  resetmenuitems();

  if ((fp = fopen(userpath(path, "glreport.txt"), "wb")) == NULL)
    return;

  fprintf(fp, "%s\r\n", glversion);
  fprintf(fp, "%s\r\n", glvendor);
  fprintf(fp, "%s\r\n", glrenderer);
  fprintf(fp, "%s\r\n", ext);
}

void optionreadint(int *ptr, char *str)
{
  if (findstring(str))
    *ptr = getint();

  parser.textloc = 0;
}

void optionwriteint(FILE *fp, int *ptr, char *str)
{
  fprintf(fp, "%s%d\r\n", str, *ptr);
}
/*
void optionreadstring(char *ptr,char *str,int size)
  {
  if (findstring(str))
    getstring(ptr,size);

  parser.textloc=0;
  }

void optionwritestring(FILE *fp, char *ptr,char *str,int size)
  {
  fprintf(fp,"%s%s\r\n",str,ptr);
  }
*/
