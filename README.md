# Swapitech Fighter tools for Ubuntu 22.04

Native Qt 6 / C++17 **local profile editor and offline protocol preview** for the
Swapitech Fighter ST-MWG-01 (30fa:1701), version 0.1.0.

**This version does not configure the mouse.** Hardware Apply is disabled in the
GUI, and the binary contains no hardware transport. Local profiles are not a
reading of current device settings. This is the first implementation milestone,
not full parity with the Windows application.

## Run the built app

From the project folder:

~~~sh
./build/swapitech-fighter
~~~

It opens a native desktop window. Startup only loads the local workspace and reads
the exact mouse's cached sysfs metadata. It does not create a profile file until
you choose **Save locally**. The default location is
~/.config/SwapitechTools/swapitech-fighter/profiles.json.

Use --config /path/to/profiles.json for a different local workspace. A damaged
existing file is protected from being replaced by default profiles; export the
draft elsewhere, repair or move the damaged file, then restart.

## Implemented

- Four local profiles: Office, Game 1, Game 2 and Media.
- Four DPI stages, 19 discrete choices from 200 to 8800, enable flags and selected
  stage. At least one stage stays enabled.
- Slow/Fast/Static/Off lighting drafts and semantic button assignment drafts.
  Physical Left Click is immutable, including in imported files.
- Manual macro authoring, local storage, balanced press/release validation and
  bounded events/repeats. No keyboard recording, playback or input injection.
- Host pointer/scroll preference drafts. Saving them does not alter Ubuntu.
- Strict versioned JSON import/export, atomic workspace replacement, failed-load
  protection, and explicit save/revert/local reset. Native JSON is supported;
  Windows INI/macro import compatibility is not implemented.
- Read-only exact-mouse detection and offline DPI/lighting packet previews.
  These previews are a partial reconstruction, not an executable Apply batch.
- Headless CLI for metadata inspection, validation and previews.

All profiles remain host-side. Profile switching does not send packets. There is
no daemon, boot/hotplug apply, polling, automatic retry, udev rule, global input
hook, or system settings writer in this version. The separate 30fa:2350
keyboard is excluded by exact device identity and USB parent/interface checks.
Reading kernel descriptors does not open device nodes or read keyboard events.

## Build and test

Standard Ubuntu dependencies: build-essential, cmake, ninja-build,
qt6-base-dev, libgl-dev, and python3. Qt 6.2 is supported.

~~~sh
bash scripts/build.sh
~~~

The current workstation had Qt installed but lacked OpenGL development headers.
Two Ubuntu Jammy amd64 development packages were downloaded, verified against
APT SHA-256 metadata, and unpacked into build/deps; no system package was
installed. If rebuilding on the same incomplete environment from an empty build
folder, this optional command reproduces that local setup:

~~~sh
bash scripts/build.sh --fetch-missing-gl
~~~

The optional fallback is pinned to Ubuntu Jammy amd64 libgl-dev=1.4.0-1 and
libglx-dev=1.4.0-1. It downloads only those packages; it does not run their
installation scripts or modify /usr or /etc. Other platforms should install
their normal build dependencies.

For standard dependencies without the helper:

~~~sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
~~~

Tests run GUI interactions offscreen, without controlling the desktop or an
actual keyboard. Packet tests compare the encoder against the retained Windows
capture fixtures. See [implementation verification](docs/IMPLEMENTATION-STATUS.md).

## CLI

~~~sh
./build/swapitech-fighter --inspect
./build/swapitech-fighter --export-defaults /tmp/fighter-profiles.json
./build/swapitech-fighter --validate /tmp/fighter-profiles.json
./build/swapitech-fighter --preview /tmp/fighter-profiles.json --profile 1
~~~

The initial export requires a new file and does not overwrite an existing path.
Other CLI commands do not modify profiles. --inspect reads only cached sysfs
metadata from the exact target and reports hardware_writes: false.

Build a reviewable Debian package without installing it:

~~~sh
cd build
cpack -G DEB
~~~

Installing is optional. The desktop entry opens the same local-only editor; the
package has no service, privileged helper, udev rule, or post-install script.

## Evidence and next milestone

The Git repository includes the protocol catalog, analysis notes and decoded
report fixtures used by the tests. Vendor installers, manual copies/extracts,
Ghidra project databases, raw USB captures and captured configuration snapshots
are retained as local research artifacts. References to those files and to the
complete transfer manifest require the original local research archive.

The Windows research in windows/ is retained unchanged. The supplied installer
was subsequently extracted on Ubuntu without execution: its GamingMouse.exe is
byte-identical to the analyzed Windows copy (SHA-256 dd965474…c7e31dc4), and all
four retained UI definitions also match. The extracted installer contains 83
files. See [installer verification](docs/installer-verification.json). One DPI
change/restoration was captured, not every feature. The transfer's 138-file hash
manifest was verified.

The app separates model, protocol, device (metadata only), and mainwindow.
Preview reports are immutable byte arrays. There is no transport API that could
accidentally apply them. A future transport should have one serialized owner,
explicit state, bounded failure behavior and no implicit retries or persistence.

Read [verification gaps and wear protection](docs/VERIFICATION-GAPS.md) before
adding live writes. Exact memory technology, reliable readback, reset/recovery and
some retained report bytes remain unresolved. Non-persistence alone does not
prove SRAM or prove zero nonvolatile-memory wear.
