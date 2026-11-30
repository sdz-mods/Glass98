#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
static DWORD clockNow;static int starts,closes,finished,failCreate,queries,valid=1,eventCount;
static DWORD fake_tick(void){return clockNow;}
static BOOL WINAPI fake_power(LPSYSTEM_POWER_STATUS p){memset(p,0,sizeof(*p));p->BatteryLifePercent=77;return valid;}
static HANDLE WINAPI fake_create(LPSECURITY_ATTRIBUTES a,DWORD n,LPTHREAD_START_ROUTINE r,LPVOID arg,DWORD flags,LPDWORD id){starts++;if(!id){puts("FAIL: Win98 requires thread ID output");exit(2);}return failCreate?NULL:(HANDLE)1;}
static HANDLE WINAPI fake_event(LPSECURITY_ATTRIBUTES a,BOOL manual,BOOL initial,LPCSTR name){eventCount++;return (HANDLE)(2+(eventCount-1)%2);}
static BOOL WINAPI fake_set(HANDLE h){if(h==(HANDLE)2)queries++;else finished=1;return TRUE;}
static DWORD WINAPI fake_wait(HANDLE h,DWORD ms){if(h==(HANDLE)3&&finished){finished=0;return WAIT_OBJECT_0;}return WAIT_TIMEOUT;}
static BOOL WINAPI fake_close(HANDLE h){closes++;return TRUE;}
#define GetTickCount fake_tick
#define GetSystemPowerStatus fake_power
#define CreateThread fake_create
#define CreateEventA fake_event
#define SetEvent fake_set
#define WaitForSingleObject fake_wait
#define CloseHandle fake_close
#include "../src/bridge/powerprobe.h"
#define CHECK(x) if(!(x)){printf("FAIL line %d\n",__LINE__);return 1;}
int main(void){SYSTEM_POWER_STATUS p;int i;
 failCreate=1;power_read(&p,1);CHECK(starts==1&&closes==2&&!powerThread&&p.BatteryLifePercent==255);
 power_read(&p,1);CHECK(starts==1);clockNow+=5000;failCreate=0;power_read(&p,1);CHECK(starts==2&&queries==1);
 for(i=0;i<1000;i++){clockNow+=100;power_read(&p,1);}CHECK(starts==2&&queries==1);
 power_do_query();power_read(&p,1);CHECK(p.BatteryLifePercent==77&&starts==2&&queries==2);
 clockNow+=16000;power_read(&p,1);CHECK(p.BatteryLifePercent==255&&queries==2);
 valid=0;power_do_query();power_read(&p,1);CHECK(p.BatteryLifePercent==255&&queries==3);
 power_do_query();power_read(&p,0);CHECK(queries==3&&!powerHaveCache);
 valid=1;
 for(i=0;i<1000;i++){clockNow+=5000;power_read(&p,1);power_do_query();power_read(&p,1);CHECK(p.BatteryLifePercent==77);}
 CHECK(starts==2&&eventCount==4&&closes==2);
 puts("PASS: blocked call bounded; 1000 completed queries reuse one worker; failure, stale cache, disable, creation failure and retry throttle");return 0;}
