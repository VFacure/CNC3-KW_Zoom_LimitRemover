# Zoom Limit Remover for C&C 3: Kane's Wrath

**Pull the camera back and see the whole war.**

Zoom out to **twice** the usual height to command a whole front, or zoom in **twice** as close to the action. In a live
skirmish, a map whose camera normally ran from 170 to 400 opened up to 85 to 800.

<!-- Screenshot: a Kane's Wrath battle at the stock maximum zoom and with Zoom Limit Remover. -->

## What you get

- **Twice the zoom-out, twice the zoom-in.** Every map's maximum manual camera height is doubled and its minimum
  halved.
- **Your choice of distance.** Set your own zoom factors in a small settings file.
- **The game still feels like itself.** Matches start at the usual zoom, and cutscenes and scripted camera locks work as
  before.
- **Works with your mods.** One small DLL beside the game: no `.big` file, no injector, no network code, and it never
  changes the game's files on disk. Played in Kane's Wrath 1.2 with mods.

## Install

1. Close Kane's Wrath.
2. Download the ZIP from [Releases](https://github.com/VFacure/CNC3-KW_Zoom_LimitRemover/releases/latest).
3. Put `dsound.dll` beside `cnc3ep1.dat` in the game's `RetailExe/1.2` folder (the game version mods run on).
   Steam and EA App players who also play without mods can put a second copy in `RetailExe/1.3`.
4. Start the game and zoom with your usual controls.

**Uninstall:** close the game and delete `dsound.dll`. If another wrapper already uses a `dsound.dll`, sort out the
conflict before installing this one.

### Optional settings

Copy `Zoom_LimitRemover.ini.example` to `Zoom_LimitRemover.ini` beside the DLL to change the default 0.5 zoom-in and
2.0 zoom-out factors. Restart the game after changing settings.

## Compatibility

- **Kane's Wrath 1.2** (retail, The First Decade, Origin/EA App and Steam), including the 4 GB (Large Address Aware)
  patched game, and **1.3**, the 2025 update Steam and the EA App run without mods. No file hash is checked: the
  camera code is found by its instructions. On any other build, such as an unpatched 1.0 or 1.1, the mod finds nothing,
  leaves the zoom as it is and says so in its log.
- Don't install it into Tiberium Wars. For Tiberium Wars, get
  [Zoom Limit Remover for Tiberium Wars](https://github.com/VFacure/CNC3-TW_Zoom_LimitRemover).
- Goes well with [Minimap Rotator for Kane's Wrath](https://github.com/VFacure/CNC3-KW_Minimap_Rotator): the two run
  together.

## Credits

- Hooks by [MinHook](https://github.com/TsudaKageyu/minhook) (Tsuda Kageyu, BSD licence).
- Command & Conquer 3 is a trademark of Electronic Arts. This mod is not affiliated with or endorsed by EA.

---

## For modders / building from source

This is an independent KW 1.2 port of the Tiberium Wars mod; the TW files are unchanged. The DLL forwards DirectSound calls to Windows.

The host is identified as x86 KW without an executable hash or timestamp allowlist. The camera setter is found by its instructions (its entry and its clamp against the map's limits) and the camera and limit-object vtables by their contents in `.rdata`; no fixed address is used. Every match must be unique, or nothing is hooked. The setter is at RVA 0x9b5d5 on 1.2 and 0x3e71f3 on 1.3, with the same code. Bounds are restored after every setter call and do not compound.

### Validation

The native harness reads and executes the actual KW 1.2 or 1.3 setter in a separate test process, replacing only external dependencies with test fixtures. This checks map-specific limits, cutscene locks, restoration, nested calls and LAA/header compatibility. The harness does not launch the game.

A KW 1.2 / Flaming Resonance GDI skirmish loaded this DLL together with Minimap Rotator. Actual manual zoom exceeded the native map maximum: bounds 170..400 were expanded to 85..800. Offline tests separately cover starting zoom, cutscene locks and restoration; these were not all replayed live. The original v1.0.0 DLL and ZIP are unchanged; their packaged validation notes describe the earlier offline checkpoint.

### Build

Use Zig 0.13.0 and the included `build.ps1`, `test.ps1` and `package.ps1`. Pass a KW 1.2 or 1.3 engine path as `-GameExecutable` when running tests. A separate `-InputProxyDll` can test coexistence with Minimap Rotator KW.

Project code is MIT licensed; MinHook retains its BSD licenses in THIRD-PARTY-NOTICES.txt. No network code or service is included.
