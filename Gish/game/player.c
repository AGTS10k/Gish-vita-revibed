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
#if defined(__vita__)
#include <sys/syslimits.h>
#endif

#include "../audio/audio.h"
#include "../game/config.h"
#include "../game/custom.h"
#include "../game/english.h"
#include "../game/game.h"
#include "../game/gameaudio.h"
#include "../game/gamemenu.h"
#include "../game/high.h"
#include "../game/level.h"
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

int playernum;
_player player[16];

/* playermenu() modal state, file-static so deleteanswer() can share it. */
static int deleteplayer;
static int deletewait;

/* Answer the delete question (pad or touch): optionally wipe the slot,
   then return to the list.  Centralizes the reset sequence every answer
   path used to repeat. */
static void deleteanswer(int confirm)
{
  if (confirm)
    memset(&player[playernum], 0, sizeof(player[playernum]));
  playernum    = -1;
  deleteplayer = 0;
  deletewait   = 0;
  resetmenuitems();
}

/* Is the arcade name field (menuitem[1] in playermenu's entry branch)
   currently open? */
static int namefieldopen(void)
{
  return numofmenuitems > 1 && menuitem[1].active && menuitem[1].type == 1;
}

void playermenu(void)
{
  int count, count2, count3;
  int nameentrystarted;
  int namewasopen;
  int waslist;
  int launchplayer;
  int pickedempty;

  resetmenuitems();

  joymenunum   = 1;
  playernum    = -1;
  deleteplayer     = 0;
  deletewait       = 0;
  nameentrystarted = 0;
  pickedempty      = 0;

  /* Loop exit reads menuitem[0].active, whose meaning depends on the
     branch: Back in the list/name-entry branches, Cancel in the delete
     modal.  That only works because every modal answer path clears it via
     resetmenuitems() (see deleteanswer()) before the condition rechecks -
     do not set item 0 active in the modal without clearing it there. */
  while (!menuitem[0].active && !windowinfo.shutdown)
  {
    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    numofmenuitems = 0;
    if (playernum == -1)
      nameentrystarted = 0;
    /* The delete question is modal.  Back must not be offered there: leaving
       with playernum still set would run the "cancel a new player" cleanup at
       the bottom of this function and wipe the name being asked about. */
    if (!deleteplayer || playernum == -1)
    {
      createmenuitem(btnlabel(VBTN_CANCEL, TXT_BACK), 0, 0, 16, 1.0f, 1.0f, 1.0f, 1.0f);
      setmenuitem(MO_PADBUTTON, VBTN_CANCEL);
      setmenuitem(MO_NOSEL);
    }

    if (playernum == -1)
    {
      count = 128;
      createmenuitem("", 64, count, 32, 0.25f, 0.25f, 0.25f, 1.0f);
      setmenuitem(MO_SET, &playernum, 0);
      setmenuitem(MO_HOTKEY, SCAN_1);
      count += 40;
      createmenuitem("", 64, count, 32, 0.25f, 0.25f, 0.25f, 1.0f);
      setmenuitem(MO_SET, &playernum, 1);
      setmenuitem(MO_HOTKEY, SCAN_2);
      count += 40;
      createmenuitem("", 64, count, 32, 0.25f, 0.25f, 0.25f, 1.0f);
      setmenuitem(MO_SET, &playernum, 2);
      setmenuitem(MO_HOTKEY, SCAN_3);
      count += 40;
      createmenuitem("", 64, count, 32, 0.25f, 0.25f, 0.25f, 1.0f);
      setmenuitem(MO_SET, &playernum, 3);
      setmenuitem(MO_HOTKEY, SCAN_4);
      count += 40;
      createmenuitem("", 64, count, 32, 0.25f, 0.25f, 0.25f, 1.0f);
      setmenuitem(MO_SET, &playernum, 4);
      setmenuitem(MO_HOTKEY, SCAN_5);
      count += 40;
      createmenuitem("", 64, count, 32, 0.25f, 0.25f, 0.25f, 1.0f);
      setmenuitem(MO_SET, &playernum, 5);
      setmenuitem(MO_HOTKEY, SCAN_6);
      count += 40;

      count += 16;
      createmenuitem(btnlabel(VBTN_SELECT, TXT_DELETE_PLAYER), 64, count, 16, 1.0f, 1.0f, 1.0f, 1.0f);
      setmenuitem(MO_TOGGLE, &deleteplayer);
      setmenuitem(MO_PADBUTTON, VBTN_SELECT);
      setmenuitem(MO_NOSEL);
    }
    else if (!deleteplayer)
    {
      count = 128 + playernum * 40 - 16;
      createmenuitem("                    ", 96, count, 16, 1.0f, 1.0f, 1.0f, 1.0f);
      setmenuitem(MO_STRINGINPUT, player[playernum].name);
      if (player[playernum].name[0] != 0)
      {
        createmenuitem(btnlabel(VBTN_START, TXT_CREATE), 432, count + 16, 16, 1.0f, 1.0f, 1.0f, 1.0f);
        setmenuitem(MO_HOTKEY, SCAN_C);
        setmenuitem(MO_PADBUTTON, VBTN_START);
        setmenuitem(MO_NOSEL);
      }
    }
#ifdef __vita__
    else if (player[playernum].name[0] != 0)
    {
      /* Touch answers for the delete question, laid out like the hint they
         replace; the pad answers further down stay Start/Select. */
      createmenuitem(btnlabel(VBTN_SELECT, TXT_CANCEL), (304 | TEXT_END), 96, 16, 1.0f, 1.0f, 1.0f, 1.0f);
      setmenuitem(MO_NOSEL);
      createmenuitem(btnlabel(VBTN_START, "Confirm"), 336, 96, 16, 1.0f, 1.0f, 1.0f, 1.0f);
      setmenuitem(MO_NOSEL);
    }
#endif

    /* Vita: picking an empty slot drops straight into the arcade name entry.
       Only once per visit, so that after Start accepts the name the d-pad can
       move the selection on to Create. */
    if (playernum != -1 && !deleteplayer && !nameentrystarted && player[playernum].name[0] == 0)
    {
      nameentrystarted = 1;
      menuitem[1].active = 1;
    }

    checksystemmessages();
    checkkeyboard();
    checkmouse();
    checkjoystick();
    /* While the name field is open it reads the pad itself - Up and Down cycle
       the letter under the caret, Left and Right move it - so the menu must
       not walk the list at the same time.  The same goes for the delete
       question: Start answers it and must not also activate Back. */
    if (namefieldopen() || (deleteplayer && playernum != -1))
    {
      nameentrystarted = 1;
      joystickmenu = 0;
    }
    namewasopen  = namefieldopen();
    waslist      = (playernum == -1);
    launchplayer = 0;
    checkmenuitems();
    joystickmenu = 1;

    updateogg();
    checkmusic();
    game.songnum = 8;
    soundsimulation(view.position, view.orientation);

    if (waslist && playernum != -1)
      pickedempty = (player[playernum].name[0] == 0);
    else if (playernum == -1)
      pickedempty = 0;

    if (playernum != -1)
    {
      /* Picking an existing player goes straight into its game menu, as it
         always has: arm the launch on the pick frame, run it after the
         swap below. */
      if (waslist && !deleteplayer && player[playernum].name[0] != 0)
        launchplayer = 1;
      /* Tapping Back while the name field is open cancels the entry (same
         as the cancel button) instead of leaving the player menu with the
         typed name kept. */
      else if (namewasopen && menuitem[0].active)
      {
        menuitem[0].active = 0;
        menuitem[1].active = 0;
        menuitem[2].active = 0;
        player[playernum].name[0] = 0;
        playernum              = -1;
      }
      /* Accepting (Start) finishes the entry right there: an empty name
         cancels back to the player list, a real name arms the launch. */
      else if (namewasopen && !namefieldopen())
      {
        if (player[playernum].name[0] == 0)
          playernum = -1;
        else
          launchplayer = 1;
      }
      /* Tapping Create (or pressing Start on it with the field closed)
         launches the same way. */
      else if (!deleteplayer && numofmenuitems > 2 && menuitem[2].active)
      {
        launchplayer       = 1;
        menuitem[2].active = 0;
      }
    }

    setuptextdisplay();

    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    displaybackground(580);

    drawmenuitems();

    for (count = 0; count < 6; count++)
    {
      if (count != playernum || deleteplayer)
      {
        if (player[count].name[0] != 0)
        {
          count2 = (player[count].levelnum - 1) / 7 + 1;
          count3 = (player[count].levelnum - 1) % 7 + 1;
          if (count3 == 0)
            count3 = 1;

          if (!player[count].gamepassed)
          {
            drawtext("/i-/s", 64, 128 + count * 40, 16, 1.0f, 1.0f, 1.0f, 1.0f, count + 1, player[count].name);
            drawtext(TXT_PLAYER_INFO, 64, 128 + count * 40 + 16, 12, 1.0f, 1.0f, 1.0f, 1.0f, count2, count3,
                     player[count].numoflives, player[count].totalscore, player[count].highscore);
          }
          else
          {
            drawtext("/i-/s", 64, 128 + count * 40, 16, 1.0f, 1.0f, 0.0f, 1.0f, count + 1, player[count].name);
            drawtext(TXT_PLAYER_INFO, 64, 128 + count * 40 + 16, 12, 1.0f, 1.0f, 0.0f, 1.0f, count2, count3,
                     player[count].numoflives, player[count].totalscore, player[count].highscore);
          }
          if (count == playernum && deleteplayer)
          {
            drawtext("/i-/s", 64, 128 + count * 40, 16, 1.0f, 0.0f, 0.0f, 1.0f, count + 1, player[count].name);
            drawtext(TXT_PLAYER_INFO, 64, 128 + count * 40 + 16, 12, 1.0f, 0.0f, 0.0f, 1.0f, count2, count3,
                     player[count].numoflives, player[count].totalscore, player[count].highscore);
          }
        }
        else
          drawtext(TXT_NEW_PLAYER, 64, 128 + count * 40, 16, 1.0f, 1.0f, 1.0f, 1.0f, count + 1);
      }
      else
        drawtext("/i-", 64, 128 + count * 40, 16, 1.0f, 1.0f, 1.0f, 1.0f, count + 1);
    }

    if (playernum == -1)
      drawtext(deleteplayer ? TXT_CHOOSE_PLAYER_DELETE : TXT_CHOOSE_PLAYER, (320 | TEXT_CENTER), 64, 16, 1.0f, 1.0f,
               1.0f, 1.0f);
    else
    {
      if (!deleteplayer || player[playernum].name[0] == 0)
        drawtext(TXT_ENTER_NAME, (320 | TEXT_CENTER), 64, 16, 1.0f, 1.0f, 1.0f, 1.0f);
      else
      {
#ifdef __vita__
        /* Pad answer instead of the keyboard one; the two buttons are the
           Cancel/Confirm items under the question. */
        drawtext(TXT_DELETE_VITA, (320 | TEXT_CENTER), 64, 16, 1.0f, 1.0f, 1.0f, 1.0f, player[playernum].name);
#else
        drawtext(TXT_DELETE_Y_N, (320 | TEXT_CENTER), 64, 16, 1.0f, 1.0f, 1.0f, 1.0f, player[playernum].name);
#endif
      }
    }

#ifdef __vita__
    /* Button hints.  The name editor keeps its bottom legend.  (The delete
       question's Cancel/Confirm are real items under the question text, so
       they can be tapped.)  The glyphs live in the port's font00, not the
       data font that drawmenuitems() may have left selected. */
    font.texturenum = 0;
    if (namefieldopen())
      drawtext("/s", (320 | TEXT_CENTER), 464, 16, 1.0f, 1.0f, 1.0f, 1.0f, TXT_HINT_NAMEENTRY);
#endif

    drawmousecursor(768 + font.cursornum, mouse.x, mouse.y, 16, 1.0f, 1.0f, 1.0f, 1.0f);

#if defined(PC_GLES)
    eglSwapBuffers(eglDisplay, eglSurface);
#else
    SDL_GL_SwapWindow(globalwindow);
#endif

    if (deleteplayer && playernum != -1)
    {
      if (player[playernum].name[0] == 0)
      {
        deleteplayer = 0;
        deletewait   = 0;
      }
#ifdef __vita__
      else if (deletewait == 0)
        /* The Start press that picked the slot must not also answer the
           question it opens, so the first frame only arms it. */
        deletewait = 1;
      else if (menuitem[0].active)
        deleteanswer(0);
      else if (menuitem[1].active)
        deleteanswer(1);
      else if (control[0].joysticknum != -1)
      {
        if (padpressed(control[0].joysticknum, control[0].button[8]))
          deleteanswer(1);
        else if (joystick[control[0].joysticknum].numofbuttons > 10
                 && padpressed(control[0].joysticknum, VBTN_SELECT))
          deleteanswer(0);
      }
#else
      else
      {
#ifdef GERMAN
        if (keyboard[SCAN_J] || keyboard[SCAN_A])
#else
        if (keyboard[SCAN_Y] || keyboard[SCAN_A])
#endif
          deleteanswer(1);
        if (keyboard[SCAN_N] || keyboard[SCAN_ESC])
          deleteanswer(0);
      }
#endif
    }
    else
      deletewait = 0;

    if (launchplayer && playernum != -1)
    {
      playerstartmenu();

      joymenunum = 0;

      playernum = -1;
    }

  }

  /* Discard an unconfirmed new-player draft only: a slot that already had
     a name when picked must never be blanked by leaving this screen. */
  if (playernum != -1 && pickedempty)
    player[playernum].name[0] = 0;

  resetmenuitems();
}

