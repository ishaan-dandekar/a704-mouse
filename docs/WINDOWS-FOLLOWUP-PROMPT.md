# Prompt for the next Windows session

Paste the following into Codex on Windows, in a folder containing the original
installer/manual and the previous windows/ research folder.

---

Continue research for the Swapitech Fighter ST-MWG-01, USB 30fa:1701. The final
application target is Ubuntu 22.04. A native Qt6 local profile editor and offline
packet preview now exist on Ubuntu, with all hardware writes disabled. The next
research target is readback and safe lifecycle/recovery behavior.

The supplied installer has now been extracted on Ubuntu without execution.
GamingMouse.exe is byte-identical to the Windows-analyzed copy:
SHA-256 dd965474e2fb9ed0d72739215fa79b7a016c25d1347c4448d339c400c7e31dc4.
All four copied English UI definition files also match. No need to repeat that
extraction. Read windows/windows-findings.md, protocol-catalog.md,
controls-coverage.md, macro-persistence-analysis.txt and the successful Ghidra
exports first. The top-level ghidra-function-decompilation.txt is a failed log.

Device scope is ONLY the exact USB parent VID 30FA/PID 1701 and its verified vendor
collections FF00/1 and FF01/1 on MI_01. The separate actual physical INSTANT
keyboard (previously 30fa:2350) and all other devices are excluded. Never choose a
device by vendor name, VID alone or keyboard/HID class. Do not read input events
from the physical keyboard or use global input recording. The mouse itself
advertises a logical keyboard collection; do not open that standard collection.

Authorized scope for this session:

- Offline static analysis and read-only exact-target metadata.
- At most TWO standard HID GetFeature attempts total, using report ID7 on the
  verified FF01/1 mouse collection: one with length 8 and one with length 32,
  including report ID. This is an explicit request for bounded read queries,
  never SetFeature or Output reports.
- Passive exact-mouse-only USB capture if the previously installed capture
  tooling is available and its current address/root-hub mapping is verified.
  Target-parent capture may include the mouse's own logical collections. Never
  include the physical keyboard, all-device capture, address0/new devices or
  descriptor injection.
- Local portable static tools may be downloaded to the research/temp directory
  with official provenance/checksums. Do not install drivers, services or system
  packages, change system configuration, or build production application code.

Prohibited:

- No configuration writes or handcrafted write packets.
- Do not launch, close or kill the vendor application: both startup and exit can
  change mouse and Windows settings. If it is already running, leave it running,
  record that fact and account for possible concurrent changes.
- No Apply, Reset, profile switching, button remapping, lighting/DPI edits,
  macro playback, input injection, or unplug/replug/power-cycle experiment.
- Do not interact with the actual keyboard device.
- Do not modify the original windows/ evidence or its manifest.

Work:

1. Verify the exact mouse parent, HID collection paths, VID/PID/version and
   caps again. Re-derive any current USB capture address; never reuse old
   address4 blindly. If identity, topology or permissions cannot be verified,
   do no hardware queries and continue static work.
2. If capture is used, first establish reliable start/stop and target filtering.
   The prior hidden USBPcap worker did not stop via console q; do not repeat an
   uncontrolled capture lifecycle. Avoid keyboard input during capture.
3. Perform the two allowed GetFeature attempts individually, at most once each.
   Use independent zero-initialized buffers beginning 07. Record API Boolean
   return, immediate GetLastError when false, raw before/after buffer bytes,
   requested length, timestamps and wire response/actual length if captured.
   Never parse stale/zero buffer fields as device state after failure. Do not
   retry, fuzz lengths, query other report IDs or send any output/config report.
   The static official startup code requests 32 bytes, ignores the return and
   then examines byte 16 despite declared Feature length 8; resolve whether this
   is usable readback or a failed/unreliable vendor operation. Returned bytes
   alone do not establish the meaning of every setting.
4. Offline, finish physical button/action correlation from KEYMAP/KEY_UIFC,
   initialization and host translation, plus reset/profile dispatch and
   selector20 lifecycle paths. Distinguish physical IDs from action encodings.
   Keep left-click invariant in all proposed future tests. Do not execute them.
5. Investigate exact controller/revision and memory documentation, labeling
   family-level guesses. Non-persistence, host macros and the absence of an
   obvious commit command do not prove physical SRAM or zero NVM wear.
6. Propose one next bounded experiment only if it would resolve a material gap.
   Give its exact target, baseline, full expected writes, maximum write count,
   likely side effects, restoration and abort criteria. Do not execute it.

Output under a NEW windows-followup/ folder:

- followup-findings.md with confirmed facts, uncertain interpretations and
  remaining blockers.
- Target metadata, API/query results and any exact-mouse-only capture.
- Static evidence with binary addresses, code paths and source hashes.
- Tool provenance, file inventory and a fresh SHA-256 manifest.

The direct selector17 consumer-action range in the previous macro note has one
correction: it is 0x15..0x1E; 0x1F..0x27 route to host macro records. Raw guards are
at 0x0041877A and 0x00418C82. Preserve the old report and record the correction in
the followup rather than editing the old manifest-covered evidence.

Stop after this read-only investigation and report the full output folder path.
Do not ask again for the two read queries already authorized here; if they
cannot be performed within these constraints, report why and complete the
independent offline work.
