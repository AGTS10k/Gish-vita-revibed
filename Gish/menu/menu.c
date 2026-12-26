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

#include "../menu/menu.h"

#include "../config.h"
#include "../game/english.h"
#include "../game/options.h"
#include "../input/joystick.h"
#include "../input/keyboard.h"
#include "../input/mouse.h"
#include "../video/opengl.h"
#include "../video/text.h"
#include "../video/texture.h"

#ifdef __vita__
#include <psp2/apputil.h>
#include <psp2/system_param.h>
#endif

#include <stdio.h>
#include <string.h>

int numofmenuitems;
_menuitem menuitem[MAXMENUITEMS];

int menuinputkeyboard = 0;
int menuinputselectpos;
int menuinputcursorpos;
int menuinputinsert;
char menuinput[256];
char menuinputtemp[256];

int joymenunum;
int joystickmenu = 1;

int currentmenuitem;

/* Set while a direction is being held.  The list steps on the press edge, so
   a second direction arriving before the first is released would step it
   again; this lock makes the next step wait for a full release. */
static int menudirlatch;

char keyboardlabel[323][16];

void checkmenuitems(void)
{
  int count, count2, count3;
  int navheld;

  for (count = 0; count < numofmenuitems; count++)
    if ((mouse.lmb && !prevmouse.lmb) || menuitem[count].repeat)
      menuitem[count].active = 0;

  font.cursornum = 0;

  for (count = 0; count < numofmenuitems; count++)
  {
    if (menuitem[count].highlight != 0)
    {
      menuitem[count].highlight = 1;

      if (mouse.x >= menuitem[count].x)
        if (mouse.x < menuitem[count].x + menuitem[count].sizex * menuitem[count].textsize)
          if (mouse.y >= menuitem[count].y)
            if (mouse.y < menuitem[count].y + menuitem[count].sizey * menuitem[count].textsize)
            {
              /* Unselectable items stay clickable but never take the bright
                 highlight: font1 (the highlight font) has no button glyphs. */
              menuitem[count].highlight = menuitem[count].nosel ? 1 : 2;
              if (mouse.lmb && !prevmouse.lmb)
                menuitem[count].active = 1;
              font.cursornum = menuitem[count].cursornum;
            }

      if (!menuinputkeyboard)
        if (keyboard[menuitem[count].hotkey] && (!prevkeyboard[menuitem[count].hotkey] || menuitem[count].repeat))
          menuitem[count].active = 1;

      /* Direct pad binding (Back/Cancel on the cancel button, Save on Start,
         page keys on L/R...).  Gated like navigation: while a caller has
         joystickmenu off (a rebind row is armed, a name field is open) these
         presses must not fire - Circle belongs to the mapper there, not to
         Back. */
      if (!menuinputkeyboard && joystickmenu && menuitem[count].padbutton != -1 && control[0].joysticknum != -1)
        if (joystick[control[0].joysticknum].button[menuitem[count].padbutton]
            && !prevjoystick[control[0].joysticknum].button[menuitem[count].padbutton])
          menuitem[count].active = 1;

      if (menuitem[count].type == 2 && *(int *)menuitem[count].inputpointer)
        menuitem[count].highlight = 3;

      if (menuitem[count].type == 3 && *(int *)menuitem[count].inputpointer == menuitem[count].value)
        menuitem[count].highlight = 3;

      if (menuitem[count].active)
        menuitem[count].highlight = 3;
      menuitem[count].prevhighlight = menuitem[count].highlight;
    }
  }

  if (joystickmenu)
    if (numofmenuitems > 0)
    {
      if (joymenunum < 0)
        joymenunum = numofmenuitems - 1;
      if (joymenunum >= numofmenuitems)
        joymenunum = 0;

      if (menuitem[joymenunum].highlight != 0 && !menuitem[joymenunum].nosel)
      {
#ifdef __vita__
        /* Confirm is the region-assigned face button (Cross/Circle by the
           system setting), read straight off player 1's pad; pad 0 stands
           in when player 1 has no pad assigned.  The old Enter-key and
           button[8] (Start) paths are retired on Vita: Start is the
           in-game pause button now, not a menu confirm. */
        {
          int padnum = control[0].joysticknum;

          if (padnum < 0 || padnum >= numofjoysticks)
            padnum = 0;
          if (padnum < numofjoysticks)
            if (joystick[padnum].button[menuconfirmbutton()] && !prevjoystick[padnum].button[menuconfirmbutton()])
              menuitem[joymenunum].active = 1;
        }
#else
        if (keyboard[SCAN_ENTER] && !prevkeyboard[SCAN_ENTER])
          menuitem[joymenunum].active = 1;

        if (control[0].joysticknum != -1)
          if (control[0].button[8] != -1)
            if (joystick[control[0].joysticknum].button[control[0].button[8]]
                && !prevjoystick[control[0].joysticknum].button[control[0].button[8]])
              menuitem[joymenunum].active = 1;
#endif
      }
      if (menuitem[joymenunum].highlight == 1 && !menuitem[joymenunum].nosel)
        menuitem[joymenunum].highlight = 2;

      count2 = 0;
      if (control[0].joysticknum != -1)
      {
        /* Both axes step the list: the stick's Y and the d-pad's Up/Down walk
           it one way, its X and the d-pad's Left/Right the other (Right and
           Down advance, Left and Up go back).  A menu is a single column, so
           nothing else competes for the horizontal axis and a pad user never
           has to remember which axis a particular screen listens to. */
        if (joystick[control[0].joysticknum].axis[1] >= 0.5f && prevjoystick[control[0].joysticknum].axis[1] < 0.5f)
          count2 = -1;
        if (joystick[control[0].joysticknum].axis[1] <= -0.5f && prevjoystick[control[0].joysticknum].axis[1] > -0.5f)
          count2 = 1;
        if (joystick[control[0].joysticknum].axis[0] >= 0.5f && prevjoystick[control[0].joysticknum].axis[0] < 0.5f)
          count2 = 1;
        if (joystick[control[0].joysticknum].axis[0] <= -0.5f && prevjoystick[control[0].joysticknum].axis[0] > -0.5f)
          count2 = -1;

        if (control[0].button[KEYALIAS_DOWN] != -1)
          if (joystick[control[0].joysticknum].button[control[0].button[KEYALIAS_DOWN]]
              && !prevjoystick[control[0].joysticknum].button[control[0].button[KEYALIAS_DOWN]])
            count2 = 1;
        if (control[0].button[KEYALIAS_UP] != -1)
          if (joystick[control[0].joysticknum].button[control[0].button[KEYALIAS_UP]]
              && !prevjoystick[control[0].joysticknum].button[control[0].button[KEYALIAS_UP]])
            count2 = -1;
        if (control[0].button[KEYALIAS_RIGHT] != -1)
          if (joystick[control[0].joysticknum].button[control[0].button[KEYALIAS_RIGHT]]
              && !prevjoystick[control[0].joysticknum].button[control[0].button[KEYALIAS_RIGHT]])
            count2 = 1;
        if (control[0].button[KEYALIAS_LEFT] != -1)
          if (joystick[control[0].joysticknum].button[control[0].button[KEYALIAS_LEFT]]
              && !prevjoystick[control[0].joysticknum].button[control[0].button[KEYALIAS_LEFT]])
            count2 = -1;
      }

      if (keyboard[control[0].key[KEYALIAS_UP]] && !prevkeyboard[control[0].key[KEYALIAS_UP]])
        count2 = -1;
      if (keyboard[control[0].key[KEYALIAS_DOWN]] && !prevkeyboard[control[0].key[KEYALIAS_DOWN]])
        count2 = 1;
      /* Left and Right step the list exactly like Up and Down.  They keep
         their old job of moving the caret while a text box is open, so they
         are skipped whenever menuinputkeyboard marks one as active. */
      if (!menuinputkeyboard)
      {
        if (keyboard[control[0].key[KEYALIAS_LEFT]] && !prevkeyboard[control[0].key[KEYALIAS_LEFT]])
          count2 = -1;
        if (keyboard[control[0].key[KEYALIAS_RIGHT]] && !prevkeyboard[control[0].key[KEYALIAS_RIGHT]])
          count2 = 1;
      }

      /* One step per direction press.  Rolling the analogue stick from Down
         to Right crosses both axes, so the second direction reports a fresh
         edge while the first is still held and would step the list again.
         While any direction is held, only the first press may step; anything
         that arrives before every direction is released is ignored.  This
         tracks the inputs that can step the list, so the caret keys of an
         open text box do not hold the latch. */
      navheld = 0;
      if (control[0].joysticknum != -1)
      {
        if (joystick[control[0].joysticknum].axis[0] >= 0.5f
            || joystick[control[0].joysticknum].axis[0] <= -0.5f
            || joystick[control[0].joysticknum].axis[1] >= 0.5f
            || joystick[control[0].joysticknum].axis[1] <= -0.5f)
          navheld = 1;

        if (control[0].button[KEYALIAS_UP] != -1)
          if (joystick[control[0].joysticknum].button[control[0].button[KEYALIAS_UP]])
            navheld = 1;
        if (control[0].button[KEYALIAS_DOWN] != -1)
          if (joystick[control[0].joysticknum].button[control[0].button[KEYALIAS_DOWN]])
            navheld = 1;
        if (control[0].button[KEYALIAS_LEFT] != -1)
          if (joystick[control[0].joysticknum].button[control[0].button[KEYALIAS_LEFT]])
            navheld = 1;
        if (control[0].button[KEYALIAS_RIGHT] != -1)
          if (joystick[control[0].joysticknum].button[control[0].button[KEYALIAS_RIGHT]])
            navheld = 1;
      }

      if (keyboard[control[0].key[KEYALIAS_UP]] || keyboard[control[0].key[KEYALIAS_DOWN]])
        navheld = 1;
      if (!menuinputkeyboard
          && (keyboard[control[0].key[KEYALIAS_LEFT]] || keyboard[control[0].key[KEYALIAS_RIGHT]]))
        navheld = 1;

      if (navheld)
      {
        if (menudirlatch)
          count2 = 0;
        else if (count2 != 0)
          menudirlatch = 1;
      }
      else
        menudirlatch = 0;

      joymenunum += count2;

      if (joymenunum < 0)
        joymenunum = numofmenuitems - 1;
      if (joymenunum >= numofmenuitems)
        joymenunum = 0;

      /* Vita port: step over disabled items.  highlight == 0 marks an item that
         exists but cannot be used (the Music row while Sound is Off), and such
         items come in runs, so a single advance is not enough: the loop walks
         in the pressed direction until it finds a usable item, wrapping like
         the plain step above.  Unselectable (nosel) items are skipped the
         same way - they keep their mouse/touch click but pad navigation
         never lands on them.  With no input (count2 == 0) it moves forward,
         which is how the selection gets off an item that just became disabled
         under it - e.g. Sound switched off while Music was selected.  If every
         item were disabled the loop gives up after one full lap; that is
         harmless, nothing can be activated anyway. */
      if (menuitem[joymenunum].highlight == 0 || menuitem[joymenunum].nosel)
      {
        if (count2 == 0)
          count2 = 1;

        for (count3 = 0; count3 < numofmenuitems; count3++)
        {
          joymenunum += count2;

          if (joymenunum < 0)
            joymenunum = numofmenuitems - 1;
          if (joymenunum >= numofmenuitems)
            joymenunum = 0;

          if (menuitem[joymenunum].highlight != 0 && !menuitem[joymenunum].nosel)
            break;
        }
      }
    }

  for (currentmenuitem = 0; currentmenuitem < numofmenuitems; currentmenuitem++)
  {
    if (menuitem[currentmenuitem].active && menuitem[currentmenuitem].function != NULL)
      (*menuitem[currentmenuitem].function)();
    if (menuitem[currentmenuitem].type != 1 && menuitem[currentmenuitem].function != NULL)
      menuitem[currentmenuitem].active = 0;

    menuitem[currentmenuitem].prevactive = menuitem[currentmenuitem].active;
  }

  menuinputkeyboard = 0;
  for (count = 0; count < numofmenuitems; count++)
    if (menuitem[count].active)
      if (menuitem[count].type == 1)
        menuinputkeyboard = 1;
}