void saveplayers(void)
{
  int count;
  int version;
  FILE *fp;
  char path[PATH_MAX];

  player[playernum].levelnum   = game.levelnum;
  player[playernum].totalscore = game.totalscore;
  player[playernum].numoflives = game.numoflives;
  if (player[playernum].highscore < player[playernum].totalscore)
    player[playernum].highscore = player[playernum].totalscore;

  if (player[playernum].levelnum == 35)
  {
    if (player[playernum].difficulty == 1 || player[playernum].difficulty == 2)
      player[playernum].unlock[0] = 1;
    if (player[playernum].difficulty == 2)
      player[playernum].unlock[1] = 1;
    if (player[playernum].difficulty == 3)
      player[playernum].unlock[2] = 1;
    if (player[playernum].difficulty == 4)
      player[playernum].unlock[3] = 1;
    player[playernum].levelnum   = 0;
    player[playernum].totalscore = 0;
    player[playernum].numoflives = 5;
    player[playernum].gamepassed = 1;
  }

  if ((fp = fopen(userpath(path, "gish.pla"), "wb")) != NULL)
  {
    version = 3;
    fwrite2(&version, 4, 1, fp);
    for (count = 0; count < 8; count++)
    {
      fwrite2(player[count].name, 1, 32, fp);
      fwrite2(&player[count].levelnum, 4, 1, fp);
      fwrite2(&player[count].numoflives, 4, 1, fp);
      fwrite2(&player[count].totalscore, 4, 1, fp);
      fwrite2(&player[count].difficulty, 4, 1, fp);
      fwrite2(&player[count].gamepassed, 4, 1, fp);
      fwrite2(&player[count].highscore, 4, 1, fp);
      fwrite2(player[count].unlock, 4, 16, fp);
    }
    fclose(fp);
  }
  else
  {
    printf("cant open %s\n", userpath(path, "gish.pla"));
  }
}

