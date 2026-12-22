# Device verification and remaining parity work

## Current boundary

This build edits files and generates offline previews. It cannot send
configuration packets, request Feature values, read input events or change
desktop settings. Device detection reads only cached sysfs attributes for the
exact USB parent 30fa:1701, interface 1, revision 0100, and the examined
140-byte HID descriptor. Its SHA-256 is
0ec3eb2dc293bd8edcb490f5cee9ab272ebec8f4e0edc5f9f365f1bab53b2018.
Different layouts fail compatibility checking; detection never implies that
settings have been read or that writes are safe.

## Evidence and acceptance gates

| Area | Established | Required before live support |
| --- | --- | --- |
| Transport | Windows capture: Feature ID7, 8 bytes, interface1, 21/09/0307 setup, 36 successful USB completions | Direct Linux behavior, acknowledgement limits, failure/timeout behavior, bounded pacing and verified recovery |
| DPI | Executable's 19-choice table and paired report construction; all eight DPI reports match both captured 18-report batches | Other stage/mask/high-bit combinations and physical DPI verification; meaning of second report |
| Lighting | Four modes correlated to UI and static writer; unchanged Static packet captured | Changed-mode/restoration behavior and retained-tail semantics |
| Buttons | Captured unchanged mapping packets and host translation code | Complete physical-button/action correspondence, host-assisted dependencies and recovery; preserve physical Left Click |
| Fire | Static division/truncation and unchanged interval8 packet captured | Actual interval behavior; do not copy a related mouse's units |
| Macros | The target branch runs a host sequencer and sends per-event commands | Complete event/modifier/mask semantics, cancellation, key release and permissions; no global keyboard capture authorization exists |
| Pointer/scroll | Windows code uses persistent OS preferences | Deliberate per-device/session behavior on Ubuntu Wayland and X11; no generic global rewrite |
| Profiles/import/reset | Host INI state/templates and four visible profile selectors | Switch/import/reset dispatch and precise compatibility format; six INI sections are not six onboard slots |
| Readback | Startup attempts a 32-byte GET Feature on an 8-byte declared Feature collection and ignores the return | Actual API return/error and wire response; never port this unchecked read as valid state |
| Exit | Static exit path sends selector20 and changes Windows pointer speed | Meaning and side effects; neither exit nor start is a passive persistence test |
| Memory | Exact mouse's non-persistence is user-reported; host INI persistence and host sequencing are established | Exact chip/revision plus matching vendor memory/endurance documentation; bounded persistence observations for the exact setting/firmware |

The runtime source has no HID I/O, libusb, hidapi, uinput, evdev, shell
execution, desktop-setting writer or macro playback implementation. Qt GUI key
handling is ordinary focused text editing, not a global keyboard hook.

## Wear-safe development and future runtime

All tests use files, captured reports and fake sysfs directories. No automated
test may target real configuration hardware. Treat each future settings command
as potentially consuming NVM endurance until exact memory/commit behavior is
known. Physical settings memory may be SRAM, Flash, EEPROM, hybrid, or firmware
state reset by the host; this build makes no choice among those hypotheses.

Before any new live experiment, define the exact target, baseline, expected bytes,
maximum writes and restoration path. Keep physical left-click invariant. Do not
fuzz commands, run write loops, replay guessed defaults, detach input drivers, or
add a firmware updater. Simulate failure paths first.

For a future verified volatile mode, reapply once per genuine power/reconnect
event only when explicitly enabled, with topology checks and no repeated polling
or retry loop. For verified NVM, use explicit changed-only Apply/commit actions;
never flash on startup. Where scope/granularity of a commit is unknown, a
changed-only UI is not proof of reduced erase wear. Log actual transactions and
budget at the true firmware commit granularity. Do not promise a wear lifetime
without an endurance specification for the exact memory and operating conditions.

## Retained research corrections

The Windows handoff remains byte-for-byte unchanged so its manifest still
verifies. One static-analysis correction discovered on Ubuntu: direct selector17
consumer-action handling is limited to actions 0x15..0x1E, not 0x15..0x1F.
Raw x86 guards at 0x0041877A and 0x00418C82 route 0x1F..0x27 through host
macro records. No encoder in this prototype uses either action range.

The retained post-Apply INI differs from the baseline only in inactive Config6
DPI_LEVEL. The subsequent exact installed-file restoration is supported by its
recorded hash log, not a separately retained final snapshot. USB completion and
restoration writes are not independent hardware-settings readback.