void drawmenuitems(void)
{
  int count, count2;
  int xoffset, yoffset;
  char labelascii, hotletter;
  float vec[3];
  float itembright;

  for (count = 0; count < numofmenuitems; count++)
  {
    /* The letter of an item's label that is drawn at full brightness is the
       letter of the key that activates the item.  Normally that comes from
       keyboardlabel[], but that table only holds a usable letter when the key
       is a plain letter ("V"): it spells out other keys ("Esc", "Enter") and
       the port replaced A, S, D and Space with pad-button glyphs 0x84-0x87
       (Square/Triangle/Circle/Cross), which isage added to font00 - the
       original 1.53 font only had the four arrows at 0x80-0x83.  Items whose
       key is one of those can name their letter explicitly with
       MO_HOTKEYLETTER. */
    hotletter = 0;
    if (menuitem[count].hotkeyletter != 0)
      hotletter = (char)toupper(menuitem[count].hotkeyletter);
    else if (keyboardlabel[menuitem[count].hotkey][0] != 0 && keyboardlabel[menuitem[count].hotkey][1] == 0)
      hotletter = keyboardlabel[menuitem[count].hotkey][0];

    /* Items bound straight to a pad button (Back on Circle, Save on Start,
       page keys on L/R...) are always-live actions, not a selection, so
       they draw at full brightness instead of the dimmed unselected level.
       They also stay on font00 even when "selected": font01 has no button
       glyphs.  Bounds-disabled ones (highlight 0) stay dim as before, and
       a toggle item (Delete Player) only goes bright while toggled on. */
    itembright = (menuitem[count].nosel && menuitem[count].highlight != 0
                  && !(menuitem[count].type == 2 && !*(int *)menuitem[count].inputpointer))
                     ? 1.0f
                     : (float)(menuitem[count].highlight + 1) / 4;

    if (menuitem[count].texturenum == -1)
    {
      if (menuitem[count].highlight < 2 || (menuitem[count].padbutton != -1 && menuitem[count].nosel))
        font.texturenum = 0;
      else
        font.texturenum = 1;

      if (menuitem[count].background == 1)
        for (count2 = 0; count2 < menuitem[count].sizex; count2++)
          drawtext("", menuitem[count].x + count2 * menuitem[count].textsize, menuitem[count].y,
                   menuitem[count].textsize, 0.125f, 0.125f, 0.125f, 1.0f);

      count2     = 0;
      labelascii = 0;
      if (menuitem[count].highlight != 0)
      {
        /* Letters up to and including the key's letter are drawn here so that
           that one can be bright; the rest of the label is drawn dim by the
           loop below.  With no letter to find (hotletter == 0) this loop draws
           nothing and the label comes out entirely dim. */
        while (count2 < menuitem[count].sizex && menuitem[count].label[count2] != 0)
        {
          labelascii = toupper(menuitem[count].label[count2]);
          if (hotletter == labelascii)
          {
            drawtext("/c", menuitem[count].x + count2 * menuitem[count].textsize, menuitem[count].y,
                     menuitem[count].textsize, menuitem[count].r, menuitem[count].g, menuitem[count].b, 1.0f,
                     menuitem[count].label[count2]);
            count2++;
            break;
          }
          drawtext("/c", menuitem[count].x + count2 * menuitem[count].textsize, menuitem[count].y,
                   menuitem[count].textsize, (float)(menuitem[count].r * itembright),
                   (float)(menuitem[count].g * itembright),
                   (float)(menuitem[count].b * itembright), 1.0f,
                   menuitem[count].label[count2]);

          count2++;
        }
      }

      while (count2 < menuitem[count].sizex && menuitem[count].label[count2] != 0)
      {
        drawtext("/c", menuitem[count].x + count2 * menuitem[count].textsize, menuitem[count].y,
                 menuitem[count].textsize, (float)(menuitem[count].r * itembright),
                 (float)(menuitem[count].g * itembright),
                 (float)(menuitem[count].b * itembright), 1.0f, menuitem[count].label[count2]);
        count2++;
      }

      if (menuitem[count].type == 1)
      {
        if (menuitem[count].sizey == 1)
        {
          yoffset = 0;
          xoffset = (strlen(menuitem[count].label)) * menuitem[count].textsize;
        }
        else
        {
          yoffset = menuitem[count].textsize;
          xoffset = 0;
        }
        for (count2 = 0; count2 < menuitem[count].sizex; count2++)
          drawtext("", menuitem[count].x + xoffset + count2 * menuitem[count].textsize, menuitem[count].y + yoffset,
                   menuitem[count].textsize, (float)(menuitem[count].r * (menuitem[count].highlight + 1)) / 32,
                   (float)(menuitem[count].g * (menuitem[count].highlight + 1)) / 32,
                   (float)(menuitem[count].b * (menuitem[count].highlight + 1)) / 32, 1.0f);

        if (!menuitem[count].active)
        {
          if (menuitem[count].inputtype == 0)
            sprintf(menuinputtemp, "%d", *(int *)menuitem[count].inputpointer);
          else if (menuitem[count].inputtype == 1)
            sprintf(menuinputtemp, "%u", *(unsigned int *)menuitem[count].inputpointer);
          else if (menuitem[count].inputtype == 2)
            sprintf(menuinputtemp, "%g", *(float *)menuitem[count].inputpointer);
          else
            strcpy(menuinputtemp, menuitem[count].inputpointer);

          drawtext(menuinputtemp, menuitem[count].x + xoffset, menuitem[count].y + yoffset, menuitem[count].textsize,
                   (float)(menuitem[count].r * (menuitem[count].highlight + 1)) * 0.25f,
                   (float)(menuitem[count].g * (menuitem[count].highlight + 1)) * 0.25f,
                   (float)(menuitem[count].b * (menuitem[count].highlight + 1)) * 0.25f, 1.0f);
        }
        else
        {
          drawtext(menuinput, menuitem[count].x + xoffset, menuitem[count].y + yoffset, menuitem[count].textsize,
                   (float)(menuitem[count].r * (menuitem[count].highlight + 1)) * 0.25f,
                   (float)(menuitem[count].g * (menuitem[count].highlight + 1)) * 0.25f,
                   (float)(menuitem[count].b * (menuitem[count].highlight + 1)) * 0.25f, 1.0f);
          for (count2 = 0; count2 < menuitem[count].sizex; count2++)
            if ((count2 >= menuinputselectpos && count2 < menuinputcursorpos)
                || (count2 >= menuinputcursorpos && count2 < menuinputselectpos))
              drawtext("", menuitem[count].x + xoffset + count2 * menuitem[count].textsize,
                       menuitem[count].y + yoffset, menuitem[count].textsize,
                       (float)(menuitem[count].r * (menuitem[count].highlight + 1)) * 0.25f,
                       (float)(menuitem[count].g * (menuitem[count].highlight + 1)) * 0.25f,
                       (float)(menuitem[count].b * (menuitem[count].highlight + 1)) * 0.25f, 0.5f);

#ifdef __vita__
          /* Name entry marks the caret cell with the two arrows instead; the
             underscore would land on top of the selected glyph. */
          if (menuitem[count].inputtype == 3)
            ;
          else
#endif
          if (!menuinputinsert)
            drawtext("_", menuitem[count].x + xoffset + menuinputcursorpos * menuitem[count].textsize,
                     menuitem[count].y + yoffset, menuitem[count].textsize,
                     (float)(menuitem[count].r * (menuitem[count].highlight + 1)) * 0.25f,
                     (float)(menuitem[count].g * (menuitem[count].highlight + 1)) * 0.25f,
                     (float)(menuitem[count].b * (menuitem[count].highlight + 1)) * 0.25f, 1.0f);
          else
            drawtext("", menuitem[count].x + xoffset + menuinputcursorpos * menuitem[count].textsize,
                     menuitem[count].y + yoffset, menuitem[count].textsize,
                     (float)(menuitem[count].r * (menuitem[count].highlight + 1)) * 0.25f,
                     (float)(menuitem[count].g * (menuitem[count].highlight + 1)) * 0.25f,
                     (float)(menuitem[count].b * (menuitem[count].highlight + 1)) * 0.25f, 0.5f);
#ifdef __vita__
          /* Name entry: the glyph under the caret is the one Up and Down cycle,
             so draw it at full brightness and put the two d-pad arrows right
             above and below it. */
          if (menuitem[count].inputtype == 3)
          {
            int fontnum;

            drawtext(menuinput, menuitem[count].x + xoffset, menuitem[count].y + yoffset, menuitem[count].textsize,
                     menuitem[count].r, menuitem[count].g, menuitem[count].b, 1.0f);

            if (menuinputcursorpos < (int)strlen(menuinput))
              drawtext("/c", menuitem[count].x + xoffset + menuinputcursorpos * menuitem[count].textsize,
                       menuitem[count].y + yoffset, menuitem[count].textsize, menuitem[count].r, menuitem[count].g,
                       menuitem[count].b, 1.0f, menuinput[menuinputcursorpos]);

            /* The selected row makes drawmenuitems() switch to font01, which
               also has something at 0x82/0x83 - but the d-pad arrows only
               exist in the port's own font00 atlas, so draw just these two
               from texture 1000. */
            fontnum = font.texturenum;
            font.texturenum = 0;

            drawtext("\x83", menuitem[count].x + xoffset + menuinputcursorpos * menuitem[count].textsize,
                     menuitem[count].y + yoffset - menuitem[count].textsize, menuitem[count].textsize,
                     menuitem[count].r, menuitem[count].g, menuitem[count].b, 0.8f);
            drawtext("\x82", menuitem[count].x + xoffset + menuinputcursorpos * menuitem[count].textsize,
                     menuitem[count].y + yoffset + menuitem[count].textsize, menuitem[count].textsize,
                     menuitem[count].r, menuitem[count].g, menuitem[count].b, 0.8f);

            font.texturenum = fontnum;
          }
#endif
        }
      }
    }
    else
    {
      /*
      if (menuitem[count].highlight!=0)
        glBindTexture(GL_TEXTURE_2D,texture[menuitem[count].texturenum+menuitem[count].highlight-1].glname);
      else
      */
      glBindTexture(GL_TEXTURE_2D, texture[menuitem[count].texturenum].glname);

#if defined(GLES)
      GLfloat quad[12];
      GLfloat tex[] = {0, 0, 1, 0, 1, 1, 0, 1};
      glEnableClientState(GL_VERTEX_ARRAY);
      glEnableClientState(GL_TEXTURE_COORD_ARRAY);
#else
      glPushMatrix();
      glBegin(GL_QUADS);
#endif

      vec[0] = menuitem[count].x;
      vec[1] = menuitem[count].y;
      convertscreenvertex(vec, font.sizex, font.sizey);
      // glColor4f((float)(menuitem[count].r*(menuitem[count].highlight+1))/4,(float)(menuitem[count].g*(menuitem[count].highlight+1))/4,(float)(menuitem[count].b*(menuitem[count].highlight+1))/4,1.0f);
      glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
#if defined(GLES)
      quad[0] = vec[0];
      quad[1] = vec[1];
      quad[2] = -1.0f;
#else
      glTexCoord2f(0.0f, 0.0f);
      glVertex3f(vec[0], vec[1], -1.0f);
#endif
      vec[0] = menuitem[count].x + menuitem[count].sizex * menuitem[count].textsize;
      vec[1] = menuitem[count].y;
      convertscreenvertex(vec, font.sizex, font.sizey);
#if defined(GLES)
      quad[3] = vec[0];
      quad[4] = vec[1];
      quad[5] = -1.0f;
#else
      glTexCoord2f(1.0f, 0.0f);
      glVertex3f(vec[0], vec[1], -1.0f);
#endif
      vec[0] = menuitem[count].x + menuitem[count].sizex * menuitem[count].textsize;
      vec[1] = menuitem[count].y + menuitem[count].sizey * menuitem[count].textsize;
      convertscreenvertex(vec, font.sizex, font.sizey);
#if defined(GLES)
      quad[6] = vec[0];
      quad[7] = vec[1];
      quad[8] = -1.0f;
#else
      glTexCoord2f(1.0f, 1.0f);
      glVertex3f(vec[0], vec[1], -1.0f);
#endif
      vec[0] = menuitem[count].x;
      vec[1] = menuitem[count].y + menuitem[count].sizey * menuitem[count].textsize;
      convertscreenvertex(vec, font.sizex, font.sizey);
#if defined(GLES)
      quad[9]  = vec[0];
      quad[10] = vec[1];
      quad[11] = -1.0f;
#else
      glTexCoord2f(0.0f, 1.0f);
      glVertex3f(vec[0], vec[1], -1.0f);
#endif

#if defined(GLES)
      glVertexPointer(3, GL_FLOAT, 0, quad);
      glTexCoordPointer(2, GL_FLOAT, 0, tex);
      glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
      glDisableClientState(GL_TEXTURE_COORD_ARRAY);
      glDisableClientState(GL_VERTEX_ARRAY);
#else
      glEnd();
      glPopMatrix();
#endif
    }
  }
  font.texturenum = 0;
}

