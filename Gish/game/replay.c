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

#include "../audio/audio.h"

#if defined(LINUX) || defined(MAC)
#include <unistd.h>
#endif

#include "../game/custom.h"
#include "../game/english.h"
#include "../game/game.h"
#include "../game/gameobject.h"
#include "../game/mainmenu.h"
#include "../game/music.h"
#include "../game/options.h"
#include "../game/player.h"
#include "../game/replay.h"
#include "../game/setup.h"
#include "../input/joystick.h"
#include "../input/keyboard.h"
#include "../input/mouse.h"
#include "../menu/menu.h"
#include "../sdl/event.h"
#include "../sdl/file.h"
#include "../sdl/video.h"
#include "../video/text.h"

#include <stdio.h>

int numofreplayframes;
_replayframe replayframe[65536];

void saveinputs(void)
{
  if (numofreplayframes >= 65535)
    return;

  replayframe[numofreplayframes].button = object[0].button;
  if (object[0].axis[0] == -1.0f)
    replayframe[numofreplayframes].button |= 16;
  if (object[0].axis[0] == 1.0f)
    replayframe[numofreplayframes].button |= 32;
  if (object[0].axis[1] == -1.0f)
    replayframe[numofreplayframes].button |= 64;
  if (object[0].axis[1] == 1.0f)
    replayframe[numofreplayframes].button |= 128;
  numofreplayframes++;
}

void loadinputs(void)
{
  if (numofreplayframes >= 65535)
    return;

  object[0].axis[0] = 0.0f;
  object[0].axis[1] = 0.0f;
  if ((replayframe[numofreplayframes].button & 16) == 16)
    object[0].axis[0] = -1.0f;
  if ((replayframe[numofreplayframes].button & 32) == 32)
    object[0].axis[0] = 1.0f;
  if ((replayframe[numofreplayframes].button & 64) == 64)
    object[0].axis[1] = -1.0f;
  if ((replayframe[numofreplayframes].button & 128) == 128)
    object[0].axis[1] = 1.0f;
  object[0].button = replayframe[numofreplayframes].button & 15;
  numofreplayframes++;
}

void savereplay(int levelnum)
{
  int count;
  int version;
  char filename[32];
  char filepath[256];
  FILE *fp;

  count = 0;
  while (count < 12 && player[playernum].name[count] != 0)
  {
    filename[count] = player[playernum].name[count];
    count++;
  }
  filename[count] = '-';
  count++;
  if (levelnum < 100)
  {
    filename[count] = 'C';
    count++;
    filename[count] = 48 + levelnum / 10;
    count++;
    filename[count] = 48 + levelnum % 10;
    count++;
  }
  else
  {
    filename[count] = 48 + (levelnum - 100) / 10;
    count++;
    filename[count] = 48 + (levelnum - 100) % 10;
    count++;
  }
  filename[count] = '.';
  count++;
  filename[count] = 'g';
  count++;
  filename[count] = 'r';
  count++;
  filename[count] = 'e';
  count++;
  filename[count] = 0;
  count++;

  strcpy(filepath, gishDataPath);
  strcat(filepath, "replay/");
  strcat(filepath, filename);

  if ((fp = fopen(filepath, "wb")) != NULL)
  {
    version = 1;
    fwrite2(&version, 4, 1, fp);
    fwrite2(&levelnum, 4, 1, fp);
    fwrite2(&numofreplayframes, 4, 1, fp);
    if (numofreplayframes < 65536)
      for (count = 0; count < numofreplayframes; count++)
        fwrite2(&replayframe[count].button, 1, 1, fp);
    fclose(fp);
  }
}

int loadreplay(char *filename)
{
  int count;
  int version;
  int levelnum;
  char filenametemp[32];
  char filepath[256];
  FILE *fp;

  count = 0;
  while (count < 16 && filename[count] != 0 && filename[count] != '.')
  {
    filenametemp[count] = filename[count];
    count++;
  }
  filenametemp[count] = '.';
  count++;
  filenametemp[count] = 'g';
  count++;
  filenametemp[count] = 'r';
  count++;
  filenametemp[count] = 'e';
  count++;
  filenametemp[count] = 0;
  count++;

  strcpy(filepath, gishDataPath);
  strcat(filepath, "replay/");
  strcat(filepath, filenametemp);

  levelnum = -1;

  if ((fp = fopen(filepath, "rb")) != NULL)
  {
    fread2(&version, 4, 1, fp);
    if (version == 1)
    {
      fread2(&levelnum, 4, 1, fp);
      fread2(&numofreplayframes, 4, 1, fp);
      if (numofreplayframes < 65536)
        for (count = 0; count < numofreplayframes; count++)
          fread2(&replayframe[count].button, 1, 1, fp);
    }
    fclose(fp);
  }

  return (levelnum);
}

