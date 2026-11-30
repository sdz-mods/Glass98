/* Exactly one reusable worker. A blocked power query must neither stall the
   collector nor create a queue of threads. Query storage has process lifetime.
   Request/completion events transfer ownership of pending between the threads. */
static HANDLE powerThread, powerRequest, powerDone;
static SYSTEM_POWER_STATUS powerPending, powerCached;
static DWORD powerLastAttempt, powerLastSuccess, powerCompletedTick;
static int powerHaveAttempt, powerHaveCache, powerBusy, powerValid;

static void power_do_query(void)
{
    memset(&powerPending, 255, sizeof(powerPending));
    powerValid = GetSystemPowerStatus(&powerPending) != FALSE;
    powerCompletedTick = GetTickCount();
    SetEvent(powerDone);
}
static DWORD WINAPI power_query(void *unused)
{
    (void)unused;
    while (WaitForSingleObject(powerRequest, INFINITE) == WAIT_OBJECT_0)
        power_do_query();
    return 0;
}
static int power_start(void)
{
    DWORD threadId;
    if (powerThread)
        return 1;
    powerRequest = CreateEventA(NULL, FALSE, FALSE, NULL);
    powerDone = CreateEventA(NULL, FALSE, FALSE, NULL);
    if (powerRequest && powerDone)
        powerThread = CreateThread(NULL, 0, power_query, NULL, 0, &threadId);
    if (powerThread)
        return 1;
    if (powerRequest) CloseHandle(powerRequest);
    if (powerDone) CloseHandle(powerDone);
    powerRequest = powerDone = NULL;
    return 0;
}
static void power_read(SYSTEM_POWER_STATUS *out, int enabled)
{
    DWORD now = GetTickCount();
    if (powerBusy && WaitForSingleObject(powerDone, 0) == WAIT_OBJECT_0)
    {
        if (powerValid)
        {
            powerCached = powerPending;
            powerLastSuccess = powerCompletedTick;
            powerHaveCache = 1;
        }
        else
            powerHaveCache = 0;
        powerBusy = 0;
    }
    memset(out, 255, sizeof(*out));
    if (!enabled)
    {
        powerHaveCache = 0;
        return;
    }
    if (powerHaveCache && now - powerLastSuccess <= 15000)
        *out = powerCached;
    if (!powerBusy && (!powerHaveAttempt || now - powerLastAttempt >= 5000))
    {
        powerHaveAttempt = 1;
        powerLastAttempt = now;
        if (power_start())
            powerBusy = SetEvent(powerRequest) != FALSE;
    }
}