void createmenuitem(char *label, int x, int y, int textsize, float r, float g, float b, float a)
{
  if ((x & TEXT_CENTER) == TEXT_CENTER)
    x = x - (strlen(label) * textsize) / 2;
  if ((y & TEXT_CENTER) == TEXT_CENTER)
    y = y - (textsize) / 2;
  if ((x & TEXT_END) == TEXT_END)
    x = x - (strlen(label) * textsize);
  if ((y & TEXT_END) == TEXT_END)
    y = y - textsize;
  x &= 0xFFFF;
  y &= 0xFFFF;

  strcpy(menuitem[numofmenuitems].label, label);
  menuitem[numofmenuitems].x            = x;
  menuitem[numofmenuitems].y            = y;
  menuitem[numofmenuitems].textsize     = textsize;
  menuitem[numofmenuitems].r            = r;
  menuitem[numofmenuitems].g            = g;
  menuitem[numofmenuitems].b            = b;
  menuitem[numofmenuitems].type         = 0;
  menuitem[numofmenuitems].sizex        = strlen(label);
  menuitem[numofmenuitems].sizey        = 1;
  menuitem[numofmenuitems].hotkey       = 0;
  menuitem[numofmenuitems].hotkeyletter = 0;
  menuitem[numofmenuitems].repeat       = 0;
  menuitem[numofmenuitems].highlight    = 1;
  menuitem[numofmenuitems].padbutton    = -1;
  menuitem[numofmenuitems].nosel        = 0;
  menuitem[numofmenuitems].value        = 0;
  menuitem[numofmenuitems].inputtype    = 0;
  menuitem[numofmenuitems].inputpointer = NULL;
  menuitem[numofmenuitems].function     = NULL;
  menuitem[numofmenuitems].texturenum   = -1;
  menuitem[numofmenuitems].cursornum    = 0;
  menuitem[numofmenuitems].background   = 0;
  numofmenuitems++;
}

