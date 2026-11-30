/* Demand-driven graphics adapter snapshot for the GPU widget.

   Velocity9x publishes read-only card facts (model, PCI IDs, video memory,
   clocks where its backend can read them safely) to C:\V9XDIAG\V9XHW.INI,
   section [Velocity9xHardware], at every driver load. That file is only
   trusted while the primary display's class instance loads the Velocity9x
   driver, because it survives switching to another driver. Clock values are shown only when the
   driver marks them valid; nothing here estimates or substitutes a clock.

   Video memory in use comes from DirectDraw's GetAvailableVidMem, which works
   with any DirectDraw driver. DDRAW.DLL is loaded at run time so W98DATA's
   import table is unchanged. */
#include <windows.h>
#include <ddraw.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "extras.h"
#include "gpu.h"

#define V9X_SECTION "Velocity9xHardware"
#define V9X_DRIVER "v9xdisp.drv"
#define VIDEO_SAMPLE_MINIMUM 5

typedef HRESULT (WINAPI *DIRECTDRAW_CREATE)(GUID*, LPDIRECTDRAW*, IUnknown*);
/* IID_IDirectDraw2, defined here so no GUID library is linked. */
static const GUID directDraw2 = {0xB3A6F3E0, 0x2B43, 0x11CF, {0xA2, 0xDE, 0x00, 0xAA, 0x00, 0xB9, 0x33, 0x56}};
static HMODULE ddraw;
static DIRECTDRAW_CREATE ddcreate;
static int ddrawTried;

static void text_field(FILE *f, const char *key, const char *value)
{
    fprintf(f, "%s:", key);
    js_string(f, value);
    fputc(',', f);
}

static void ini_text(const char *ini, const char *key, char *out, DWORD size)
{
    GetPrivateProfileStringA(V9X_SECTION, key, "", out, size, ini);
    out[size - 1] = 0;
}

/* Decimal INI value, or -1 when absent or not a plain non-negative number. */
static double ini_number(const char *ini, const char *key)
{
    char text[24];
    int i;
    ini_text(ini, key, text, sizeof(text));
    if (!text[0])
        return -1;
    for (i = 0; text[i]; i++)
        if (text[i] < '0' || text[i] > '9')
            return -1;
    return strtod(text, NULL);
}

static int pci_id(const char *s)
{
    int i;
    for (i = 0; i < 4; i++)
        if (!((s[i] >= '0' && s[i] <= '9') || (s[i] >= 'A' && s[i] <= 'F') || (s[i] >= 'a' && s[i] <= 'f')))
            return 0;
    return s[4] == 0;
}

