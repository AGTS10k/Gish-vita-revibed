#ifndef GISH_VIDEO_TEXTURE_H
#define GISH_VIDEO_TEXTURE_H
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

#include "../video/opengl.h"

int loadtexturetga(int texturenum, char *filename, int mipmap, int wraps, int wrapt, int magfilter, int minfilter);
int loadtexturetga_app(int texturenum, char *filename, int mipmap, int wraps, int wrapt, int magfilter, int minfilter);
int loadtexturetga_anim(int texturenum, char *filename, int mipmap, int wraps, int wrapt, int magfilter, int minfilter);
int loadtexturetga_internal(int texturenum, char *filename, int mipmap, int wraps, int wrapt, int magfilter,
                            int minfilter, char *path);
void loadtexturetgapartial(int texturenum, char *filename, int startx, int starty, int sizex, int sizey);
extern unsigned char *texturemem;
extern int texturememlen;
void generatemipmap(int texturenum);
void setuptexture(int texturenum);
void ensuretiletexture(int slot);
void setupleveltexture(int texturenum);
void resetglcontext(void);
void primeglzsbuffer(void);
void unloadtexture(int texturenum);
int  buildlevelatlas(void);
void freelevelatlaspixels(void);
void settexturefiltering(int nearest);

/* Level-tile atlas: every 32x32 block texture is packed into one texture, so
   a whole level pass binds one texture instead of one per block.  Indices are
   block numbers (1..255); a block is only marked usable when its texture is
   exactly 32x32 and has pixel data.  uv[] is {u0,v0,u1,v1}.  The atlas has a
   dedicated GL texture name (levelatlas_glname), deliberately NOT a slot in
   texture[]: animations grow upward from 1024 and the editor temp tileset
   uses 1792..2047, so any fixed slot could eventually be overwritten. */
extern GLuint levelatlas_glname;
extern int    levelatlas_ready;
extern int    levelatlas_use[256];
extern float  levelatlas_uv[256][4];

typedef struct
{
  int sizex;
  int sizey;
  int mipmaplevels;
  int format;
  int wraps;
  int wrapt;
  int magfilter;
  int minfilter;
  int isalpha;
  int alphamap;
  int normalmap;
  int glossmap;
  GLuint glname;
  unsigned int *rgba[16]; // XXX: use uint32_t
  int glnamenormal;
  unsigned int *normal[16]; // XXX: use uint32_t
  int glnamegloss;
  unsigned char *gloss[16];
  char filename[256];
} _texture;

typedef struct
{
  unsigned char imagetypecode;
  short int imagewidth;
  short int imageheight;
  unsigned char pixeldepth;
  unsigned int imagedata[1024 * 1024];
} _tgaheader;

extern char lasttextureloaded[32];
extern _texture texture[2048];
extern _tgaheader tgaheader;
extern int nearestfiltering;

#endif /* GISH_VIDEO_TEXTURE_H */
