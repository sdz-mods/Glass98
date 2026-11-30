#ifndef GLASS98_GPU_H
#define GLASS98_GPU_H
#include <windows.h>
#include <stdio.h>
#define GPU_V9X_INI "C:\\V9XDIAG\\V9XHW.INI"
void gpu_collect(FILE *f, int enabled, int seconds);
void gpu_stop(void);
/* Writes one gpuInfo snapshot. Separate from gpu_collect so tests can supply
   the INI path and DirectDraw figures without touching the live system. */
void gpu_snapshot(FILE *f, const char *v9xIni, int velocity, const char *family, const char *windowsName,
                  const char *pciVendor, const char *pciDevice, DWORD ddTotal, DWORD ddFree);
#endif