void loadplayers(void)
{
  int count;
  int version;
  FILE *fp;
  char path[PATH_MAX];

  if ((fp = fopen(userpath(path, "gish.pla"), "rb")) != NULL)
  {
    fread2(&version, 4, 1, fp);
    if (version == 2)
    {
      for (count = 0; count < 8; count++)
      {
        fread2(player[count].name, 1, 32, fp);
        fread2(&player[count].levelnum, 4, 1, fp);
        fread2(&player[count].numoflives, 4, 1, fp);
        fread2(&player[count].totalscore, 4, 1, fp);
        player[count].difficulty = 1;
        fread2(&player[count].gamepassed, 4, 1, fp);
        fread2(&player[count].highscore, 4, 1, fp);
        fread2(player[count].unlock, 4, 16, fp);
      }
    }
    if (version == 3)
    {
      for (count = 0; count < 8; count++)
      {
        fread2(player[count].name, 1, 32, fp);
        fread2(&player[count].levelnum, 4, 1, fp);
        fread2(&player[count].numoflives, 4, 1, fp);
        fread2(&player[count].totalscore, 4, 1, fp);
        fread2(&player[count].difficulty, 4, 1, fp);
        fread2(&player[count].gamepassed, 4, 1, fp);
        fread2(&player[count].highscore, 4, 1, fp);
        fread2(player[count].unlock, 4, 16, fp);
        if (cache_fix)
        {
          player[count].unlock[0] = 1;
          player[count].unlock[1] = 1;
          player[count].unlock[2] = 1;
          player[count].unlock[3] = 1;
        }
      }
    }
    fclose(fp);
  }
}

