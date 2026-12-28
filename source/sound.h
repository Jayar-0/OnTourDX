#pragma once
#include <stdint.h>
#include <wchar.h>
enum { DX_HZ=48000 };
/* The audio thread owns playback. Only the producer touches the DS state. */
int dxOpen(int preset);
void dxClose(void);
int dxSend(const int16_t *in, unsigned count);
unsigned dxBuffered(void);
unsigned dxUnderruns(void);
int dxTest(int level);
const char *dxDevice(void);
int dxTime(void);
int dxAlive(void);
int dxPulses(int level);
#ifdef DX_AUDIO_QA
void dxRender(int16_t *buffer,unsigned frames);
#endif
