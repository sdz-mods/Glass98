/* gpu_snapshot against Velocity9x V9XHW.INI shapes taken from real captures. */
#include <windows.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/bridge/gpu.h"

/* Same escaping as extras.c, which this test does not link. */
void js_string(FILE *f, const char *s)
{
    const unsigned char *p = (const unsigned char*)s;
    fputc('\'', f);
    for (; *p; p++)
    {
        if (*p < 32 || *p >= 127 || *p == '\'' || *p == '\\' || *p == '<')
            fprintf(f, "\\x%02x", *p);
        else
            fputc(*p, f);
    }
    fputc('\'', f);
}
void adapter_name(char *gpu, int size)
{
    lstrcpynA(gpu, "unused", size);
}

static char output[4096];

static void snapshot(const char *ini, int velocity, DWORD total, DWORD available)
{
    FILE *f = fopen("gpu-test.js", "wb");
    size_t n;
    assert(f);
    gpu_snapshot(f, ini, velocity, "s3", "Windows <name>", "102B", "051A", total, available);
    fclose(f);
    f = fopen("gpu-test.js", "rb");
    assert(f);
    n = fread(output, 1, sizeof(output) - 1, f);
    output[n] = 0;
    fclose(f);
}

static void expect(const char *text)
{
    if (!strstr(output, text))
    {
        printf("missing %s in\n%s\n", text, output);
        assert(0);
    }
}

static void write_ini(const char *path, const char *body)
{
    FILE *f = fopen(path, "wb");
    assert(f);
    fputs(body, f);
    fclose(f);
}

int main(void)
{
    char ini[MAX_PATH];
    GetFullPathNameA("V9XHW.INI", sizeof(ini), ini, NULL);
    /* S3 ViRGE/DX: the one backend that publishes a valid, shared clock. */
    write_ini(ini, "[Velocity9xHardware]\r\nSchemaVersion=1\r\nAdapter=S3 ViRGE/DX\r\nVendorId=5333\r\nDeviceId=8A01\r\n"
              "ClockDetector=s3-virge-pll-v1\r\nClockStatus=valid\r\nCoreClockKHz=75170\r\nMemoryClockKHz=75170\r\n"
              "CoreClockRelation=shared-memory-clock\r\nAcceleration=directdraw-fill-copy\r\nDirect3D=hardware-virge\r\n"
              "VbeVramBytes=4194304\r\nGdiAcceleration=none\r\nDirect3DMode=hardware\r\n");
    snapshot(ini, 1, 4194304, 1048576);
    expect("var gpuInfo={velocity:1,family:'s3',adapter:'S3 ViRGE/DX',windows:'Windows \\x3cname>'");
    expect("vendor:'5333',device:'8A01',core:75170,memory:75170,shared:1,vbeVram:4194304,cardVram:-1,");
    expect("d3d:'hardware-virge',d3dMode:'hardware',accel:'directdraw-fill-copy',gdi:'none',ddTotal:4194304,ddFree:1048576,");
    /* Velocity9x 1.2 S3 schema, as the 86Box ViRGE/DX guest wrote it on
       2026-11-30: the chip's own memory size replaces VbeVramBytes. */
    write_ini(ini, "[Velocity9xHardware]\r\nAdapter=S3 ViRGE/DX 86C375\r\nVendorId=5333\r\nDeviceId=8A01\r\n"
              "VideoMemoryBytes=4194304\r\nVideoMemoryStatus=valid\r\nClockStatus=valid\r\nCoreClockKHz=56079\r\n"
              "MemoryClockKHz=56079\r\nCoreClockRelation=shared-memory-clock\r\n");
    snapshot(ini, 1, 4194304, 1048576);
    expect("core:56079,memory:56079,shared:1,vbeVram:-1,cardVram:4194304,");
    write_ini(ini, "[Velocity9xHardware]\r\nVideoMemoryBytes=4194304\r\nVideoMemoryStatus=unavailable\r\n");
    snapshot(ini, 1, 0, 0);
    expect("vbeVram:-1,cardVram:-1,");
    /* Generic VESA: no chip claimed, PCI IDs apart, clocks unavailable, and a
       stray clock value must not be shown while the status says unavailable. */
    write_ini(ini, "[Velocity9xHardware]\r\nAdapter=Generic VESA adapter (no chip-specific support)\r\n"
              "VendorId=unclaimed\r\nDeviceId=unclaimed\r\nPciVendorId=1002\r\nPciDeviceId=6611\r\n"
              "ClockStatus=unavailable\r\nCoreClockKHz=500000\r\nVbeVramBytes=50331648\r\nVramMeasuredBytes=bad\r\n");
    snapshot(ini, 1, 0, 0);
    expect("vendor:'1002',device:'6611',core:-1,memory:-1,shared:0,vbeVram:50331648,cardVram:-1,");
    expect("ddTotal:0,ddFree:0,");
    /* Another driver is active: a stale Velocity9x file is ignored entirely. */
    snapshot(ini, 0, 8388608, 4194304);
    expect("velocity:0,family:'',adapter:'Windows \\x3cname>'");
    expect("vendor:'102B',device:'051A',core:-1,memory:-1,shared:0,vbeVram:-1,cardVram:-1,d3d:'',");
    expect("ddTotal:8388608,ddFree:4194304,");
    /* Velocity9x active but its file missing: fall back to the Windows name. */
    DeleteFileA(ini);
    snapshot(ini, 1, 0, 0);
    expect("adapter:'Windows \\x3cname>'");
    expect("vendor:'102B',device:'051A',core:-1,");
    puts("PASS: GPU snapshot from Velocity9x hardware facts");
    return 0;
}