void playerstartmenu(void)
{
  int count, count2, count3;
  int itemcontinue, itemreset, itemcollect, itemplayroom, itemreplay, itemcustom;

  if (playernum == -1)
  {
    return;
  }

  resetmenuitems();

  joymenunum = 1;

  while (!menuitem[0].active && !windowinfo.shutdown)
  {
    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    numofmenuitems = 0;
    createmenuitem(btnlabel(VBTN_CANCEL, TXT_BACK), 0, 0, 16, 1.0f, 1.0f, 1.0f, 1.0f);
    setmenuitem(MO_PADBUTTON, VBTN_CANCEL);
    setmenuitem(MO_NOSEL);

    /* PC v1.6 order and wording: Continue Game / Reset Game, Collection Game,
       Play Room, View Replays, Custom Levels.  The row indices are remembered
       rather than hard coded because the first row only exists once a game is
       under way. */
    itemcontinue = -1;
    itemreset    = -1;
    itemcollect  = -1;
    itemplayroom = -1;
    itemreplay   = -1;
    itemcustom   = -1;

    count = 352;
    if (player[playernum].levelnum > 0)
    {
      itemcontinue = numofmenuitems;
      createmenuitem(TXT_CONTINUE_GAME, 48, count, 16, 1.0f, 1.0f, 1.0f, 1.0f);
      setmenuitem(MO_HOTKEY, SCAN_C);
      count += 16;

      itemreset = numofmenuitems;
      createmenuitem(TXT_RESET_GAME, 48, count, 16, 1.0f, 1.0f, 1.0f, 1.0f);
      setmenuitem(MO_HOTKEY, SCAN_N);
      count += 16;
    }
    else
    {
      itemreset = numofmenuitems;
      createmenuitem(TXT_NEW_GAME, 48, count, 16, 1.0f, 1.0f, 1.0f, 1.0f);
      setmenuitem(MO_HOTKEY, SCAN_N);
      count += 16;
    }

    itemcollect = numofmenuitems;
    createmenuitem(TXT_COLLECTION_GAME, 48, count, 16, 1.0f, 1.0f, 1.0f, 1.0f);
    setmenuitem(MO_HOTKEY, SCAN_O);
    count += 16;

    itemplayroom = numofmenuitems;
    createmenuitem(TXT_PLAY_ROOM, 48, count, 16, 1.0f, 1.0f, 1.0f, 1.0f);
    setmenuitem(MO_HOTKEY, SCAN_P);
    count += 16;

    itemreplay = numofmenuitems;
    createmenuitem(TXT_VIEW_REPLAYS, 48, count, 16, 1.0f, 1.0f, 1.0f, 1.0f);
    setmenuitem(MO_HOTKEY, SCAN_R);
    count += 16;

    itemcustom = numofmenuitems;
    createmenuitem(TXT_CUSTOM_LEVELS, 48, count, 16, 1.0f, 1.0f, 1.0f, 1.0f);
    setmenuitem(MO_HOTKEY, SCAN_U);
    count += 16;

    checksystemmessages();
    checkkeyboard();
    checkmouse();
    checkjoystick();
    checkmenuitems();

    updateogg();
    checkmusic();
    game.songnum = 8;
    soundsimulation(view.position, view.orientation);

    setuptextdisplay();

    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    displaybackground(620);

    count2 = (player[playernum].levelnum - 1) / 7 + 1;
    count3 = (player[playernum].levelnum - 1) % 7 + 1;
    if (count3 == 0)
      count3 = 1;

    if (!player[playernum].gamepassed)
    {
      drawtext(player[playernum].name, (320 | TEXT_CENTER), 304, 16, 1.0f, 1.0f, 1.0f, 1.0f);
      if (player[playernum].levelnum > 0)
      {
        drawtext(TXT_PLAYER_INFO, (320 | TEXT_CENTER), 320, 12, 1.0f, 1.0f, 1.0f, 1.0f, count2, count3,
                 player[playernum].numoflives, player[playernum].totalscore, player[playernum].highscore);
        if (player[playernum].difficulty == 0)
          drawtext(TXT_EASY, (320 | TEXT_CENTER), 332, 12, 1.0f, 1.0f, 1.0f, 1.0f);
        if (player[playernum].difficulty == 1)
          drawtext(TXT_NORMAL, (320 | TEXT_CENTER), 332, 12, 1.0f, 1.0f, 1.0f, 1.0f);
        if (player[playernum].difficulty == 2)
          drawtext(TXT_HARD, (320 | TEXT_CENTER), 332, 12, 1.0f, 1.0f, 1.0f, 1.0f);
        if (player[playernum].difficulty == 3)
          drawtext(TXT_LUDICROUS, (320 | TEXT_CENTER), 332, 12, 1.0f, 1.0f, 1.0f, 1.0f);
        if (player[playernum].difficulty == 4)
          drawtext(TXT_MINI_GISH, (320 | TEXT_CENTER), 332, 12, 1.0f, 1.0f, 1.0f, 1.0f);
      }
    }
    else
    {
      drawtext(player[playernum].name, (320 | TEXT_CENTER), 304, 16, 1.0f, 1.0f, 0.0f, 1.0f);
      if (player[playernum].levelnum > 0)
      {
        drawtext(TXT_PLAYER_INFO, (320 | TEXT_CENTER), 320, 12, 1.0f, 1.0f, 0.0f, 1.0f, count2, count3,
                 player[playernum].numoflives, player[playernum].totalscore, player[playernum].highscore);
        if (player[playernum].difficulty == 0)
          drawtext(TXT_EASY, (320 | TEXT_CENTER), 332, 12, 1.0f, 1.0f, 0.0f, 1.0f);
        if (player[playernum].difficulty == 1)
          drawtext(TXT_NORMAL, (320 | TEXT_CENTER), 332, 12, 1.0f, 1.0f, 0.0f, 1.0f);
        if (player[playernum].difficulty == 2)
          drawtext(TXT_HARD, (320 | TEXT_CENTER), 332, 12, 1.0f, 1.0f, 0.0f, 1.0f);
        if (player[playernum].difficulty == 3)
          drawtext(TXT_LUDICROUS, (320 | TEXT_CENTER), 332, 12, 1.0f, 1.0f, 0.0f, 1.0f);
        if (player[playernum].difficulty == 4)
          drawtext(TXT_MINI_GISH, (320 | TEXT_CENTER), 332, 12, 1.0f, 1.0f, 0.0f, 1.0f);
      }
    }
    drawmenuitems();

    drawmousecursor(768 + font.cursornum, mouse.x, mouse.y, 16, 1.0f, 1.0f, 1.0f, 1.0f);

#if defined(PC_GLES)
    eglSwapBuffers(eglDisplay, eglSurface);
#else
    SDL_GL_SwapWindow(globalwindow);
#endif

    if (itemcontinue != -1 && menuitem[itemcontinue].active)
    {
      /* Continue Game: the save already holds level, score, difficulty and
         lives, so the game simply picks them up. */
      game.levelnum   = player[playernum].levelnum;
      game.totalscore = player[playernum].totalscore;
      game.difficulty = player[playernum].difficulty;
      game.numoflives = player[playernum].numoflives;

      game.songnum = -1;
      checkmusic();

      pregamemenu();

      player[playernum].levelnum   = game.levelnum;
      player[playernum].totalscore = game.totalscore;
      player[playernum].numoflives = game.numoflives;
      if (player[playernum].highscore < player[playernum].totalscore)
        player[playernum].highscore = player[playernum].totalscore;

      if (player[playernum].levelnum == 35)
      {
        if (player[playernum].difficulty == 1 || player[playernum].difficulty == 2)
          player[playernum].unlock[0] = 1;
        if (player[playernum].difficulty == 2)
          player[playernum].unlock[1] = 1;
        if (player[playernum].difficulty == 3)
          player[playernum].unlock[2] = 1;
        if (player[playernum].difficulty == 4)
          player[playernum].unlock[3] = 1;
        player[playernum].levelnum   = 0;
        player[playernum].totalscore = 0;
        player[playernum].numoflives = 5;
        player[playernum].gamepassed = 1;
      }
    }
    if (menuitem[itemcollect].active)
    {
      collectionmenu();
    }
    if (menuitem[itemreset].active)
    {
      playerdifficultymenu();
      if (game.difficulty == -1)
      {
        game.difficulty = 0;
        goto newgamebypass2;
      }

      player[playernum].difficulty = game.difficulty;

      game.levelnum   = 1;
      game.totalscore = 0;
      game.numoflives = 5;
      if (player[playernum].difficulty == 3)
      {
        game.numoflives = 0;
        game.turbomode  = 1;
      }

      storyscreen();

      game.songnum = -1;
      checkmusic();

      pregamemenu();

      player[playernum].levelnum   = game.levelnum;
      player[playernum].totalscore = game.totalscore;
      player[playernum].numoflives = game.numoflives;
      if (player[playernum].highscore < player[playernum].totalscore)
        player[playernum].highscore = player[playernum].totalscore;

      if (player[playernum].levelnum == 35)
      {
        if (player[playernum].difficulty == 1 || player[playernum].difficulty == 2)
          player[playernum].unlock[0] = 1;
        if (player[playernum].difficulty == 2)
          player[playernum].unlock[1] = 1;
        if (player[playernum].difficulty == 3)
          player[playernum].unlock[2] = 1;
        if (player[playernum].difficulty == 4)
          player[playernum].unlock[3] = 1;
        player[playernum].levelnum   = 0;
        player[playernum].totalscore = 0;
        player[playernum].numoflives = 5;
        player[playernum].gamepassed = 1;
      }

      // game.difficulty=0;

      // menuitem[0].active=1;

    newgamebypass2:;
    }
    if (menuitem[itemplayroom].active)
    {
      game.songnum = -1;
      checkmusic();

      game.editing  = 0;
      game.levelnum = 0;
      loadlevel("playroom.lvl");
      gameloop();

      /* gameloop() leaves game.exit set, which makes soundsimulation() hold
         this menu's music at zero gain. */
      game.exit = GAMEEXIT_NONE;
    }
    if (menuitem[itemreplay].active)
    {
      /* The menu theme plays straight through this screen.  It used to be
         stopped here, which left the list silent until it was restarted on
         exit - and restarting is audible. */
      replaymenu();
    }
    if (menuitem[itemcustom].active)
    {
      custommenu();
    }
  }

  resetmenuitems();
}