void replaymenu(void)
{
  int count, count2;
  int changeddir;
  int numoffiles;
  int pagenum;

  listfiles("replay", "*.gre", levellist, 0);

  numoffiles = 0;
  while (levellist[numoffiles][0] != 0)
    numoffiles++;

  pagenum = 0;

  resetmenuitems();

  joymenunum = 1;

  while (!menuitem[0].active && !windowinfo.shutdown)
  {
    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    numofmenuitems = 0;
    createmenuitem(TXT_EXIT, 0, 0, 16, 1.0f, 1.0f, 1.0f, 1.0f);
    setmenuitem(MO_HOTKEY, SCAN_ESC);

    count = 0;
    for (count2 = 0; count2 < 8; count2++)
      if (pagenum + count < numoffiles)
      {
        createmenuitem(levellist[pagenum + count], 64, 320 + count2 * 12, 12, 1.0f, 1.0f, 1.0f, 1.0f);
        count++;
      }
    for (count2 = 0; count2 < 8; count2++)
      if (pagenum + count < numoffiles)
      {
        createmenuitem(levellist[pagenum + count], 256, 320 + count2 * 12, 12, 1.0f, 1.0f, 1.0f, 1.0f);
        count++;
      }
    for (count2 = 0; count2 < 8; count2++)
      if (pagenum + count < numoffiles)
      {
        createmenuitem(levellist[pagenum + count], 448, 320 + count2 * 12, 12, 1.0f, 1.0f, 1.0f, 1.0f);
        count++;
      }

    createmenuitem(TXT_PAGE_UP, (304 | TEXT_END), 416, 16, 1.0f, 1.0f, 1.0f, 1.0f);
    setmenuitem(MO_HOTKEY, SCAN_PAGEUP);
    setmenuitem(MO_SET, &pagenum, pagenum - 24);
    if (pagenum < 24)
      setmenuitem(MO_HIGHLIGHT, 0);

    createmenuitem(TXT_PAGE_DOWN, 320, 416, 16, 1.0f, 1.0f, 1.0f, 1.0f);
    setmenuitem(MO_HOTKEY, SCAN_PAGEDOWN);
    setmenuitem(MO_SET, &pagenum, pagenum + 24);
    if (pagenum + 24 >= numoffiles)
      setmenuitem(MO_HIGHLIGHT, 0);

    checksystemmessages();
    checkkeyboard();
    checkmouse();
    checkjoystick();
    checkmenuitems();

    /* L1 and R1 page the list, same as in the Load Level screen. */
    if (control[0].joysticknum != -1)
    {
      if (joystick[control[0].joysticknum].button[4] && !prevjoystick[control[0].joysticknum].button[4])
        pagenum -= 24;
      if (joystick[control[0].joysticknum].button[5] && !prevjoystick[control[0].joysticknum].button[5])
        pagenum += 24;
    }
    if (pagenum < 0)
      pagenum = 0;
    if (pagenum >= numoffiles)
      pagenum = numoffiles > 0 ? ((numoffiles - 1) / 24) * 24 : 0;

    /* The theme is already playing; this only restarts it if it ran out, so
       entering the screen is seamless. */
    updateogg();
    checkmusic();
    game.songnum = 8;

    setuptextdisplay();

    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    displaybackground(620);

    drawtext(TXT_REPLAY_MODE, (320 | TEXT_CENTER), 304, 16, 1.0f, 1.0f, 1.0f, 1.0f);

    drawmenuitems();

    drawtext(TXT_HINT_LIST, (320 | TEXT_CENTER), 464, 16, 1.0f, 1.0f, 1.0f, 1.0f);

    drawmousecursor(768 + font.cursornum, mouse.x, mouse.y, 16, 1.0f, 1.0f, 1.0f, 1.0f);

#if defined(PC_GLES)
    eglSwapBuffers(eglDisplay, eglSurface);
#else
    SDL_GL_SwapWindow(globalwindow);
#endif

    for (count = 1; count <= 24; count++)
      if (pagenum + count - 1 < numoffiles)
        if (menuitem[count].active)
        {
          game.editing  = 0;
          game.levelnum = 0;
          /* The replay's own level decides the music inside gameloop(); a -1
             lets a collection level pick a random track instead of keeping
             the menu theme. */
          game.songnum = -1;
          checkmusic();
          count2 = loadreplay(levellist[pagenum + count - 1]);

          if (count2 != -1)
          {
            if (count2 < 100)
              loadcollectionlevel(count2);
            else
            {
              game.levelnum = count2 - 100;
              loadstorylevel(game.levelnum);
            }
            game.playreplay = 1;
            gameloop();
            game.playreplay = 0;
          }

          /* Leave the caller's menus with a clean exit state. */
          game.exit = GAMEEXIT_NONE;

          joymenunum = count;
        }
  }

  resetmenuitems();
}
