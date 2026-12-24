# cowkit_win32/xpthunk

Run programs built with **new Qt (5.15, and 6.12) and a new MinGW-w64 or MSVC on Windows XP** (and,
for 64-bit MSVC builds, on Vista / 7).

CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see CowKit's `LICENSE`).
兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720

## The problem

A program built today against Windows 7+ headers imports Windows
functions XP does not have: `GetTickCount64`, `CompareStringEx`,
`SHGetKnownFolderPath`, `dwmapi.dll`, `d3d11.dll`, and others. XP's
loader refuses to start it ("The procedure entry point ... could not be
located"). Qt 5.15 itself, and even MinGW's own `libwinpthread-1.dll`,
import such functions.

## What xpthunk does

`xpthunk.o` is one object file. Link it into every module that has to load
on XP: the program, each Qt DLL and plugin, and `libwinpthread-1.dll`.

For each function XP lacks, it defines the module's import slot itself
(`__imp__GetTickCount64@0` on i686, `__imp_GetTickCount64` on x86_64),
plus the plain symbol. GNU ld then never pulls the real import entry, so
the module no longer imports the function at all.

At run time the slot starts at a resolver. On the first call the resolver
asks the running Windows for the real function (`GetProcAddress`):
- **Vista, 7, 10, 11:** the real function is found. The slot is set to
  it, and the program behaves exactly as it did before.
- **XP:** there is no real function, so the slot is set to cowkit's
  fallback, written on top of what XP does have.

`xpthunk.o` itself imports only from `kernel32.dll` and `msvcrt.dll`. Any
other XP function a fallback needs is looked up by name, so linking it in
needs no extra import libraries.

**Testing switch:** set `COWKIT_XPTHUNK_FALLBACK=1` in the environment and
the fallbacks are used even on Windows 10. This is a way to try out on a
new machine what the program will do on XP.

The idea is the one YY-Thunks (Chuyu-Team, MIT) made known for MSVC; this
is an independent implementation, for MinGW-w64 / GNU ld and (from cowkit
0.16.16) for MSVC.
`tools/xpcheck.py` uses YY-Thunks' list of XP's DLL exports.

## The functions (45 in 0.16.15; from 0.16.16: 125 with MinGW, 123 with MSVC; CowKit 0.37.35.01: 152 with MSVC; 0.37.35.53: 153; 0.37.35.54: 157; 0.37.35.55: 161, see msvc/functions.txt)

| DLL | Functions | Fallback on XP |
|---|---|---|
| kernel32 | GetTickCount64 | GetTickCount + wrap counting |
| | CancelIoEx | CancelIo (this thread's I/O) |
| | CompareStringEx | CompareStringW; locale name → LCID by searching the installed locales |
| | GetUserPreferredUILanguages | GetUserDefaultUILanguage, as "ll-CC" or "0409" |
| | GetFileInformationByHandleEx | FileBasicInfo / FileStandardInfo / FileIdInfo from GetFileInformationByHandle; other classes ERROR_INVALID_PARAMETER |
| | RaiseFailFastException | TerminateProcess with the code |
| | K32GetProcessMemoryInfo | psapi.dll's GetProcessMemoryInfo |
| user32 | ChangeWindowMessageFilterEx | TRUE (no UIPI on XP) |
| | touch: RegisterTouchWindow, UnregisterTouchWindow, IsTouchWindow, GetTouchInputInfo, CloseTouchInputHandle | "no touch" |
| | RegisterPowerSettingNotification / Unregister | none / TRUE |
| | UpdateLayeredWindowIndirect | UpdateLayeredWindow |
| shell32 | SHGetKnownFolderPath, SHGetKnownFolderIDList | the CSIDL folder (SHGetFolderPathW / SHGetFolderLocation) |
| | SHCreateItemFromParsingName, SHCreateItemFromIDList, SHGetStockIconInfo, Shell_NotifyIconGetRect, SetCurrentProcessExplicitAppUserModelID | E_NOTIMPL |
| uxtheme | DrawThemeTextEx | DrawThemeText |
| | SetWindowThemeAttribute, GetThemeTransitionDuration | E_NOTIMPL |
| dwmapi (whole DLL) | DwmIsCompositionEnabled | FALSE |
| | DwmExtendFrameIntoClientArea, DwmEnableBlurBehindWindow, DwmGet/SetWindowAttribute, DwmDefWindowProc, DwmEnableComposition, DwmGetColorizationColor, DwmInvalidateIconicBitmaps, DwmSetIconicLivePreviewBitmap, DwmSetIconicThumbnail | DWM_E_COMPOSITIONDISABLED |
| d3d11, dxgi (whole DLLs) | D3D11CreateDevice, CreateDXGIFactory1 | DXGI_ERROR_UNSUPPORTED |
| iphlpapi | ConvertInterfaceIndexToLuid / LuidToIndex / LuidToNameW / NameToLuidW | the index carried in the LUID, name "if<index>" |
| msvcrt | _wgetenv_s, swprintf_s | cowkit's own, always (XP's msvcrt.dll has no _s functions) |

This set is what Qt 5.15.2 (QtCore, QtGui, QtWidgets, QtNetwork,
QtWinExtras, and the qwindows / windowsvista / image plugins), MinGW-w64's
runtime and Consed need. Adding one more takes one `XPTHUNK(...)` block;
see `src/xpthunk.h`.

**Added in 0.16.16 (80), for Qt 6.12 and MSVC's runtime** (requested by
Forrest Cowcat, for the Qt 6 XP and Vista builds). `msvc/qt612_needs.txt`
lists the 98 functions Qt 6.12.1's Core / Gui / Widgets / Network and the
qwindows / qmodernwindowsstyle / image plugins import that XP or Vista x64
lacks; every one is thunked (`msvc/functions.txt` is the full list).