void setmenuitem(int option, ...)
{
  va_list ap;

  if (numofmenuitems == 0)
    return;

  va_start(ap, option);

  if (option == MO_HOTKEY)
    menuitem[numofmenuitems - 1].hotkey = va_arg(ap, int);
  if (option == MO_HOTKEYLETTER)
    menuitem[numofmenuitems - 1].hotkeyletter = va_arg(ap, int);
  if (option == MO_HIGHLIGHT)
    menuitem[numofmenuitems - 1].highlight = va_arg(ap, int);
  if (option == MO_INTINPUT)
  {
    menuitem[numofmenuitems - 1].type         = 1;
    menuitem[numofmenuitems - 1].inputtype    = 0;
    menuitem[numofmenuitems - 1].inputpointer = va_arg(ap, void *);
    menuitem[numofmenuitems - 1].function     = menutextbox;
    menuitem[numofmenuitems - 1].sizey        = 2;
  }
  if (option == MO_UINTINPUT)
  {
    menuitem[numofmenuitems - 1].type         = 1;
    menuitem[numofmenuitems - 1].inputtype    = 1;
    menuitem[numofmenuitems - 1].inputpointer = va_arg(ap, void *);
    menuitem[numofmenuitems - 1].function     = menutextbox;
    menuitem[numofmenuitems - 1].sizey        = 2;
  }
  if (option == MO_FLOATINPUT)
  {
    menuitem[numofmenuitems - 1].type         = 1;
    menuitem[numofmenuitems - 1].inputtype    = 2;
    menuitem[numofmenuitems - 1].inputpointer = va_arg(ap, void *);
    menuitem[numofmenuitems - 1].function     = menutextbox;
    menuitem[numofmenuitems - 1].sizey        = 2;
  }
  if (option == MO_STRINGINPUT)
  {
    menuitem[numofmenuitems - 1].type         = 1;
    menuitem[numofmenuitems - 1].inputtype    = 3;
    menuitem[numofmenuitems - 1].inputpointer = va_arg(ap, void *);
    menuitem[numofmenuitems - 1].function     = menutextbox;
    menuitem[numofmenuitems - 1].sizey        = 2;
  }
  if (option == MO_FUNCTION)
    menuitem[numofmenuitems - 1].function = va_arg(ap, void *);
  if (option == MO_TOGGLE)
  {
    menuitem[numofmenuitems - 1].type         = 2;
    menuitem[numofmenuitems - 1].inputpointer = va_arg(ap, void *);
    menuitem[numofmenuitems - 1].function     = menutoggle;
  }
  if (option == MO_SET)
  {
    menuitem[numofmenuitems - 1].type         = 3;
    menuitem[numofmenuitems - 1].inputpointer = va_arg(ap, void *);
    menuitem[numofmenuitems - 1].value        = va_arg(ap, int);
    menuitem[numofmenuitems - 1].function     = menuset;
  }
  if (option == MO_REPEAT)
    menuitem[numofmenuitems - 1].repeat = 1;
  if (option == MO_IMAGE)
    menuitem[numofmenuitems - 1].texturenum = va_arg(ap, int);
  if (option == MO_RESIZE)
  {
    menuitem[numofmenuitems - 1].x        = va_arg(ap, int);
    menuitem[numofmenuitems - 1].y        = va_arg(ap, int);
    menuitem[numofmenuitems - 1].sizex    = va_arg(ap, int);
    menuitem[numofmenuitems - 1].sizey    = va_arg(ap, int);
    menuitem[numofmenuitems - 1].textsize = 1;
    if ((menuitem[numofmenuitems - 1].x & TEXT_CENTER) == TEXT_CENTER)
      menuitem[numofmenuitems - 1].x = menuitem[numofmenuitems - 1].x - menuitem[numofmenuitems - 1].sizex / 2;
    if ((menuitem[numofmenuitems - 1].y & TEXT_CENTER) == TEXT_CENTER)
      menuitem[numofmenuitems - 1].y = menuitem[numofmenuitems - 1].y - menuitem[numofmenuitems - 1].sizey / 2;
    if ((menuitem[numofmenuitems - 1].x & TEXT_END) == TEXT_END)
      menuitem[numofmenuitems - 1].x = menuitem[numofmenuitems - 1].x - menuitem[numofmenuitems - 1].sizex;
    if ((menuitem[numofmenuitems - 1].y & TEXT_END) == TEXT_END)
      menuitem[numofmenuitems - 1].y = menuitem[numofmenuitems - 1].y - menuitem[numofmenuitems - 1].sizey;
    menuitem[numofmenuitems - 1].x &= 0xFFFF;
    menuitem[numofmenuitems - 1].y &= 0xFFFF;
  }
  if (option == MO_CURSOR)
    menuitem[numofmenuitems - 1].cursornum = va_arg(ap, int);
  if (option == MO_BACKGROUND)
    menuitem[numofmenuitems - 1].background = va_arg(ap, int);
  if (option == MO_PADBUTTON)
    menuitem[numofmenuitems - 1].padbutton = menubtnresolve(va_arg(ap, int));
  if (option == MO_NOSEL)
    menuitem[numofmenuitems - 1].nosel = 1;

  va_end(ap);
}

void createmenuitemempty(void)
{
  memset(menuitem[numofmenuitems].label, 0, 64);
  menuitem[numofmenuitems].x            = 0;
  menuitem[numofmenuitems].y            = 0;
  menuitem[numofmenuitems].textsize     = 0;
  menuitem[numofmenuitems].r            = 0.0f;
  menuitem[numofmenuitems].g            = 0.0f;
  menuitem[numofmenuitems].b            = 0.0f;
  menuitem[numofmenuitems].type         = 0;
  menuitem[numofmenuitems].sizex        = 0;
  menuitem[numofmenuitems].sizey        = 0;
  menuitem[numofmenuitems].hotkey       = 0;
  menuitem[numofmenuitems].hotkeyletter = 0;
  menuitem[numofmenuitems].highlight    = 0;
  menuitem[numofmenuitems].padbutton    = -1;
  menuitem[numofmenuitems].nosel        = 0;
  menuitem[numofmenuitems].value        = 0;
  menuitem[numofmenuitems].inputtype    = 0;
  menuitem[numofmenuitems].inputpointer = NULL;
  menuitem[numofmenuitems].function     = NULL;
  menuitem[numofmenuitems].texturenum   = -1;
  menuitem[numofmenuitems].cursornum    = 0;
  menuitem[numofmenuitems].background   = 0;
  numofmenuitems++;
}

