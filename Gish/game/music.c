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

#if defined(LINUX) || defined(MAC)
#include <unistd.h>
#endif

#include "../audio/audio.h"
#include "../game/config.h"
#include "../game/game.h"
#include "../game/music.h"
#include "../game/options.h"
#include "../sdl/sdl.h"
#include <limits.h>
#include <pthread.h>
#ifdef __vita__
#include <psp2/kernel/cpu.h>
#include <psp2/kernel/threadmgr.h>
#endif

#include <stdlib.h>
#include <string.h>

_oggmemoryfile oggmemoryfile[16];
/* Game state stays on the main thread. The worker exclusively owns the
   decoder, cursor and OpenAL music queue from startup until join. Never
   hold the command lock while decoding or calling OpenAL. */
static pthread_t worker;
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t wake = PTHREAD_COND_INITIALIZER;
static int started, quitting, requested = -1, finished;
static unsigned generation;
static float gain;

static void closemusic(void)
{
  alSourceStop(oggsource);
  alSourcei(oggsource, AL_BUFFER, 0);
  ov_clear(&oggstream[0]);
}

static int openmusic(int song, float volume)
{
  _oggmemoryfile *file = &oggmemoryfile[song];
  ov_callbacks callbacks = {vorbisread, vorbisseek, vorbisclose, vorbistell};
  int queued = 0;

  file->dataread = 0;
  if (!file->data || ov_open_callbacks(file, &oggstream[0], NULL, 0, callbacks) < 0)
    return 0;
  vorbisinfo = ov_info(&oggstream[0], -1);
  if (!vorbisinfo)
  {
    ov_clear(&oggstream[0]);
    return 0;
  }
  oggformat = vorbisinfo->channels == 1 ? AL_FORMAT_MONO16 : AL_FORMAT_STEREO16;
  while (queued < OGGINITBUFFERS && streamogg(oggbuffer[queued]))
    queued++;
  if (!queued)
  {
    ov_clear(&oggstream[0]);
    return 0;
  }
  alSourceQueueBuffers(oggsource, queued, oggbuffer);
  alSourcei(oggsource, AL_SOURCE_RELATIVE, AL_TRUE);
  alSourcef(oggsource, AL_GAIN, volume);
  alSourcePlay(oggsource);
  return 1;
}

static void *musicworker(void *unused)
{
  unsigned current = 0;
  int playing = 0;
  float volume = 0.0f;
  (void)unused;
#ifdef __vita__
  sceKernelChangeThreadCpuAffinityMask(sceKernelGetThreadId(),
                                      SCE_KERNEL_CPU_MASK_USER_1 | SCE_KERNEL_CPU_MASK_USER_2);
#endif
  for (;;)
  {
    pthread_mutex_lock(&lock);
    while (!quitting && !playing && generation == current)
      pthread_cond_wait(&wake, &lock);
    int stop = quitting;
    unsigned next = generation;
    int song = requested;
    float target = gain;
    pthread_mutex_unlock(&lock);

    if (stop || next != current)
    {
      if (playing)
        closemusic();
      if (stop)
        break;
      current = next;
      volume = target;
      playing = song >= 0 && openmusic(song, volume);
    }
    else
    {
      if (target != volume)
      {
        volume = target;
        alSourcef(oggsource, AL_GAIN, volume);
      }
      if (!updateogg())
      {
        closemusic();
        playing = 0;
        /* Only signal EOF completion when an active track finishes playing,
           not when openmusic() failed (e.g. missing .ogg), avoiding a 60 Hz
           retry spin-loop in checkmusic(). */
        pthread_mutex_lock(&lock);
        if (generation == current)
          finished = 1;
        pthread_mutex_unlock(&lock);
      }
    }

    if (playing)
      SDL_Delay(10);
  }
  return NULL;
}

void setmusicgain(float volume)
{
  pthread_mutex_lock(&lock);
  gain = volume;
  pthread_mutex_unlock(&lock);
}

void checkmusic(void)
{
  if (!started)
    return;
  if (!config.sound || !option.sound || !option.music || game.songnum < 0)
    game.songnum = -1;
  else if (game.songnum > 8)
    game.songnum = 0;

  pthread_mutex_lock(&lock);
  if (finished && game.songnum == requested)
    game.songnum = -1;
  if (game.songnum != requested)
  {
    requested = game.songnum;
    gain = 0.3f * option.musicvolume;
    finished = 0;
    generation++;
    pthread_cond_signal(&wake);
  }
  game.currentsongnum = requested;
  pthread_mutex_unlock(&lock);
}

void shutdownmusic(void)
{
  if (started)
  {
    pthread_mutex_lock(&lock);
    quitting = 1;
    pthread_cond_signal(&wake);
    pthread_mutex_unlock(&lock);
    pthread_join(worker, NULL);
    started = 0;
  }
  for (int i = 0; i < 9; i++)
  {
    free(oggmemoryfile[i].data);
    oggmemoryfile[i] = (_oggmemoryfile){0};
  }
}

void loadoggs(void)
{
  static const char *names[] = {
    "music/sewer.ogg", "music/cave.ogg", "music/hell.ogg", "music/egypt.ogg",
    "music/church.ogg", "music/boss.ogg", "data/async.dat", "music/versus.ogg", "music/intro.ogg"
  };
  if (!soundenabled || started)
    return;
  for (int i = 0; i < 9; i++)
  {
    char filepath[256];
    if (snprintf(filepath, sizeof(filepath), "%s%s", gishDataPath, names[i]) >= (int)sizeof(filepath))
      continue;
    FILE *fp = fopen(filepath, "rb");
    if (!fp)
      continue;
    fseek(fp, 0, SEEK_END);
    long size = ftell(fp);
    rewind(fp);
    if (size > 0 && size <= INT_MAX)
    {
      char *data = malloc(size);
      if (data && fread(data, 1, size, fp) == (size_t)size)
        oggmemoryfile[i] = (_oggmemoryfile){data, (int)size, 0};
      else
        free(data);
    }
    fclose(fp);
  }

  requested = -1;
  quitting = finished = generation = 0;
  pthread_attr_t attr;
  pthread_attr_init(&attr);
  pthread_attr_setstacksize(&attr, 256 * 1024);
  started = pthread_create(&worker, &attr, musicworker, NULL) == 0;
  pthread_attr_destroy(&attr);
  if (!started)
  {
    TO_DEBUG_LOG("Could not start music thread\n");
    shutdownmusic();
  }
}

size_t vorbisread(void *ptr, size_t bytesize, size_t sizetoread, void *datasource)
{
  _oggmemoryfile *file = datasource;
  if (!bytesize)
    return 0;
  size_t available = (file->datasize - file->dataread) / bytesize;
  if (sizetoread > available)
    sizetoread = available;
  size_t bytes = sizetoread * bytesize;
  memcpy(ptr, file->data + file->dataread, bytes);
  file->dataread += bytes;
  return sizetoread;
}

int vorbisseek(void *datasource, ogg_int64_t offset, int whence)
{
  _oggmemoryfile *file = datasource;
  int base;
  switch (whence)
  {
    case SEEK_SET: base = 0; break;
    case SEEK_CUR: base = file->dataread; break;
    case SEEK_END: base = file->datasize; break;
    default: return -1;
  }
  if (offset < -base || offset > file->datasize - base)
    return -1;
  file->dataread = base + (int)offset;
  return 0;
}

int vorbisclose(void *datasource)
{
  return 0;
}

long vorbistell(void *datasource)
{
  _oggmemoryfile *vorbisdata;

  vorbisdata = (_oggmemoryfile *)datasource;

  return (vorbisdata->dataread);
}