void gpu_snapshot(FILE *f, const char *v9xIni, int velocity, const char *family, const char *windowsName,
                  const char *pciVendor, const char *pciDevice, DWORD ddTotal, DWORD ddFree)
{
    char adapter[96], vendor[24], device[24], status[24], relation[32], d3d[48], d3dMode[24], accel[48], gdi[48];
    double core = -1, memory = -1, onCard = -1;
    DEVMODEA mode;
    HDC dc;
    adapter[0] = vendor[0] = device[0] = status[0] = relation[0] = 0;
    d3d[0] = d3dMode[0] = accel[0] = gdi[0] = 0;
    if (velocity)
    {
        ini_text(v9xIni, "Adapter", adapter, sizeof(adapter));
        ini_text(v9xIni, "VendorId", vendor, sizeof(vendor));
        ini_text(v9xIni, "DeviceId", device, sizeof(device));
        /* The generic VESA package claims no chip; it records the PCI IDs apart. */
        if (!pci_id(vendor) || !pci_id(device))
        {
            ini_text(v9xIni, "PciVendorId", vendor, sizeof(vendor));
            ini_text(v9xIni, "PciDeviceId", device, sizeof(device));
        }
        if (!pci_id(vendor) || !pci_id(device))
            vendor[0] = device[0] = 0;
        ini_text(v9xIni, "ClockStatus", status, sizeof(status));
        if (!strcmp(status, "valid"))
        {
            core = ini_number(v9xIni, "CoreClockKHz");
            memory = ini_number(v9xIni, "MemoryClockKHz");
            ini_text(v9xIni, "CoreClockRelation", relation, sizeof(relation));
        }
        /* The card's own memory size: walked (Matrox) or read from the chip
           (S3, which marks it valid). VbeVramBytes is only what VBE reports. */
        onCard = ini_number(v9xIni, "VramMeasuredBytes");
        ini_text(v9xIni, "VideoMemoryStatus", status, sizeof(status));
        if (onCard <= 0 && !strcmp(status, "valid"))
            onCard = ini_number(v9xIni, "VideoMemoryBytes");
        ini_text(v9xIni, "Direct3D", d3d, sizeof(d3d));
        ini_text(v9xIni, "Direct3DMode", d3dMode, sizeof(d3dMode));
        ini_text(v9xIni, "Acceleration", accel, sizeof(accel));
        ini_text(v9xIni, "GdiAcceleration", gdi, sizeof(gdi));
    }
    /* Otherwise the IDs Windows enumerated the primary display under. */
    if (!vendor[0] && pci_id(pciVendor) && pci_id(pciDevice))
    {
        lstrcpynA(vendor, pciVendor, sizeof(vendor));
        lstrcpynA(device, pciDevice, sizeof(device));
    }
    fputs("var gpuInfo={", f);
    fprintf(f, "velocity:%d,", velocity != 0);
    text_field(f, "family", velocity && family ? family : "");
    text_field(f, "adapter", adapter[0] ? adapter : windowsName);
    text_field(f, "windows", windowsName);
    text_field(f, "vendor", vendor);
    text_field(f, "device", device);
    fprintf(f, "core:%.0f,memory:%.0f,shared:%d,", core, memory, !strcmp(relation, "shared-memory-clock"));
    fprintf(f, "vbeVram:%.0f,cardVram:%.0f,", velocity ? ini_number(v9xIni, "VbeVramBytes") : -1.0, onCard);
    text_field(f, "d3d", d3d);
    text_field(f, "d3dMode", d3dMode);
    text_field(f, "accel", accel);
    text_field(f, "gdi", gdi);
    memset(&mode, 0, sizeof(mode));
    mode.dmSize = sizeof(mode);
    EnumDisplaySettingsA(NULL, ENUM_CURRENT_SETTINGS, &mode);
    dc = GetDC(NULL);
    fprintf(f, "ddTotal:%lu,ddFree:%lu,width:%d,height:%d,bpp:%d,hz:%lu};\n", ddTotal, ddTotal ? ddFree : 0UL,
            GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN),
            dc ? GetDeviceCaps(dc, BITSPIXEL) * GetDeviceCaps(dc, PLANES) : 0, mode.dmDisplayFrequency);
    if (dc)
        ReleaseDC(NULL, dc);
}

static void registry_text(HKEY parent, const char *path, const char *value, char *out, DWORD size)
{
    HKEY key;
    DWORD type, length = size;
    out[0] = 0;
    if (RegOpenKeyExA(parent, path, 0, KEY_READ, &key))
        return;
    if (RegQueryValueExA(key, value, NULL, &type, (BYTE*)out, &length) || type != REG_SZ)
        out[0] = 0;
    out[size - 1] = 0;
    RegCloseKey(key);
}

/* Copies the four hex digits after `tag` in a PnP ID such as
   PCI\VEN_5333&DEV_8A01&..., or leaves `out` empty. */
static void pnp_field(const char *id, const char *tag, char *out)
{
    const char *p = strstr(id, tag);
    out[0] = 0;
    if (!p)
        return;
    lstrcpynA(out, p + strlen(tag), 5);
    if (!pci_id(out))
        out[0] = 0;
}

/* The primary display as Windows reports it. On Win98, DeviceKey names the
   active display class instance (measured on the 86Box ViRGE/DX guest,
   2026-11-30: Display\0001 while a stale Matrox entry held Display\0000), and
   SYSTEM.INI only says display.drv=pnpdrvr.drv, so neither the first class
   key nor SYSTEM.INI identifies the driver. */