void resetmenuitems(void)
{
  int count;

  joymenunum = 0;

  for (count = 0; count < MAXMENUITEMS; count++)
  {
    menuitem[count].active     = 0;
    menuitem[count].prevactive = 0;
  }
}

void setupmenuitems(void)
{
  strcpy(keyboardlabel[SCAN_A], "\x84");
  strcpy(keyboardlabel[SCAN_B], "B");
  strcpy(keyboardlabel[SCAN_C], "C");
  strcpy(keyboardlabel[SCAN_D], "\x86");
  strcpy(keyboardlabel[SCAN_E], "E");
  strcpy(keyboardlabel[SCAN_F], "F");
  strcpy(keyboardlabel[SCAN_G], "G");
  strcpy(keyboardlabel[SCAN_H], "H");
  strcpy(keyboardlabel[SCAN_I], "I");
  strcpy(keyboardlabel[SCAN_J], "J");
  strcpy(keyboardlabel[SCAN_K], "K");
  strcpy(keyboardlabel[SCAN_L], "L");
  strcpy(keyboardlabel[SCAN_M], "M");
  strcpy(keyboardlabel[SCAN_N], "N");
  strcpy(keyboardlabel[SCAN_O], "O");
  strcpy(keyboardlabel[SCAN_P], "P");
  strcpy(keyboardlabel[SCAN_Q], "Q");
  strcpy(keyboardlabel[SCAN_R], "R");
  strcpy(keyboardlabel[SCAN_S], "\x85");
  strcpy(keyboardlabel[SCAN_T], "T");
  strcpy(keyboardlabel[SCAN_U], "U");
  strcpy(keyboardlabel[SCAN_V], "V");
  strcpy(keyboardlabel[SCAN_W], "W");
  strcpy(keyboardlabel[SCAN_X], "X");
  strcpy(keyboardlabel[SCAN_Y], "Y");
  strcpy(keyboardlabel[SCAN_Z], "Z");
  strcpy(keyboardlabel[SCAN_1], "1");
  strcpy(keyboardlabel[SCAN_2], "2");
  strcpy(keyboardlabel[SCAN_3], "3");
  strcpy(keyboardlabel[SCAN_4], "4");
  strcpy(keyboardlabel[SCAN_5], "5");
  strcpy(keyboardlabel[SCAN_6], "6");
  strcpy(keyboardlabel[SCAN_7], "7");
  strcpy(keyboardlabel[SCAN_8], "8");
  strcpy(keyboardlabel[SCAN_9], "9");
  strcpy(keyboardlabel[SCAN_0], "0");
#ifndef GERMAN
  strcpy(keyboardlabel[SCAN_LEFT], "\x80");
  strcpy(keyboardlabel[SCAN_RIGHT], "\x81");
  strcpy(keyboardlabel[SCAN_UP], "\x83");
  strcpy(keyboardlabel[SCAN_DOWN], "\x82");
#else
  strcpy(keyboardlabel[SCAN_LEFT], "{");
  strcpy(keyboardlabel[SCAN_RIGHT], "|");
  strcpy(keyboardlabel[SCAN_UP], "~");
  strcpy(keyboardlabel[SCAN_DOWN], "}");
#endif
  strcpy(keyboardlabel[SCAN_SPACE], "\x87");
  strcpy(keyboardlabel[SCAN_ENTER], "Enter");
  strcpy(keyboardlabel[SCAN_CENTER], "Center");
  strcpy(keyboardlabel[SCAN_CTRL], "Ctrl");
  strcpy(keyboardlabel[SCAN_ALT], "Alt");
  strcpy(keyboardlabel[SCAN_SHIFT], "Shift");
  strcpy(keyboardlabel[SCAN_COMMA], "Comma");
  strcpy(keyboardlabel[SCAN_PERIOD], "Period");
  strcpy(keyboardlabel[SCAN_NUMHOME], "Home");
  strcpy(keyboardlabel[SCAN_NUMPGUP], "PgUp");
  strcpy(keyboardlabel[SCAN_NUMEND], "End");
  strcpy(keyboardlabel[SCAN_NUMPGDWN], "PgDn");
  strcpy(keyboardlabel[SCAN_NUMPLUS], "Plus");
  strcpy(keyboardlabel[SCAN_NUMMINUS], "Minus");
  strcpy(keyboardlabel[SCAN_NUMINS], "Ins");
  strcpy(keyboardlabel[SCAN_NUMDEL], "Del");

  strcpy(keyboardlabel[0], TXT_NONE);
}

/* Vita port: glyph for a joystick button, in SDL_VitaJoystick enumeration order
   (TRIANGLE, CIRCLE, CROSS, SQUARE, L1, R1, DOWN, LEFT, UP, RIGHT, SELECT,
   START, ...).  The tutorial hints and the key legend are driven by the
   joystick binding table (control[].button[]), so they track any remap.
   Codes 0x80-0x8D live in row 8 of data/font00.tga. */
char *joylabel(int button)
{
  switch (button)
  {
  case 0:
    return "\x85"; /* Triangle */
  case 1:
    return "\x86"; /* Circle */
  case 2:
    return "\x87"; /* Cross */
  case 3:
    return "\x84"; /* Square */
  case 4:
    return "\x88\x89"; /* L1, two cells wide */
  case 5:
    return "\x8A\x8B"; /* R1, two cells wide */
  case 6:
    return "\x82"; /* D-pad down */
  case 7:
    return "\x80"; /* D-pad left */
  case 8:
    return "\x83"; /* D-pad up */
  case 9:
    return "\x81"; /* D-pad right */
  case 10:
    return "\x8C"; /* Select */
  case 11:
    return "\x8D"; /* Start */
  }

  return "";
}

/* Region-resolved confirm/cancel pair, read once from the system setting
   (Japanese consoles confirm with Circle).  Everything menu-facing goes
   through menubtnresolve()/btnlabel() with VBTN_CONFIRM/VBTN_CANCEL, so
   call sites never branch on region. */
static int menuconfirmbtn     = VBTN_CROSS;
static int menucancelbtn      = VBTN_CIRCLE;
static int menubtninitialized = 0;

static void menuinitbuttons(void)
{
  if (menubtninitialized)
    return;

#ifdef __vita__
  {
    SceAppUtilInitParam initparam;
    SceAppUtilBootParam bootparam;
    int                 assign = SCE_SYSTEM_PARAM_ENTER_BUTTON_CROSS;
    int                 value  = SCE_SYSTEM_PARAM_ENTER_BUTTON_CROSS;
    int                 ret;

    /* AppUtil must be initialised before SystemParamGetInt works; SDL only
       does it lazily on sysurl/syslocale paths, so do it here once. */
    memset(&initparam, 0, sizeof(initparam));
    memset(&bootparam, 0, sizeof(bootparam));
    sceAppUtilInit(&initparam, &bootparam);

    ret = sceAppUtilSystemParamGetInt(SCE_SYSTEM_PARAM_ID_ENTER_BUTTON, &value);
    if (ret == 0)
      assign = value;

    if (assign == SCE_SYSTEM_PARAM_ENTER_BUTTON_CIRCLE)
    {
      menuconfirmbtn = VBTN_CIRCLE;
      menucancelbtn  = VBTN_CROSS;
    }
  }
#endif

  menubtninitialized = 1;
}

int menubtnresolve(int btn)
{
  menuinitbuttons();
  if (btn == VBTN_CONFIRM)
    return menuconfirmbtn;
  if (btn == VBTN_CANCEL)
    return menucancelbtn;
  return btn;
}

int menuconfirmbutton(void) { return menubtnresolve(VBTN_CONFIRM); }

int menucancelbutton(void) { return menubtnresolve(VBTN_CANCEL); }

/* "<button glyph><text>" with no space, for createmenuitem(): the returned
   scratch buffer is copied straight into the item label.  joylabel() gives
   two-cell glyphs for L1/R1, so those labels grow by two cells. */
char *btnlabel(int btn, const char *text)
{
  static char buf[80];

  snprintf(buf, sizeof(buf), "%s%s", joylabel(menubtnresolve(btn)), text);
  return buf;
}

