#ifndef GISH_MENU_MENU_H
#define GISH_MENU_MENU_H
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

#include <stdarg.h>

#define MAXMENUITEMS 256
#define MO_HOTKEY 1
#define MO_HIGHLIGHT 2
#define MO_INTINPUT 3
#define MO_UINTINPUT 4
#define MO_FLOATINPUT 5
#define MO_STRINGINPUT 6
#define MO_FUNCTION 7
#define MO_TOGGLE 8
#define MO_SET 9
#define MO_REPEAT 10
#define MO_IMAGE 11
#define MO_RESIZE 12
#define MO_CURSOR 13
#define MO_BACKGROUND 14
#define MO_HOTKEYLETTER 15
#define MO_PADBUTTON 16
#define MO_NOSEL 17

/* Logical pad buttons for MO_PADBUTTON / btnlabel().  Values 0-11 are the
   SDL_VitaJoystick enumeration order (see joylabel()); CONFIRM/CANCEL are
   resolved through the system enter-button assignment (Cross/Circle swap
   on Japanese consoles), so call sites never branch on region. */
enum
{
  VBTN_TRIANGLE = 0,
  VBTN_CIRCLE   = 1,
  VBTN_CROSS    = 2,
  VBTN_SQUARE   = 3,
  VBTN_L1       = 4,
  VBTN_R1       = 5,
  VBTN_DOWN     = 6,
  VBTN_LEFT     = 7,
  VBTN_UP       = 8,
  VBTN_RIGHT    = 9,
  VBTN_SELECT   = 10,
  VBTN_START    = 11,
  VBTN_CONFIRM  = 100,
  VBTN_CANCEL   = 101
};

void checkmenuitems(void);
void drawmenuitems(void);
void createmenuitem(char *label, int x, int y, int textsize, float r, float g, float b, float a);
void setmenuitem(int option, ...);
void createmenuitemempty(void);
void resetmenuitems(void);
void setupmenuitems(void);
void menutextbox(void);
void menutoggle(void);
void menuset(void);
int getinputletter(int repeat, int inputflags);
void addmenuinputchar(int charinput);
int deleteselectedtext(void);

typedef struct
{
  char label[64];
  int x;
  int y;
  int textsize;
  float r;
  float g;
  float b;
  int type;
  int sizex;
  int sizey;
  int hotkey;
  /* Letter of the label that drawmenuitems() draws at full brightness.  0 means
     "work it out from keyboardlabel[hotkey]" (see MO_HOTKEYLETTER).  Needed
     because the port's keyboardlabel[] holds pad-button glyphs for A/S/D/Space
     (0x84-0x87, isage's additions to font00) and nothing at all for Esc. */
  int hotkeyletter;
  int repeat;
  int highlight;
  int prevhighlight;
  /* Physical SDL joystick button that activates this item on press edge,
     -1 for none.  Set with MO_PADBUTTON. */
  int padbutton;
  /* Item takes no part in pad navigation (Back/Cancel-style actions bound
     straight to a button) but stays clickable.  Set with MO_NOSEL. */
  int nosel;
  int prevactive;
  int active;
  int value;
  int inputtype;
  int texturenum;
  int cursornum;
  int background;
  void *inputpointer;
  void (*function)();
} _menuitem;

extern int numofmenuitems;
extern _menuitem menuitem[MAXMENUITEMS];

extern int menuinputkeyboard;
extern int menuinputselectpos;
extern int menuinputcursorpos;
extern int menuinputinsert;
extern char menuinput[256];
extern char menuinputtemp[256];

extern int joymenunum;
extern int joystickmenu;

extern int currentmenuitem;

extern char keyboardlabel[323][16];

char *joylabel(int button);
int   menubtnresolve(int btn);
int   menuconfirmbutton(void);
int   menucancelbutton(void);
char *btnlabel(int btn, const char *text);

#endif /* GISH_MENU_MENU_H */
