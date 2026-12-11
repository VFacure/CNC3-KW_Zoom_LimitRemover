# Changelog

## 1.2.0

Fixes 1.1.0 switching itself off in the running game ("Camera code not found"): its memory check expected each part of the game to be one block of memory, which is only true before the game starts. Works on every Kane's Wrath build: 1.0, 1.1, 1.2 (including the copy-protected Steam and retail executable) and 1.3. On the copy-protected builds the camera's limits are checked on the live camera, once the game has unpacked them.

## 1.1.0

Kane's Wrath 1.3 (the 2025 update) support, and no fixed addresses. The camera setter is found by its instructions and the camera and limit vtables by their contents; every match must be unique, or nothing is hooked and the log says why. KW 1.2 and 1.3 both bind; the native test runs the real setter code of both builds and refuses an ambiguous match.

## 1.0.0

Independent KW 1.2 camera port. Preserves map-relative factors, native locks and automatic restoration. No executable SHA activation requirement. No game launch performed.