#ifdef __vita__

/* The Vita has no keyboard, so string fields (player names, mappack names)
   use the arcade high-score style entry instead of the typing path: the
   character under the caret cycles through the printable part of the font
   atlas, Up forwards and Down backwards, Left and Right move the caret and
   the confirm button accepts (Square deletes).

   Only atlas glyphs can be produced, so there is nothing to validate on the
   way in - the field can never hold a character the font cannot draw. */

/* 0x20 (space) through 0x7A (z).  The cells after that in the atlas are the
   empty ones, the braces and the solid block, so the run stops here. */
static const char nameentrychars[] =
    ".,-_!?'\"@#$&*+=()[]<>:;%^`\\ 1234567890ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";

/* Held directions, in the order up, down, left, right.  Cycling 91 glyphs one
   press at a time is fine for a name, but not when the caret has to travel:
   after 20 frames the direction repeats every 4th frame. */
static const int nameentryalias[4] = {KEYALIAS_UP, KEYALIAS_DOWN, KEYALIAS_LEFT, KEYALIAS_RIGHT};
static int nameentryheld[4];
static int nameentryrepeat[4];

/* Is the pad or the keyboard pushing one direction this frame? */
static int nameentrydown(int dir)
{
  int pressed;

  pressed = 0;

  if (control[0].key[nameentryalias[dir]] != 0)
    if (keyboard[control[0].key[nameentryalias[dir]]])
      pressed = 1;

  if (control[0].joysticknum != -1)
  {
    if (control[0].button[nameentryalias[dir]] != -1)
      if (joystick[control[0].joysticknum].button[control[0].button[nameentryalias[dir]]])
        pressed = 1;

    if (dir == 0 && joystick[control[0].joysticknum].axis[1] >= 0.5f)
      pressed = 1;
    if (dir == 1 && joystick[control[0].joysticknum].axis[1] <= -0.5f)
      pressed = 1;
    if (dir == 2 && joystick[control[0].joysticknum].axis[0] <= -0.5f)
      pressed = 1;
    if (dir == 3 && joystick[control[0].joysticknum].axis[0] >= 0.5f)
      pressed = 1;
  }

  return pressed;
}

static int nameentrylength(void) { return strlen(menuinput); }

/* Step the glyph under the caret.  dir is +1 or -1. */
static void nameentrycycle(int dir)
{
  int count;
  int length;
  int numofchars;

  length = nameentrylength();

  if (length == 0)
  {
    menuinput[0]        = 'A';
    menuinput[1]        = 0;
    menuinputcursorpos  = 0;
    menuinputselectpos  = 0;
    return;
  }

  if (menuinputcursorpos >= length)
    menuinputcursorpos = length - 1;

  numofchars = strlen(nameentrychars);

  count = 0;
  while (count < numofchars && nameentrychars[count] != menuinput[menuinputcursorpos])
    count++;

  count += dir;
  if (count < 0)
    count = numofchars - 1;
  if (count >= numofchars)
    count = 0;

  menuinput[menuinputcursorpos] = nameentrychars[count];
  menuinputselectpos            = menuinputcursorpos;
}

/* Move the caret one cell.  Stepping right off the end of the field starts a
   new cell on "A", which is exactly what an empty cell shows. */
static void nameentrymove(int dir)
{
  int length;

  length = nameentrylength();

  if (dir < 0)
  {
    if (menuinputcursorpos > 0)
      menuinputcursorpos--;
  }
  else
  {
    if (menuinputcursorpos < length - 1)
      menuinputcursorpos++;
    else if (length < menuitem[currentmenuitem].sizex - 1)
    {
      menuinput[length]     = 'A';
      menuinput[length + 1] = 0;
      menuinputcursorpos    = length;
    }
  }

  menuinputselectpos = menuinputcursorpos;
}

/* Select removes the character under the caret.  The caret only steps back
   when nothing was left to its right, i.e. when the last letter was deleted;
   otherwise the rest closes the gap and the caret stays where it is. */
static void nameentrydelete(void)
{
  int count;
  int length;

  length = nameentrylength();
  if (length == 0)
    return;

  if (menuinputcursorpos >= length)
    menuinputcursorpos = length - 1;

  for (count = menuinputcursorpos; count < length; count++)
    menuinput[count] = menuinput[count + 1];

  length--;

  if (menuinputcursorpos > 0 && menuinputcursorpos >= length)
    menuinputcursorpos--;

  menuinputselectpos = menuinputcursorpos;
}

static void menunameentry(void)
{
  int count;
  int length;
  int pressed;

  if (!menuitem[currentmenuitem].prevactive)
  {
    /* First frame: seed from what is stored.  A new slot is empty and starts
       on "A"; an existing name starts on its last letter so it can grow. */
    memset(menuinput, 0, 256);
    strcpy(menuinput, menuitem[currentmenuitem].inputpointer);

    length = nameentrylength();
    if (length == 0)
    {
      strcpy(menuinput, "A");
      menuinputcursorpos = 0;
    }
    else
      menuinputcursorpos = length - 1;

    menuinputselectpos = menuinputcursorpos;

    for (count = 0; count < 4; count++)
    {
      nameentryheld[count]   = 0;
      nameentryrepeat[count] = 0;
    }

    strcpy(menuitem[currentmenuitem].inputpointer, menuinput);
    return;
  }

  for (count = 0; count < 4; count++)
  {
    pressed = nameentrydown(count);

    if (!pressed)
    {
      nameentryheld[count]   = 0;
      nameentryrepeat[count] = 0;
      continue;
    }

    if (!nameentryheld[count])
    {
      nameentryheld[count]   = 1;
      nameentryrepeat[count] = 0;
    }
    else
    {
      nameentryrepeat[count]++;
      if (nameentryrepeat[count] <= 20 || nameentryrepeat[count] % 4 != 0)
        continue;
    }

    /* Up and Down cycle the glyph, Left and Right move the caret. */
    if (count == 0)
      nameentrycycle(1);
    else if (count == 1)
      nameentrycycle(-1);
    else
      nameentrymove(count == 2 ? -1 : 1);
  }

  /* The cancel button abandons the entry: clear the field so the caller
     sees an empty name and returns to the player list. */
  if (control[0].joysticknum != -1)
    if (joystick[control[0].joysticknum].button[menucancelbutton()]
        && !prevjoystick[control[0].joysticknum].button[menucancelbutton()])
    {
      menuinput[0]                       = 0;
      menuinputcursorpos                 = 0;
      menuinputselectpos                 = 0;
      menuitem[currentmenuitem].active = 0;
    }

  /* Start accepts the name (the Create action); the confirm button no
     longer closes the entry. */
  pressed = 0;
  if (control[0].joysticknum != -1)
    if (joystick[control[0].joysticknum].button[VBTN_START]
        && !prevjoystick[control[0].joysticknum].button[VBTN_START])
      pressed = 1;
  if (keyboard[SCAN_ENTER] && !prevkeyboard[SCAN_ENTER])
    pressed = 1;

  if (pressed)
  {
    /* Cells the player cycled onto a space are padding, not part of the name. */
    length = nameentrylength();
    while (length > 0 && menuinput[length - 1] == ' ')
      menuinput[--length] = 0;

    count = 0;
    while (menuinput[count] == ' ')
      count++;
    if (count > 0)
      memmove(menuinput, menuinput + count, length - count + 1);

    menuinputcursorpos = 0;
    menuinputselectpos = 0;

    menuitem[currentmenuitem].active = 0;
  }

  /* Square deletes the character under the caret (mirrors the OSK). */
  if (control[0].joysticknum != -1)
    if (joystick[control[0].joysticknum].button[VBTN_SQUARE]
        && !prevjoystick[control[0].joysticknum].button[VBTN_SQUARE])
      nameentrydelete();

  strcpy(menuitem[currentmenuitem].inputpointer, menuinput);
}

#endif /* __vita__ */

