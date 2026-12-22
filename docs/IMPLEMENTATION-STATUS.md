# Ubuntu implementation milestone

Version 0.1.0 is a native local profile editor and offline packet preview.
Hardware configuration remains unavailable. This document distinguishes software
validation from verification of the physical mouse.

## Software checks

The app builds with GCC 11 / C++17 and Qt 6.2.4 on Ubuntu 22.04.5. The CTest
suite has five passing targets: model, protocol, device, GUI, and CLI.

- Model: JSON round trips; exact fields/types; resource bounds; duplicate keys,
  escaped duplicates and UTF-8 BOMs; immutable left-click; macro balance;
  atomic save recovery; rejection of directories, symlinks and FIFOs where
  appropriate. Failed parsing leaves the existing draft unchanged.
- Protocol: all eight DPI reports in each captured Apply batch match retained
  fixtures; 19 choices match the static catalog; high encoded bits and unusual
  stage masks are labeled untested; lighting requires explicit prior context.
- Device: fake sysfs tests reject the separate keyboard, wrong parent/product,
  wrong HID identity, wrong interface, unexpected descriptors/revisions,
  oversized descriptors and escaping symlinks.
- GUI: editable drafts survive profile switches; Save and Revert behave locally;
  left-click and active-stage protections work; macro validation, stale-preview
  invalidation, damaged-file protection, saved profile selection and close
  cancellation are exercised using offscreen widgets.
- CLI: runs without a display; validates/previews without mutating files;
  reports write-disabled mouse metadata; handles equals-form flags and -v;
  rejects invalid input, unsafe left-click assignments and nonexistent commands;
  initial export uses exclusive file creation.

The five-target suite is run using the Gravitas verification runner and CTest.
No test sends hardware commands or reads keyboard input. Test counts include
data-driven cases and Qt setup/cleanup; the CTest summary counts targets.

## Runtime and visual inspection

An offscreen GUI startup was traced with strace. Its trace contains no
/dev/hidraw, /dev/input or /dev/bus/usb access. The supplied temporary workspace
path remained absent, confirming no startup autosave in that run. This is
evidence for the exercised startup path, supplemented by source review and tests;
it is not a claim that strace covers every possible future code path.

Mouse metadata inspection on the connected unit reports revision0100,
interface1, the examined descriptor hash, settings_known=false and
hardware_writes=false. No configuration packets were sent.

The native UI is rendered offscreen for visual inspection. Build output,
test logs, runtime traces and visual QA artifacts are under build/ and output/.
The Debian package is built for review, not installed on the workstation.

## Remaining device work

This milestone does not validate live Linux writes, complete button/action
mapping, firmware acknowledgements/readback, reset/recovery, NVM endurance or
full feature parity. See [verification gaps](VERIFICATION-GAPS.md).
No boot service, privileged helper, input hook, or hardware-write implementation
is included. The physical keyboard is outside this application's device scope.

The official installer was also extracted without execution; its executable
matches the analyzed Windows binary exactly. See
[installer provenance](INSTALLER-EXTRACTION.md).