void playerdifficultymenu(void)
{
  int count;

  resetmenuitems();

  joymenunum = 1;

  while (!menuitem[0].active && !menuitem[1].active && !menuitem[2].active && !menuitem[3].active && !menuitem[4].active
         && !menuitem[5].active && !windowinfo.shutdown)
  {
    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    numofmenuitems = 0;
    createmenuitem(btnlabel(VBTN_CANCEL, TXT_CANCEL), 0, 0, 16, 1.0f, 1.0f, 1.0f, 1.0f);
    setmenuitem(MO_PADBUTTON, VBTN_CANCEL);
    setmenuitem(MO_NOSEL);
    count = 352;
    createmenuitem(TXT_EASY, 48, count, 16, 1.0f, 1.0f, 1.0f, 1.0f);
    setmenuitem(MO_HOTKEY, SCAN_E);
    count += 16;
    createmenuitem(TXT_NORMAL, 48, count, 16, 1.0f, 1.0f, 1.0f, 1.0f);
    setmenuitem(MO_HOTKEY, SCAN_N);
    count += 16;
    createmenuitem(TXT_HARD, 48, count, 16, 1.0f, 1.0f, 1.0f, 1.0f);
    setmenuitem(MO_HOTKEY, SCAN_H);
    count += 16;
    if (player[playernum].unlock[1])
    {
      createmenuitem(TXT_LUDICROUS, 48, count, 16, 1.0f, 1.0f, 1.0f, 1.0f);
      setmenuitem(MO_HOTKEY, SCAN_L);
      count += 16;
      if (player[playernum].unlock[2])
      {
        createmenuitem(TXT_MINI_GISH, 48, count, 16, 1.0f, 1.0f, 1.0f, 1.0f);
        setmenuitem(MO_HOTKEY, SCAN_M);
        count += 16;
      }
    }

    checksystemmessages();
    checkkeyboard();
    checkmouse();
    checkjoystick();
    checkmenuitems();

    updateogg();
    checkmusic();
    game.songnum = 8;
    soundsimulation(view.position, view.orientation);

    setuptextdisplay();

    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    displaybackground(620);

    if (!player[playernum].gamepassed)
      drawtext(player[playernum].name, (320 | TEXT_CENTER), 304, 16, 1.0f, 1.0f, 1.0f, 1.0f);
    else
      drawtext(player[playernum].name, (320 | TEXT_CENTER), 304, 16, 1.0f, 1.0f, 0.0f, 1.0f);

    drawtext(TXT_SELECT_DIFFICULTY, 48, 336, 16, 1.0f, 1.0f, 1.0f, 1.0f);

    /* PC v1.6 prints a one line explanation beside every row; Mini Gish has
       none there either.  The unlocked rows only get theirs when they are
       actually on screen. */
    drawtext(TXT_DIFF_EASY, 208, 352, 12, 1.0f, 1.0f, 1.0f, 1.0f);
    drawtext(TXT_DIFF_NORMAL, 208, 368, 12, 1.0f, 1.0f, 1.0f, 1.0f);
    drawtext(TXT_DIFF_HARD, 208, 384, 12, 1.0f, 1.0f, 1.0f, 1.0f);
    if (player[playernum].unlock[1])
      drawtext(TXT_DIFF_LUDICROUS, 208, 400, 12, 1.0f, 1.0f, 1.0f, 1.0f);

    drawmenuitems();

    drawmousecursor(768 + font.cursornum, mouse.x, mouse.y, 16, 1.0f, 1.0f, 1.0f, 1.0f);

#if defined(PC_GLES)
    eglSwapBuffers(eglDisplay, eglSurface);
#else
    SDL_GL_SwapWindow(globalwindow);
#endif

    if (menuitem[0].active)
      game.difficulty = -1;
    if (menuitem[1].active)
      game.difficulty = 0;
    if (menuitem[2].active)
      game.difficulty = 1;
    if (menuitem[3].active)
      game.difficulty = 2;
    if (menuitem[4].active)
      game.difficulty = 3;
    if (menuitem[5].active)
      game.difficulty = 4;
  }

  resetmenuitems();
}

