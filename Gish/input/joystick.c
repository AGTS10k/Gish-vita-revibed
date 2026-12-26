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

#include "../input/joystick.h"

#include "../config.h"
#include "../game/config.h"

#include <string.h>

#ifdef __vita__
#include <psp2/ctrl.h>
#endif

int numofjoysticks;
SDL_Joystick *joy[16];

/* Stick deflection that still counts as centred. 5000/32767 = 15.3%; the
   original 10000 (30.5%) made the stick feel unresponsive near centre. */
#define JOYSTICK_DEADZONE 5000

int joystickenabled;
int joystickused;

_joystick joystick[16];
_prevjoystick prevjoystick[16];

#ifdef __vita__
/* Vita port (PS TV): SDL's Vita driver enumerates paired controllers only
   once, in VITA_JoystickInit, and its Detect callback is a no-op, so a pad
   paired after launch never appears. The Controls menu calls this to
   re-enumerate when the paired-controller count changes. The handheld Vita
   always reports one controller, so this never fires there. */
void checkjoystickhotplug(void)
{
  static Uint32 lastcheck;
  Uint32 now;
  SceCtrlPortInfo info;
  int count, expected;

  if (!config.joystick || !SDL_WasInit(SDL_INIT_JOYSTICK))
    return;

  now = SDL_GetTicks();
  if (lastcheck && now - lastcheck < 500)
    return;
  lastcheck = now;

  if (sceCtrlGetControllerPortInfo(&info) < 0)
    return;

  expected = 1;
  for (count = 2; count <= 4; count++)
    if (info.port[count] != SCE_CTRL_TYPE_UNPAIRED)
      expected++;
  if (expected == numofjoysticks)
    return;

  /* Re-enumerate: quitting the joystick subsystem closes every open pad,
     so joy[] is rebuilt below. Mirrors the one-time enumeration in main.c. */
  SDL_QuitSubSystem(SDL_INIT_JOYSTICK);
  SDL_InitSubSystem(SDL_INIT_JOYSTICK);
  SDL_JoystickEventState(SDL_IGNORE);

  memset(joy, 0, sizeof(joy));
  memset(joystick, 0, sizeof(joystick));
  numofjoysticks = SDL_NumJoysticks();
  for (count = 0; count < numofjoysticks && count < 16; count++)
  {
    const char *temp;

    joy[count] = SDL_JoystickOpen(count);
    if (!joy[count])
      continue;
    temp = SDL_JoystickName(joy[count]);
    if (temp)
      strcpy(joystick[count].name, temp);
    joystick[count].numofbuttons = SDL_JoystickNumButtons(joy[count]);
    joystick[count].numofhats    = SDL_JoystickNumHats(joy[count]);
  }

  /* Baseline prevjoystick on the freshly opened pads, so a button held
     while connecting does not read as a fresh press this frame. */
  SDL_JoystickUpdate();
  for (count = 0; count < 16; count++)
  {
    if (count < numofjoysticks)
      memcpy(&prevjoystick[count], &joystick[count], sizeof(joystick[0]));
    else
    {
      joy[count] = NULL;
      memset(&joystick[count], 0, sizeof(joystick[0]));
      memset(&prevjoystick[count], 0, sizeof(joystick[0]));
    }
  }
}
#else
void checkjoystickhotplug(void) {}
#endif

void checkjoystick(void)
{
  int count, count2;

  if (!config.joystick)
    return;

  for (count = 0; count < numofjoysticks; count++)
    memcpy(&prevjoystick[count], &joystick[count], sizeof(joystick[0]));

  SDL_JoystickUpdate();
  for (count = 0; count < numofjoysticks; count++)
    if (joy[count])
    {
      joystick[count].x = SDL_JoystickGetAxis(joy[count], 0);
      joystick[count].y = SDL_JoystickGetAxis(joy[count], 1);
      for (count2 = 0; count2 < joystick[count].numofbuttons; count2++)
        joystick[count].button[count2] = SDL_JoystickGetButton(joy[count], count2);

      joystick[count].axis[0] = 0.0f;
      joystick[count].axis[1] = 0.0f;
      if (joystick[count].x < -JOYSTICK_DEADZONE)
        joystick[count].axis[0] = -1.0f;
      if (joystick[count].x > JOYSTICK_DEADZONE)
        joystick[count].axis[0] = 1.0f;
      if (joystick[count].y < -JOYSTICK_DEADZONE)
        joystick[count].axis[1] = 1.0f;
      if (joystick[count].y > JOYSTICK_DEADZONE)
        joystick[count].axis[1] = -1.0f;

      if (joystick[count].numofhats > 0)
      {
        joystick[count].hat[0] = SDL_JoystickGetHat(joy[count], 0);
        if (joystick[count].hat[0] == SDL_HAT_UP || joystick[count].hat[0] == SDL_HAT_RIGHTUP
            || joystick[count].hat[0] == SDL_HAT_LEFTUP)
          joystick[count].axis[1] = 1.0f;
        if (joystick[count].hat[0] == SDL_HAT_DOWN || joystick[count].hat[0] == SDL_HAT_RIGHTDOWN
            || joystick[count].hat[0] == SDL_HAT_LEFTDOWN)
          joystick[count].axis[1] = -1.0f;
        if (joystick[count].hat[0] == SDL_HAT_LEFT || joystick[count].hat[0] == SDL_HAT_LEFTUP
            || joystick[count].hat[0] == SDL_HAT_LEFTDOWN)
          joystick[count].axis[0] = -1.0f;
        if (joystick[count].hat[0] == SDL_HAT_RIGHT || joystick[count].hat[0] == SDL_HAT_RIGHTUP
            || joystick[count].hat[0] == SDL_HAT_RIGHTDOWN)
          joystick[count].axis[0] = 1.0f;
      }
    }
}

/* Press edge for one physical button on one pad: 1 only on the frame it
   goes down, not while held.  Out-of-range pads/buttons read as not
   pressed, so callers may pass config indices (possibly -1) unchecked. */
int padpressed(int padnum, int btn)
{
  if (padnum < 0 || padnum >= numofjoysticks || btn < 0 || btn >= 32)
    return 0;
  return joystick[padnum].button[btn] && !prevjoystick[padnum].button[btn];
}