static void primary_display(char *name, int nameSize, char *key, int keySize, char *vendor, char *device)
{
    DISPLAY_DEVICEA dd;
    BOOL (WINAPI * enumerate)(LPCSTR, DWORD, PDISPLAY_DEVICEA, DWORD);
    DWORD i;
    key[0] = vendor[0] = device[0] = 0;
    adapter_name(name, nameSize);
    enumerate = (void*)GetProcAddress(GetModuleHandleA("USER32.DLL"), "EnumDisplayDevicesA");
    if (!enumerate)
        return;
    for (i = 0; i < 16; i++)
    {
        memset(&dd, 0, sizeof(dd));
        dd.cb = sizeof(dd);
        if (!enumerate(NULL, i, &dd, 0))
            break;
        if (dd.StateFlags & DISPLAY_DEVICE_PRIMARY_DEVICE)
        {
            lstrcpynA(key, dd.DeviceKey, keySize);
            if (!strncmp(dd.DeviceID, "PCI\\", 4))
            {
                pnp_field(dd.DeviceID, "VEN_", vendor);
                pnp_field(dd.DeviceID, "DEV_", device);
            }
            return;
        }
    }
}

/* Velocity9x is active when the primary display's class instance loads its
   driver; that instance also carries the package family. XP's DeviceKey is a
   video service key with no DEFAULT\drv, so this is Win9x only by design. */
static int velocity_active(const char *classKey, char *family, DWORD size)
{
    char path[160], driver[64];
    family[0] = 0;
    if (!(GetVersion() & 0x80000000UL) || !classKey[0] || strlen(classKey) > sizeof(path) - 10)
        return 0;
    sprintf(path, "%s\\DEFAULT", classKey);
    registry_text(HKEY_LOCAL_MACHINE, path, "drv", driver, sizeof(driver));
    if (lstrcmpiA(driver, V9X_DRIVER))
        return 0;
    registry_text(HKEY_LOCAL_MACHINE, classKey, "V9xFamily", family, size);
    return 1;
}

/* One short-lived DirectDraw object per sample: no cooperative level, no
   surfaces, released at once. DDRAW.DLL itself stays loaded, since repeated
   load and unload of it is not something Windows 98 programs normally do. */
static void video_memory(DWORD *total, DWORD *available)
{
    LPDIRECTDRAW dd = NULL;
    LPDIRECTDRAW2 dd2 = NULL;
    DDSCAPS caps;
    *total = *available = 0;
    if (!ddrawTried)
    {
        ddrawTried = 1;
        ddraw = LoadLibraryA("DDRAW.DLL");
        if (ddraw)
            ddcreate = (DIRECTDRAW_CREATE)GetProcAddress(ddraw, "DirectDrawCreate");
    }
    if (!ddcreate || ddcreate(NULL, &dd, NULL) != DD_OK || !dd)
        return;
    if (dd->lpVtbl->QueryInterface(dd, &directDraw2, (void**)&dd2) == DD_OK && dd2)
    {
        memset(&caps, 0, sizeof(caps));
        caps.dwCaps = DDSCAPS_VIDEOMEMORY;
        if (dd2->lpVtbl->GetAvailableVidMem(dd2, &caps, total, available) != DD_OK || *available > *total)
            *total = *available = 0;
        dd2->lpVtbl->Release(dd2);
    }
    dd->lpVtbl->Release(dd);
}

void gpu_collect(FILE *f, int enabled, int seconds)
{
    static DWORD sampled, total, available;
    char family[32], name[160], classKey[160], vendor[8], device[8];
    int velocity;
    if (!enabled)
    {
        sampled = 0;
        fputs("var gpuInfo={};\n", f);
        return;
    }
    if (seconds < VIDEO_SAMPLE_MINIMUM)
        seconds = VIDEO_SAMPLE_MINIMUM;
    if (!sampled || GetTickCount() - sampled >= (DWORD)seconds * 1000)
    {
        video_memory(&total, &available);
        sampled = GetTickCount();
    }
    primary_display(name, sizeof(name), classKey, sizeof(classKey), vendor, device);
    velocity = velocity_active(classKey, family, sizeof(family));
    gpu_snapshot(f, GPU_V9X_INI, velocity, family, name, vendor, device, total, available);
}

void gpu_stop(void)
{
    if (ddraw)
        FreeLibrary(ddraw);
    ddraw = NULL;
    ddcreate = NULL;
    ddrawTried = 0;
}
