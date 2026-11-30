# CNC3: Kane's Wrath Zoom Limit Remover

Doubles the maximum and halves the minimum manual camera height for each map. Starting zoom and scripted camera locks stay unchanged. This is an independent KW 1.2 port; stable TW files are unchanged.

## Install

Close KW and extract `dsound.dll` beside the installed KW `RetailExe/1.2/cnc3ep1.dat`. Do not install it into Tiberium Wars. The DLL forwards DirectSound calls to Windows and does not require a BIG or injector. A conflicting DirectSound wrapper requires a separate compatibility solution.

The host is identified as x86 KW without an executable hash or timestamp allowlist. Real camera instructions, getters, vtables and layout are checked before hook installation. Other KW engine versions require matching layouts; 1.3 is not automatically assumed compatible.

## Settings

Copy `Zoom_LimitRemover.ini.example` to `Zoom_LimitRemover.ini` beside the DLL to customize the default 0.5 zoom-in / 2.0 zoom-out factors. Restart after changing settings. Bounds are restored after every setter call and do not compound.

## Validation

The native harness reads and executes the actual KW 1.2 setter in a separate test process, replacing only external dependencies with test fixtures. This checks map-specific limits, cutscene locks, restoration, nested calls and LAA/header compatibility. It does not launch the game. In-game acceptance remains with the owner.

## Build

Use Zig 0.13.0 and the included `build.ps1`, `test.ps1` and `package.ps1`. Pass the KW 1.2 engine path as `-GameExecutable` when running tests. A separate `-InputProxyDll` can test coexistence with Minimap Rotator KW.

Project code is MIT licensed; MinHook retains its BSD licenses in THIRD-PARTY-NOTICES.txt. No network code or service is included.