| Where | Functions | Fallback on XP (and Vista, for the Windows 7+ ones) |
|---|---|---|
| kernel32 (`xpthunk_sync.cpp`) | SRW locks: Initialize / Acquire / TryAcquire / Release, Exclusive and Shared | cowkit's own lock in the SRWLOCK's word (bit 0 writer, the rest 2 x readers); waits spin, yield, then sleep 1 ms |
| | Condition variables: Initialize, SleepConditionVariableSRW / CS, Wake / WakeAll | a wake counter in the word; a sleeper waits until it changes (Windows allows extra wakes) |
| | InitOnceExecuteOnce | 0 / running / done in the word (the optional context is not kept) |
| | InitializeCriticalSectionEx; FlsAlloc / Free / GetValue / SetValue | InitializeCriticalSectionAndSpinCount; TLS (no cleanup callback when a thread ends) |
| api-ms-win-core-synch-l1-2-0 | WaitOnAddress, WakeByAddressSingle / All (Windows 8) | the waiter checks the value itself, a little later each time; waking needs nothing |
| kernel32 (`xpthunk_threadpool.cpp`) | CreateThreadpoolWait, SetThreadpoolWait, WaitForThreadpoolWaitCallbacks, CloseThreadpoolWait | RegisterWaitForSingleObject (one-shot); the callback's instance is NULL; the small object is not freed on close |
| kernel32 (`xpthunk_threadpool.cpp`, CowKit 0.37.35.55) | CreateThreadpoolWork, SubmitThreadpoolWork, CloseThreadpoolWork, FreeLibraryWhenCallbackReturns (MSVC's `std::async`; Qt Multimedia's FFmpeg plugin uses it) | QueueUserWorkItem (WT_EXECUTELONGFUNCTION; a thread of its own if the pool refuses); the object is freed when closed and its last callback has returned; the callback's instance is cowkit's own, good for FreeLibraryWhenCallbackReturns only; the environment (pool, priority) is not used |
| kernel32 (`xpthunk_kernel32.cpp`) | GetUserDefaultLocaleName, LocaleNameToLCID, LCMapStringEx | "ll-CC" names from GetLocaleInfoW; the name's LCID; sort handles / title case / hashes: ERROR_INVALID_FLAGS |
| | GetActiveProcessorCount, GetProcessGroupAffinity | one group with every processor |
| | CreateWaitableTimerExW, SetWaitableTimerEx | XP's waitable timers |
| | Set/GetThreadDescription, SetThreadInformation, GetCurrentPackageFullName, GetSystemTimePreciseAsFileTime | E_NOTIMPL / FALSE / "no package" / GetSystemTimeAsFileTime |
| | K32GetModuleFileNameExW | psapi.dll's GetModuleFileNameExW |
| | SetFileInformationByHandle | ntdll's NtSetInformationFile for basic info, rename (the target made an NT path), delete on close, allocation, end of file |
| | CreateFile2, CopyFile2 (Windows 8; cowkit 0.23.7: a static Qt 6 + VS 2026's static runtime import them) | CreateFileW with attributes, flags and QoS flags joined; CopyFileExW with the same copy flags and cancel flag, result as an HRESULT (no progress routine) |
| kernel32 (cowkit 0.23.8) | GetLocaleInfoEx, CreateSymbolicLinkW (Vista) | GetLocaleInfoW with the name's LCID (LOCALE_SNAME made from the ISO parts); FALSE + ERROR_NOT_SUPPORTED (XP has no symbolic links) |
| pdh (cowkit 0.23.10) | PdhAddEnglishCounterW (Vista; Consed's performance display, GPU load) | PdhAddCounterW with the same path: right on an English XP; elsewhere "no such counter", counter cleared (`xpthunk_pdh.cpp`) |
| kernel32 (CowKit 0.37.35.01) | InitOnceBeginInitialize, InitOnceComplete (Vista; MSVC's C++ library, std::call_once; a static Qt 6.12 Multimedia program imports them) | the two-step form of the InitOnceExecuteOnce fallback, on the same word; INIT_ONCE_ASYNC not supported |
| avrt (CowKit 0.37.35.01; XP has no avrt.dll) | AvSetMmThreadCharacteristicsA, AvSetMmThreadPriority (Qt Multimedia's WASAPI audio thread asks MMCSS for "Pro Audio") | NULL + ERROR_NOT_SUPPORTED / FALSE + ERROR_INVALID_HANDLE: no MMCSS on XP, normal priority (`xpthunk_avrt.cpp`) |
| propsys (CowKit 0.37.35.01; XP has no propsys.dll) | PropVariantToStringAlloc, PropVariantToUInt32, PropVariantToGUID (Qt Multimedia reads the audio devices' property stores) | the conversions themselves: strings, the integer types, VT_BOOL, VT_CLSID; others TYPE_E_TYPEMISMATCH (`xpthunk_propsys.cpp`) |
| mf, mfplat, mfreadwrite (CowKit 0.37.35.54; XP has none of the DLLs) | MFCreateAttributes, MFGetStrideForBitmapInfoHeader, MFCreateDeviceSource, MFCreateSourceReaderFromMediaSource (the camera of Qt Multimedia's FFmpeg plugin) | E_NOTIMPL, out pointers cleared: no Media Foundation camera on XP (`xpthunk_mf.cpp`) |
| bcrypt, ncrypt (cowkit 0.23.8; XP has neither DLL) | BCryptOpenAlgorithmProvider / CloseAlgorithmProvider / SetProperty / GenerateSymmetricKey / DestroyKey / Encrypt / Decrypt / EnumContextFunctions / FreeBuffer; (CowKit 0.37.35.53: BCryptGenRandom, for FFmpeg 9 -- real random bytes from RtlGenRandom with BCRYPT_USE_SYSTEM_PREFERRED_RNG); NCryptOpenStorageProvider / ImportKey / ExportKey / SetProperty / FreeObject (QtNetwork's Schannel TLS backend) | STATUS_NOT_SUPPORTED / NTE_NOT_SUPPORTED, out handles cleared: no CNG keys or ciphers on XP (`xpthunk_cng.cpp`) |
| d3d12 (cowkit 0.23.5 / 0.23.7) | D3D12SerializeVersionedRootSignature; D3D12CreateDevice, D3D12GetDebugInterface (QtGui imports these two by ordinal, 101 / 102) | E_NOTIMPL / DXGI_ERROR_UNSUPPORTED / E_NOINTERFACE, out pointers NULL: Qt makes no D3D12 QRhi on XP / Vista |
| user32 | DPI: GetDpiForSystem / ForWindow, GetSystemMetricsForDpi, AdjustWindowRectExForDpi, SystemParametersInfoForDpi, the awareness contexts, SetProcessDpiAwarenessContext, EnableNonClientDpiScaling | the screen's one DPI, "system aware"; the setters say not available |
| | pointer input (GetPointerType / Info / PenInfo ..., SkipPointerFrameMessages) | FALSE (XP sends no WM_POINTER) |
| | Add/RemoveClipboardFormatListener | FALSE: no clipboard-changed signal on XP |
| | ChangeWindowMessageFilter; GetDisplayConfigBufferSizes, QueryDisplayConfig, DisplayConfigGetDeviceInfo; SetCoalescableTimer; SetDisplayAutoRotationPreferences | TRUE; ERROR_NOT_SUPPORTED; SetTimer; FALSE |
| dxgi, dwrite, shcore, mscms | CreateDXGIFactory2, DWriteCreateFactory, GetDpiForMonitor, WcsCreateIccProfile | DXGI_ERROR_UNSUPPORTED; E_NOTIMPL (Qt 6 then needs `-platform windows:fontengine=gdi`); the screen's DPI; NULL |
| dnsapi | DnsQueryEx | ERROR_NOT_SUPPORTED (Qt: only QDnsLookup with a chosen name server) |
| WinRT (`xpthunk_winrt.cpp`) | RoGetActivationFactory, WindowsCreateStringReference, RoOriginateLanguageException | E_NOTIMPL / FALSE: Qt takes its pre-WinRT paths |
| uiautomationcore (`xpthunk_uiautomation.cpp`) | UiaClientsAreListening, UiaReturnRawElementProvider, UiaHostProviderFromHwnd, UiaRaise*Event | "nobody listening" (on XP with the UIA update installed, the real ones) |

Not thunked, because Qt is better configured without it: **icuuc.dll**
(the system ICU of Windows 10; configure Qt with `-no-feature-winsdkicu`).
(**d3d12.dll** was here too until 0.23.5: Qt 6.12 cannot be configured without
it, so its three imports are thunked.)  On XP x86, no Direct3D 11 either: an
RHI build there needs another backend (the planned D3D9 one).

Every XPTHUNK's argument size is checked at compile time on i686
(`XPTHUNK_CHECK_ARGBYTES`): the @N of the stdcall name has to be right, or
the slot would never be the one called.

## Building

With CowKit's CMake (MinGW-w64 only, no Qt; `COWKIT_WIN32_XPTHUNK`, on by
default when the compiler is MinGW): an object library `cowkit_win32_xpthunk`.
Link it into each target that must load on XP:
`target_link_libraries(myapp PRIVATE cowkit_win32_xpthunk)`.
It needs to come before the import libraries, and an object library always does.

Without CMake, the Makefile here:

```bash
make                  # i686/xpthunk.o   (i686-w64-mingw32-g++)
make ARCH=x86_64      # x86_64/xpthunk.o
make CROSS=           # native MinGW (MSYS2): g++ / ld from the PATH
```

## MSVC (cowkit 0.16.16)

C++ cannot name `__imp__GetTickCount64@0`, so with MSVC the slots come from
MASM: `msvc/xpthunk_slots_x86.asm` (assemble with `ml /safeseh`) and
`msvc/xpthunk_slots_x64.asm` (`ml64`). Each holds, for every function, the
import slot (`__imp__Name@N` / `__imp_Name`, first pointing at the C++
resolver `xpthunkResolver_Name`), the slot's address under a name C++ can
write (`xpthunkSlotAddress_Name`), and the plain symbol (a jump through the
slot). `msvc/gen_slots.py` writes them, and `msvc/functions.txt`, from the
`XPTHUNK(...)` lines; `gen_slots.py --check` says whether they are current.
The C++ (resolvers and fallbacks) is the same code as for MinGW;
`xpthunk_msvcrt.cpp` is left out (MSVC brings its own C runtime).

**Without CMake**: `msvc/build_msvc.bat`, in Visual Studio's x86 (XP) or x64
(Vista / 7) Native Tools Command Prompt. It makes
`<arch>/xpthunk_msvc.lib`, builds both tests, runs each twice and writes
`build.log`, `tests.log` and `imports.txt`. **With CMake**:
`-DCOWKIT_WIN32_XPTHUNK=ON` (off by default with MSVC); the object library
then includes the .asm for the architecture.

Linking a program: `/WHOLEARCHIVE:xpthunk_msvc.lib` (or the object library),
before the import libraries' turn. For XP:
- the static runtime (`/MT`) everywhere: today's MSVC runtime DLLs
  (vcruntime140, the UCRT) do not load on XP. **What the static runtime
  itself imports has not been measured yet** (it needs MSVC's libraries):
  `build_msvc.bat`'s `imports.txt` is that measurement. FLS, InitOnce,
  InitializeCriticalSectionEx and GetSystemTimePreciseAsFileTime are thunked
  in advance;
- `/SUBSYSTEM:WINDOWS,5.01` (x86): otherwise XP refuses the exe;
- Qt 6 built statically (`-static -static-runtime`), every module and
  plugin with this library, without D3D12 and the system ICU; plugins in
  the exe, not LoadLibrary'd DLLs (XP does not set up static TLS for
  LoadLibrary'd DLLs);
- `/Zc:threadSafeInit-` for code that runs on XP (thread-safe statics use
  TLS too); the library itself is built so.

**Checked without MSVC** (`msvc/check_without_msvc.sh`, on Linux): the C++
in its MSVC form (`-DXPTHUNK_MSVC_SLOTS`) with gcc for i686 and x86_64, the
.asm with llvm-ml, both tests linked with lld; the i686 tests import nothing
XP lacks, the x86_64 tests nothing Vista x64 lacks, and nothing thunked is
imported at all. Real cl.exe / ml.exe and running anything: on Windows.

## Qt 5.15 for XP: `build_qt515_xp.sh`

On Linux / WSL (Ubuntu 24.04):

```bash
./build_qt515_xp.sh $HOME/qt515-i686-xp
```

This runs in about an hour or more. It:
1. Fetches qtbase and qtwinextras v5.15.2 from GitHub.
2. Builds them with the mkspec `qt/win32-g++-xpthunk`, which is Qt's
   win32-g++ with xpthunk.o in every target link (host tools such as moc
   are not affected).
3. Relinks MinGW's libwinpthread-1.dll with xpthunk.o, keeping the same
   exports.

The `qmake` it installs links xpthunk.o into your program too.

## Checking a build

```bash
python3 tools/imports.py *.exe *.dll > imports.txt
python3 tools/yy_list.py YY-Thunks/src/Thunks > yy.txt      # optional: YY-Thunks' version notes
python3 tools/xpcheck.py YY-Thunks/src/YY.Depends.Analyzer/Config/x86/5.1.2600.txt imports.txt yy.txt
```

The last command prints every import XP does not export. Nothing printed
means the files load on XP. Imports between your own DLLs
(`lib*.dll`, `qt5*.dll`) are skipped; check those files themselves.

## Test

`test/xpthunk_test.cpp` calls the thunked functions and checks what they
return. Run it twice:
1. As is, which uses the real functions.
2. With `COWKIT_XPTHUNK_FALLBACK=1`, which uses cowkit's fallbacks, as on
   XP.

Both runs should say `all ok`.

## Status (2026-12-02, cowkit 0.16.16)

**Verified (Linux, part 6):**
- MinGW form: i686 and x86_64 with 0 warnings (the Makefile and CowKit's
  CMake); both tests' imports: nothing missing on XP (i686), nothing on Vista
  x64 (x86_64).
- MSVC form: as under "MSVC" above, `check_without_msvc.sh` 18 of 18; gcc
  with `-Wall -Wextra -Wconversion -Wsign-conversion`: 0 warnings.
- The checks catch mistakes: a wrong argument size (compile error), slot
  files not regenerated (`--check` and the link), a thunk removed (the
  Qt 6.12 list and the XP check of the test).

**Not verified:** real MSVC; running anything (Wine does not start here).
First runs to do: `build_msvc.bat` on Windows 10, x86 and x64; then the x86
tests on XP and the x64 tests on Vista x64.

## Status (2026-12-01)

**Verified:**
- Builds for i686 and x86_64 with 0 warnings.
- Qt 5.15.2 plus Consed were linked with it. The import check of every
  shipped file reports nothing missing on XP.

**Not verified:**
- Running anything. Wine did not start in the build container, so none of
  the fallbacks has been run yet.
- The first tests to do are `xpthunk_test.exe` on Windows 10 (both ways),
  then on XP.

**Known limits:**
- XP RTM's export list is the reference; XP SP3 has a few more functions.
- Thread-local storage uses gcc's emulated TLS (no `.tls` data), which is
  what makes LoadLibrary'd plugins safe on XP.