void menutextbox(void)
{
  int /*count,*/ count2, count3;

#ifdef ANDROID_NDK
  // Android TextBox hack
  menuitem[currentmenuitem].prevactive = 1;
  strcpy(menuinput, "Android");
#endif
#ifdef __vita__
  if (menuitem[currentmenuitem].inputtype == 3)
  {
    menunameentry();
    return;
  }
#endif
  if (!menuitem[currentmenuitem].prevactive)
  {
    memset(menuinput, 0, 256);
    if (menuitem[currentmenuitem].inputtype == 0)
      sprintf(menuinput, "%d", *(int *)menuitem[currentmenuitem].inputpointer);
    else if (menuitem[currentmenuitem].inputtype == 1)
      sprintf(menuinput, "%u", *(unsigned int *)menuitem[currentmenuitem].inputpointer);
    else if (menuitem[currentmenuitem].inputtype == 2)
      sprintf(menuinput, "%g", *(float *)menuitem[currentmenuitem].inputpointer);
    else
      strcpy(menuinput, menuitem[currentmenuitem].inputpointer);

    if (mouse.lmb)
    {
      menuinputselectpos = (mouse.x - menuitem[currentmenuitem].x) / menuitem[currentmenuitem].textsize;
      menuinputcursorpos = menuinputselectpos;
    }
    else
    {
      menuinputselectpos = 0;
      menuinputcursorpos = strlen(menuinput);
    }

    if (menuinputselectpos < 0)
      menuinputselectpos = 0;
    if (menuinputselectpos > strlen(menuinput))
      menuinputselectpos = strlen(menuinput);
    if (menuinputcursorpos < 0)
      menuinputcursorpos = 0;
    if (menuinputcursorpos > strlen(menuinput))
      menuinputcursorpos = strlen(menuinput);

    count2 = 0xFFFFFFFF;
  }
  else
  {
    if (mouse.lmb)
    {
      if (!prevmouse.lmb)
        menuinputselectpos = (mouse.x - menuitem[currentmenuitem].x) / menuitem[currentmenuitem].textsize;
      menuinputcursorpos = (mouse.x - menuitem[currentmenuitem].x) / menuitem[currentmenuitem].textsize;

      if (menuinputselectpos < 0)
        menuinputselectpos = 0;
      if (menuinputselectpos > strlen(menuinput))
        menuinputselectpos = strlen(menuinput);
      if (menuinputcursorpos < 0)
        menuinputcursorpos = 0;
      if (menuinputcursorpos > strlen(menuinput))
        menuinputcursorpos = strlen(menuinput);
    }
    count2 = getinputletter(0, 0xFF);
  }

  if (count2 != 0xFFFFFFFF)
  {
    if (count2 >= 32)
    {
      deleteselectedtext();
      if (strlen(menuinput) < menuitem[currentmenuitem].sizex - 1)
        addmenuinputchar(count2);
    }

    if (count2 == 9)
      if (!deleteselectedtext())
      {
        count3 = menuinputcursorpos;
        while (menuinput[count3] != 0)
        {
          menuinput[count3] = menuinput[count3 + 1];
          count3++;
        }
      }

    if (count2 == 10)
      if (!deleteselectedtext())
        if (menuinputcursorpos > 0)
        {
          count3 = menuinputcursorpos - 1;
          while (menuinput[count3] != 0)
          {
            menuinput[count3] = menuinput[count3 + 1];
            count3++;
          }
          menuinputcursorpos--;
          menuinputselectpos = menuinputcursorpos;
        }
    if (count2 == 12)
    {
      count3 = currentmenuitem + 1;
      while (count3 != currentmenuitem)
      {
        if (count3 >= numofmenuitems)
          count3 = 0;
        if (menuitem[count3].type == 1)
        {
          menuitem[currentmenuitem].active = 0;
          menuitem[count3].active          = 1;
          count3                           = currentmenuitem - 1;
        }
        count3++;
      }
    }
    if ((keyboard[SCAN_ENTER] && !prevkeyboard[SCAN_ENTER]) || (keyboard[SCAN_ESC] && !prevkeyboard[SCAN_ESC]))
      menuitem[currentmenuitem].active = 0;
  }

  if (menuitem[currentmenuitem].inputtype == 0)
    sscanf(menuinput, "%d", (int *)menuitem[currentmenuitem].inputpointer);
  else if (menuitem[currentmenuitem].inputtype == 1)
    sscanf(menuinput, "%u", (unsigned *)menuitem[currentmenuitem].inputpointer);
  else if (menuitem[currentmenuitem].inputtype == 2)
    sscanf(menuinput, "%g", (float *)menuitem[currentmenuitem].inputpointer);
  else
    strcpy(menuitem[currentmenuitem].inputpointer, menuinput);
}

void menutoggle(void)
{
  *(int *)menuitem[currentmenuitem].inputpointer ^= 1;
}

void menuset(void)
{
  *(int *)menuitem[currentmenuitem].inputpointer = menuitem[currentmenuitem].value;
}

