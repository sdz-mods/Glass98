# Telemetry helper

`W98DATA.EXE` is a native process with a hidden message window for normal
Windows shutdown handling. `/register` starts it and adds its current-user
Run entry; `/unregister` removes that entry, stops it and removes `DATA.JS`.
A named mutex prevents duplicate sampler processes.

In the release build, CPU and RAM sampling runs once per second while System
or Performance is enabled. Disabling both stops core collection and removes
its snapshot. Optional device collectors publish `EXTRA.JS` from a worker
thread and run only when needed by enabled widgets or a manager discovery
request. Refresh settings control display updates; disk capacity queries also
follow their effective refresh interval.

On XP, network display names come from the network-class `DriverDesc` whose
`NetCfgInstanceId` matches the IP Helper adapter GUID. This avoids stale names
retained by Packet Scheduler after a driver replacement. If the lookup fails,
the IP Helper description is retained. Win98 continues to use IP Helper directly;
adapter identities and traffic counters are unchanged.

Memory details, screensaver state and plain-text clipboard previews are collected
only while their corresponding widgets are enabled. The largest free virtual
block is measured in the collector's address space at most once every ten seconds.
Clipboard previews contain at most 2048 bytes and are removed from the snapshot
when the widget is disabled; normal collector shutdown removes `EXTRA.JS`.

The GPU snapshot is collected only while the GPU widget is enabled. Video
memory comes from a short-lived DirectDraw object (`GetAvailableVidMem`, no
cooperative level or surfaces) created at most once every five seconds;
`DDRAW.DLL` is loaded at run time, so it is not an import. The adapter name and
PCI IDs come from the primary display device (`EnumDisplayDevicesA`). On Win98
its `DeviceKey` names the active display class instance; when that instance's
`DEFAULT\drv` is `v9xdisp.drv`, the card facts the Velocity9x driver publishes
in `C:\V9XDIAG\V9XHW.INI` (section `[Velocity9xHardware]`) are added.
`SYSTEM.INI` is not used: with Plug and Play it names `pnpdrvr.drv`, and stale
class instances from earlier cards remain in the registry. Clock and memory
values are passed on only when that file marks them `valid`. The file is ignored
while another driver is active, since it survives a driver change.

CD commands, status queries and device cleanup run on the same worker thread.
Shutdown and drive changes explicitly stop playback before closing the MCI device.
Local album and track names are read from `CDTITLES.INI` using the disc identity.
When `CDMETA.DAT` is installed, the worker reads the disc layout once and performs
an indexed offline lookup. It restores MCI's playback time format after querying
the layout. Matching album/track data stays cached until the disc or selected
edition changes; manual INI values override it. The catalog is never loaded in
full. `CDLOOKUP.TMP` supplies the current titles to the editor without modifying
the user's saved entries. Mixed audio/data discs are left to manual matching.

The HTML desktop polls local snapshots once per second and renders each widget
at its configured interval, or the global override. Native telemetry does not
run inside Explorer. Core data older than ten seconds is treated as unavailable;
extra data expires after fifteen seconds. CPU frequency detection is attempted
only once per helper process, even if core collection is disabled and reenabled.

`DATA.JS` contains a timestamp and a pipe-delimited snapshot: CPU percentage
(-1 when unavailable), Windows memory load, physical total/available KiB,
page-file total/available KiB, virtual total/available KiB, CPU brand, vendor,
family, model, stepping, OS processor count, frequency in MHz and frequency kind
(1: base, 2: startup estimate, 3: TSC reference rate). The desktop displays
physical-memory usage, not the separate Windows memory-load value.

On Win98, CPU usage follows the installer's choice in `[CPU] Method` in `WIDGETS.INI`:
`VxD` opens the resident `G98CPU` device and calculates busy time from VMM
system-thread time and VTD elapsed time; `Legacy` reads the Win9x system
counter without extra averaging. VxD mode avoids the registry counter's
incorrect readings after multimedia timer-resolution changes. The driver
does not change timer resolution, install hooks or poll in the background.

If the selected driver cannot be opened or returns invalid data, CPU usage
is unavailable (-1); the collector does not silently switch to the legacy
counter. This also applies before the first restart after driver installation.
Stopping collection closes the device handle. Resuming takes a fresh baseline;
invalid intervals and long gaps are discarded, and counter wraparound is handled.

CPUID is guarded by an EFLAGS ID-bit test. Processor identification uses the brand
string when available, with vendor/signature and cache-based fallbacks.

Snapshot strings escape JavaScript metacharacters. Core snapshot strings also
replace control and non-ASCII characters. Completed temporary files are closed
before publication. Win9x has no ReplaceFile, so publication uses delete/move;
the desktop tolerates a missing snapshot and retries on its next poll.

Fullscreen DOS detection uses the foreground Win98 `tty` window's iconic state
and empty client rectangle. A transient missing foreground preserves the last
state. The writer checks every 250 ms and publishes `RUNSTATE.JS` only on
startup or a state transition. While paused, the extra collector sleeps on
its stop/wake events, CPU and file-activity counters are stopped, and the
resource helper exits. CD ownership is retained without issuing a stop command.
The desktop reads only `RUNSTATE.JS` while paused and resets graph history on
resume. Existing API calls finish cooperatively; threads are not suspended.

On Win98, the Processes widget uses `processes.c` and `procmeter.h`. It enumerates process
names and reads cumulative per-process VxD counters at its effective refresh
interval, keeps only the top five live processes, and publishes them in
`EXTRA.JS`. Percentages measure elapsed CPU time, not thread counts or a share
of the busiest process. Completed worker threads remain included in their
parent's counters. Process generations prevent PID reuse from inheriting CPU
time. Disabling the widget or entering a fullscreen DOS pause closes its
accounting handle; resume takes a fresh baseline. The fixed five-row
view does not resize while collecting the first sample or showing an error.

Win98 process accounting requires the matching G98CPU.VXD and a restart after a driver
update. The user-space startup mapping uses Windows 98 TDB layout fields, checks
ownership and reads through ReadProcessMemory. It does not load another driver
or depend on KernelEx. See `../vxd/g98cpu.h` for the versioned protocol.

On XP, `ntstats.h` resolves GetSystemTimes and GlobalMemoryStatusEx at runtime.
CPU usage is the change in kernel-plus-user time minus idle time, divided by
the change in kernel-plus-user time. Kernel time includes idle time. Windows
aggregates these counters across all processors. Extended memory values remain
64-bit until conversion to the JavaScript numeric representation.

XP Processes uses GetProcessTimes, including finished-thread CPU time, for live
processes that permit PROCESS_QUERY_INFORMATION access. PID and creation time
identify a process across polls; newly observed processes establish a baseline.
The denominator is the same all-processor elapsed time used by the System meter.
Enumeration and handle opens happen only at the configured interval. Pause or
disable frees the saved process samples. No VxD calls occur on XP.

XP file activity uses PDH System/File Read Bytes/sec and File Write Bytes/sec.
English counter IDs are resolved to localized names when opening a query. The
query closes when disabled or paused. These rates include cached file I/O.
Win16 resource pools do not apply to XP, so its System resources widget is omitted.

XP fullscreen detection briefly attaches to the foreground console to read
GetConsoleDisplayMode, then detaches. It does not attach to windowed applications
or create a console. Attach/read failures preserve the last pause state until
the foreground can be inspected again.