void collectionmenu(void)
{
  int count;

  resetmenuitems();

  joymenunum = 1;

  while (!menuitem[0].active && !windowinfo.shutdown)
  {
    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    numofmenuitems = 0;
    createmenuitem(btnlabel(VBTN_CANCEL, TXT_BACK), 0, 0, 16, 1.0f, 1.0f, 1.0f, 1.0f);
    setmenuitem(MO_PADBUTTON, VBTN_CANCEL);
    setmenuitem(MO_NOSEL);

    count = 320;
    createmenuitem(TXT_LEVEL " 1", 64, count, 16, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 16;
    createmenuitem(TXT_LEVEL " 2", 64, count, 16, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 16;
    createmenuitem(TXT_LEVEL " 3", 64, count, 16, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 16;
    createmenuitem(TXT_LEVEL " 4", 64, count, 16, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 16;
    createmenuitem(TXT_LEVEL " 5", 64, count, 16, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 16;
    createmenuitem(TXT_LEVEL " 6", 64, count, 16, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 16;
    createmenuitem(TXT_LEVEL " 7", 64, count, 16, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 16;
    createmenuitem(TXT_LEVEL " 8", 64, count, 16, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 16;

    count = 320;
    createmenuitem(TXT_LEVEL " 9", 240, count, 16, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 16;
    createmenuitem(TXT_LEVEL " 10", 240, count, 16, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 16;
    createmenuitem(TXT_LEVEL " 11", 240, count, 16, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 16;
    createmenuitem(TXT_LEVEL " 12", 240, count, 16, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 16;
    createmenuitem(TXT_LEVEL " 13", 240, count, 16, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 16;
    createmenuitem(TXT_LEVEL " 14", 240, count, 16, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 16;
    createmenuitem(TXT_LEVEL " 15", 240, count, 16, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 16;
    createmenuitem(TXT_LEVEL " 16", 240, count, 16, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 16;

    count = 320;
    createmenuitem(TXT_LEVEL " 17", 416, count, 16, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 16;
    createmenuitem(TXT_LEVEL " 18", 416, count, 16, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 16;
    createmenuitem(TXT_LEVEL " 19", 416, count, 16, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 16;
    createmenuitem(TXT_LEVEL " 20", 416, count, 16, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 16;
    createmenuitem(TXT_LEVEL " 21", 416, count, 16, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 16;
    createmenuitem(TXT_LEVEL " 22", 416, count, 16, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 16;
    createmenuitem(TXT_LEVEL " 23", 416, count, 16, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 16;
    createmenuitem(TXT_HIGH_SCORE, 416, count, 16, 1.0f, 1.0f, 1.0f, 1.0f);
    setmenuitem(MO_HOTKEY, SCAN_H);
    count += 16;

    checksystemmessages();
    checkkeyboard();
    checkmouse();
    checkjoystick();
    checkmenuitems();

    updateogg();
    checkmusic();
    game.songnum = 8;
    soundsimulation(view.position, view.orientation);

    setuptextdisplay();

    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    displaybackground(620);

    drawtext(TXT_COLLECTION_MODE, (320 | TEXT_CENTER), 304, 16, 1.0f, 1.0f, 1.0f, 1.0f);

    drawmenuitems();

    drawmousecursor(768 + font.cursornum, mouse.x, mouse.y, 16, 1.0f, 1.0f, 1.0f, 1.0f);

#if defined(PC_GLES)
    eglSwapBuffers(eglDisplay, eglSurface);
#else
    SDL_GL_SwapWindow(globalwindow);
#endif

    for (count = 1; count < 24; count++)
      if (menuitem[count].active)
      {
        game.songnum = -1;
        checkmusic();

        game.editing  = 0;
        game.levelnum = 0;

        loadcollectionlevel(count);

        gameloop();

        if (!game.playreplay)
          if (game.exit == GAMEEXIT_WON)
            highscoremenu(count);

        game.exit = GAMEEXIT_NONE;

        joymenunum = count;
      }
    if (menuitem[24].active)
    {
      game.exit = GAMEEXIT_DIED;
      highscoremenu(1);
    }
  }

  resetmenuitems();
}

void singlelevelmenu(void)
{
  int count;

  resetmenuitems();

  joymenunum = 1;

  while (!menuitem[0].active && !windowinfo.shutdown)
  {
    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    numofmenuitems = 0;
    createmenuitem(btnlabel(VBTN_CANCEL, TXT_BACK), 0, 0, 16, 1.0f, 1.0f, 1.0f, 1.0f);
    setmenuitem(MO_PADBUTTON, VBTN_CANCEL);
    setmenuitem(MO_NOSEL);

    count = 320;
    createmenuitem(TXT_LEVEL " 1-1", 64, count, 12, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 12;
    createmenuitem(TXT_LEVEL " 1-2", 64, count, 12, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 12;
    createmenuitem(TXT_LEVEL " 1-3", 64, count, 12, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 12;
    createmenuitem(TXT_LEVEL " 1-4", 64, count, 12, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 12;
    createmenuitem(TXT_LEVEL " 1-5", 64, count, 12, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 12;
    createmenuitem(TXT_LEVEL " 1-6", 64, count, 12, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 12;
    createmenuitem(TXT_LEVEL " 1-7", 64, count, 12, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 12;
    createmenuitem(TXT_LEVEL " 2-1", 64, count, 12, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 12;
    createmenuitem(TXT_LEVEL " 2-2", 64, count, 12, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 12;

    count = 320;
    createmenuitem(TXT_LEVEL " 2-3", 192, count, 12, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 12;
    createmenuitem(TXT_LEVEL " 2-4", 192, count, 12, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 12;
    createmenuitem(TXT_LEVEL " 2-5", 192, count, 12, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 12;
    createmenuitem(TXT_LEVEL " 2-6", 192, count, 12, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 12;
    createmenuitem(TXT_LEVEL " 2-7", 192, count, 12, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 12;
    createmenuitem(TXT_LEVEL " 3-1", 192, count, 12, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 12;
    createmenuitem(TXT_LEVEL " 3-2", 192, count, 12, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 12;
    createmenuitem(TXT_LEVEL " 3-3", 192, count, 12, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 12;
    createmenuitem(TXT_LEVEL " 3-4", 192, count, 12, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 12;

    count = 320;
    createmenuitem(TXT_LEVEL " 3-5", 320, count, 12, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 12;
    createmenuitem(TXT_LEVEL " 3-6", 320, count, 12, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 12;
    createmenuitem(TXT_LEVEL " 3-7", 320, count, 12, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 12;
    createmenuitem(TXT_LEVEL " 4-1", 320, count, 12, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 12;
    createmenuitem(TXT_LEVEL " 4-2", 320, count, 12, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 12;
    createmenuitem(TXT_LEVEL " 4-3", 320, count, 12, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 12;
    createmenuitem(TXT_LEVEL " 4-4", 320, count, 12, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 12;
    createmenuitem(TXT_LEVEL " 4-5", 320, count, 12, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 12;
    createmenuitem(TXT_LEVEL " 4-6", 320, count, 12, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 12;

    count = 320;
    createmenuitem(TXT_LEVEL " 4-7", 448, count, 12, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 12;
    createmenuitem(TXT_LEVEL " 5-1", 448, count, 12, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 12;
    createmenuitem(TXT_LEVEL " 5-2", 448, count, 12, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 12;
    createmenuitem(TXT_LEVEL " 5-3", 448, count, 12, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 12;
    createmenuitem(TXT_LEVEL " 5-4", 448, count, 12, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 12;
    createmenuitem(TXT_LEVEL " 5-5", 448, count, 12, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 12;
    createmenuitem(TXT_LEVEL " 5-6", 448, count, 12, 1.0f, 1.0f, 1.0f, 1.0f);
    count += 12;

    checksystemmessages();
    checkkeyboard();
    checkmouse();
    checkjoystick();
    checkmenuitems();

    updateogg();
    checkmusic();
    game.songnum = 8;
    soundsimulation(view.position, view.orientation);

    setuptextdisplay();

    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    displaybackground(620);

    drawtext(TXT_SINGLE_LEVEL, (320 | TEXT_CENTER), 304, 16, 1.0f, 1.0f, 1.0f, 1.0f);

    drawmenuitems();

    drawmousecursor(768 + font.cursornum, mouse.x, mouse.y, 16, 1.0f, 1.0f, 1.0f, 1.0f);

#if defined(PC_GLES)
    eglSwapBuffers(eglDisplay, eglSurface);
#else
    SDL_GL_SwapWindow(globalwindow);
#endif

    for (count = 1; count <= 34; count++)
      if (menuitem[count].active)
      {
        game.songnum = -1;
        checkmusic();

        game.editing  = 0;
        game.levelnum = 0;

        loadstorylevel(count);

        gameloop();

        savereplay(count + 100);

        game.exit = GAMEEXIT_NONE;

        joymenunum = count;
      }
  }

  resetmenuitems();
}