int getinputletter(int repeat, int inputflags)
{
  int count /*,count2*/;

  count = 0xFFFFFFFF;

  if ((inputflags & 1) == 1)
  {
    if (keyboard[SCAN_A] && (repeat || !prevkeyboard[SCAN_A]))
      count = 'a';
    if (keyboard[SCAN_B] && (repeat || !prevkeyboard[SCAN_B]))
      count = 'b';
    if (keyboard[SCAN_C] && (repeat || !prevkeyboard[SCAN_C]))
      count = 'c';
    if (keyboard[SCAN_D] && (repeat || !prevkeyboard[SCAN_D]))
      count = 'd';
    if (keyboard[SCAN_E] && (repeat || !prevkeyboard[SCAN_E]))
      count = 'e';
    if (keyboard[SCAN_F] && (repeat || !prevkeyboard[SCAN_F]))
      count = 'f';
    if (keyboard[SCAN_G] && (repeat || !prevkeyboard[SCAN_G]))
      count = 'g';
    if (keyboard[SCAN_H] && (repeat || !prevkeyboard[SCAN_H]))
      count = 'h';
    if (keyboard[SCAN_I] && (repeat || !prevkeyboard[SCAN_I]))
      count = 'i';
    if (keyboard[SCAN_J] && (repeat || !prevkeyboard[SCAN_J]))
      count = 'j';
    if (keyboard[SCAN_K] && (repeat || !prevkeyboard[SCAN_K]))
      count = 'k';
    if (keyboard[SCAN_L] && (repeat || !prevkeyboard[SCAN_L]))
      count = 'l';
    if (keyboard[SCAN_M] && (repeat || !prevkeyboard[SCAN_M]))
      count = 'm';
    if (keyboard[SCAN_N] && (repeat || !prevkeyboard[SCAN_N]))
      count = 'n';
    if (keyboard[SCAN_O] && (repeat || !prevkeyboard[SCAN_O]))
      count = 'o';
    if (keyboard[SCAN_P] && (repeat || !prevkeyboard[SCAN_P]))
      count = 'p';
    if (keyboard[SCAN_Q] && (repeat || !prevkeyboard[SCAN_Q]))
      count = 'q';
    if (keyboard[SCAN_R] && (repeat || !prevkeyboard[SCAN_R]))
      count = 'r';
    if (keyboard[SCAN_S] && (repeat || !prevkeyboard[SCAN_S]))
      count = 's';
    if (keyboard[SCAN_T] && (repeat || !prevkeyboard[SCAN_T]))
      count = 't';
    if (keyboard[SCAN_U] && (repeat || !prevkeyboard[SCAN_U]))
      count = 'u';
    if (keyboard[SCAN_V] && (repeat || !prevkeyboard[SCAN_V]))
      count = 'v';
    if (keyboard[SCAN_W] && (repeat || !prevkeyboard[SCAN_W]))
      count = 'w';
    if (keyboard[SCAN_X] && (repeat || !prevkeyboard[SCAN_X]))
      count = 'x';
    if (keyboard[SCAN_Y] && (repeat || !prevkeyboard[SCAN_Y]))
      count = 'y';
    if (keyboard[SCAN_Z] && (repeat || !prevkeyboard[SCAN_Z]))
      count = 'z';
    if (count != 0xFFFFFFFF)
      if (keyboard[SCAN_SHIFT])
        count = toupper(count);
  }
  if ((inputflags & 8) == 8)
  {
    if (keyboard[SCAN_SPACE] && (repeat || !prevkeyboard[SCAN_SPACE]))
      count = ' ';
  }
  if (!keyboard[SCAN_SHIFT])
  {
    if ((inputflags & 2) == 2)
    {
      if (keyboard[SCAN_0] && (repeat || !prevkeyboard[SCAN_0]))
        count = '0';
      if (keyboard[SCAN_1] && (repeat || !prevkeyboard[SCAN_1]))
        count = '1';
      if (keyboard[SCAN_2] && (repeat || !prevkeyboard[SCAN_2]))
        count = '2';
      if (keyboard[SCAN_3] && (repeat || !prevkeyboard[SCAN_3]))
        count = '3';
      if (keyboard[SCAN_4] && (repeat || !prevkeyboard[SCAN_4]))
        count = '4';
      if (keyboard[SCAN_5] && (repeat || !prevkeyboard[SCAN_5]))
        count = '5';
      if (keyboard[SCAN_6] && (repeat || !prevkeyboard[SCAN_6]))
        count = '6';
      if (keyboard[SCAN_7] && (repeat || !prevkeyboard[SCAN_7]))
        count = '7';
      if (keyboard[SCAN_8] && (repeat || !prevkeyboard[SCAN_8]))
        count = '8';
      if (keyboard[SCAN_9] && (repeat || !prevkeyboard[SCAN_9]))
        count = '9';
    }
    if ((inputflags & 4) == 4)
    {
      if (keyboard[SCAN_PERIOD] && (repeat || !prevkeyboard[SCAN_PERIOD]))
        count = '.';
    }
    if ((inputflags & 16) == 16)
    {
      if (keyboard[SCAN_MINUS] && (repeat || !prevkeyboard[SCAN_MINUS]))
        count = '-';
    }
    if ((inputflags & 32) == 32)
    {
      if (keyboard[SCAN_FOWARD_SLASH] && (repeat || !prevkeyboard[SCAN_FOWARD_SLASH]))
        count = '/';
      if (keyboard[SCAN_SEMI] && (repeat || !prevkeyboard[SCAN_SEMI]))
        count = ';';
      if (keyboard[SCAN_MINUS] && (repeat || !prevkeyboard[SCAN_MINUS]))
        count = '-';
      if (keyboard[SCAN_EQUALS] && (repeat || !prevkeyboard[SCAN_EQUALS]))
        count = '=';
      if (keyboard[SCAN_COMMA] && (repeat || !prevkeyboard[SCAN_COMMA]))
        count = ',';
      if (keyboard[SCAN_BACK_SLASH] && (repeat || !prevkeyboard[SCAN_BACK_SLASH]))
        count = 92;
      if (keyboard[SCAN_APOS] && (repeat || !prevkeyboard[SCAN_APOS]))
        count = 39;
    }
  }
  else
  {
    if ((inputflags & 32) == 32)
    {
      if (keyboard[SCAN_0] && (repeat || !prevkeyboard[SCAN_0]))
        count = ')';
      if (keyboard[SCAN_1] && (repeat || !prevkeyboard[SCAN_1]))
        count = '!';
      if (keyboard[SCAN_2] && (repeat || !prevkeyboard[SCAN_2]))
        count = '@';
      if (keyboard[SCAN_3] && (repeat || !prevkeyboard[SCAN_3]))
        count = '#';
      if (keyboard[SCAN_4] && (repeat || !prevkeyboard[SCAN_4]))
        count = '$';
      if (keyboard[SCAN_5] && (repeat || !prevkeyboard[SCAN_5]))
        count = '%';
      if (keyboard[SCAN_6] && (repeat || !prevkeyboard[SCAN_6]))
        count = '^';
      if (keyboard[SCAN_7] && (repeat || !prevkeyboard[SCAN_7]))
        count = '&';
      if (keyboard[SCAN_8] && (repeat || !prevkeyboard[SCAN_8]))
        count = '*';
      if (keyboard[SCAN_9] && (repeat || !prevkeyboard[SCAN_9]))
        count = '(';
      if (keyboard[SCAN_FOWARD_SLASH] && (repeat || !prevkeyboard[SCAN_FOWARD_SLASH]))
        count = '?';
      if (keyboard[SCAN_SEMI] && (repeat || !prevkeyboard[SCAN_SEMI]))
        count = ':';
      if (keyboard[SCAN_MINUS] && (repeat || !prevkeyboard[SCAN_MINUS]))
        count = '_';
      if (keyboard[SCAN_EQUALS] && (repeat || !prevkeyboard[SCAN_EQUALS]))
        count = '+';
      if (keyboard[SCAN_PERIOD] && (repeat || !prevkeyboard[SCAN_PERIOD]))
        count = '>';
      if (keyboard[SCAN_COMMA] && (repeat || !prevkeyboard[SCAN_COMMA]))
        count = '<';
      if (keyboard[SCAN_BACK_SLASH] && (repeat || !prevkeyboard[SCAN_BACK_SLASH]))
        count = '|';
      if (keyboard[SCAN_APOS] && (repeat || !prevkeyboard[SCAN_APOS]))
        count = 34;
    }
  }
  if (keyboard[SCAN_NUMDEL] && (repeat || !prevkeyboard[SCAN_NUMDEL]))
    count = 9;
  if (keyboard[SCAN_DELETE] && (repeat || !prevkeyboard[SCAN_DELETE]))
    count = 9;
  if (keyboard[SCAN_BKSP] && (repeat || !prevkeyboard[SCAN_BKSP]))
    count = 10;
  if ((keyboard[SCAN_ENTER] && !prevkeyboard[SCAN_ENTER]) || (keyboard[SCAN_ESC] && !prevkeyboard[SCAN_ESC]))
    count = 11;
  if (keyboard[SCAN_TAB] && !prevkeyboard[SCAN_TAB])
    count = 12;

  if (keyboard[SCAN_INSERT] && (repeat || !prevkeyboard[SCAN_INSERT]))
    menuinputinsert ^= 1;
  if (keyboard[SCAN_HOME] && (repeat || !prevkeyboard[SCAN_HOME]))
  {
    menuinputcursorpos = 0;
    if (!keyboard[SCAN_SHIFT])
      menuinputselectpos = menuinputcursorpos;
  }
  if (keyboard[SCAN_END] && (repeat || !prevkeyboard[SCAN_END]))
  {
    menuinputcursorpos = strlen(menuinput);
    if (!keyboard[SCAN_SHIFT])
      menuinputselectpos = menuinputcursorpos;
  }
  if (keyboard[SCAN_LEFT] && (repeat || !prevkeyboard[SCAN_LEFT]))
  {
    if (menuinputcursorpos > 0)
      menuinputcursorpos--;
    if (!keyboard[SCAN_SHIFT])
      menuinputselectpos = menuinputcursorpos;
  }
  if (keyboard[SCAN_RIGHT] && (repeat || !prevkeyboard[SCAN_RIGHT]))
  {
    if (menuinputcursorpos < strlen(menuinput))
      menuinputcursorpos++;
    if (!keyboard[SCAN_SHIFT])
      menuinputselectpos = menuinputcursorpos;
  }

  if (menuinputselectpos < 0)
    menuinputselectpos = 0;
  if (menuinputselectpos > strlen(menuinput))
    menuinputselectpos = strlen(menuinput);
  if (menuinputcursorpos < 0)
    menuinputcursorpos = 0;
  if (menuinputcursorpos > strlen(menuinput))
    menuinputcursorpos = strlen(menuinput);

  return (count);
}

void addmenuinputchar(int charinput)
{
  int count;

  if (menuinputcursorpos >= 192)
    return;

  if (!menuinputinsert)
  {
    count = 192;
    while (count > menuinputcursorpos)
    {
      menuinput[count] = menuinput[count - 1];
      count--;
    }
  }
  menuinput[menuinputcursorpos] = charinput;
  menuinputcursorpos++;
  menuinputselectpos = menuinputcursorpos;
}

int deleteselectedtext(void)
{
  int count, count2;
  int textdeleted;
  int cursortemp;

  count2      = 0;
  textdeleted = 0;
  cursortemp  = menuinputcursorpos;
  for (count = 0; count < 192; count++)
  {
    if ((count >= menuinputselectpos && count < menuinputcursorpos)
        || (count >= menuinputcursorpos && count < menuinputselectpos))
    {
      if (cursortemp > count)
        cursortemp = count;
      textdeleted = 1;
    }
    else
    {
      menuinputtemp[count2] = menuinput[count];
      count2++;
    }
  }
  menuinputtemp[count2] = 0;
  strcpy(menuinput, menuinputtemp);

  menuinputcursorpos = cursortemp;

  if (menuinputcursorpos > strlen(menuinput))
    menuinputcursorpos = strlen(menuinput);
  menuinputselectpos = menuinputcursorpos;

  return (textdeleted);
}
