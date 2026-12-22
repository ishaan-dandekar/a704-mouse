# Controlled DPI Apply capture

This document analyzes the saved capture and file snapshots offline. The live operator reported one Apply with stage 1 changed from displayed 2000 to 2400 DPI, followed by restoring that stage to displayed 2000 and applying again. No macro was tested. The byte sequences below are observations, not a recommendation to replay them.

## Capture scope and transport

`controlled-dpi-02.pcap` contains 724 USBPcap records (DLT 249); the audit reports no truncated records and every packet is bus 1, address 4, the target address established by the separate target-parent mapping. It contains 72 endpoint-0 control records and 652 interrupt records on endpoint `0x81`. The latter are traffic of the exact mouse parent, including its composite interface; this capture does not separate the mouse's own collections at capture time. The separate physical keyboard was unplugged according to the operator/user. Address-only capture identity relies on the recorded parent-to-address mapping and stable topology.

There are 36 setup requests and 36 matching completions. Every request is HID `SET_REPORT` with `bmRequestType=0x21`, `bRequest=0x09`, `wValue=0x0307` (Feature, report ID 7), interface `wIndex=1`, and `wLength=8`. Every completion is status `0x00000000`. Each setup/completion pair has the same IRP identity. The recorded completion delay is 0.283–0.517 ms. This confirms USB transfer completion; it does not provide a separate firmware acknowledgement that the intended DPI was committed or persisted.

The capture contains no startup `GET_REPORT`, descriptor request, command `0x20`, or separately identified commit exchange. `controlled-dpi.pcap` is a separate 24-byte header-only file and supplies no packet evidence. Startup was outside this successful capture window, so this dataset cannot settle the unusual 32-byte startup GetFeature path described in `../macro-persistence-analysis.txt`.

Evidence: `capture-audit.json`, `control-transfers.json`, `set-feature-reports.tsv`; parser `../tools/analyze_control_capture.py`.

## Two full Apply batches

Both Apply operations send 18 Feature reports, in the same order:

| Batch positions | Selector | Observed purpose from static path |
|---|---|---|
| 1–7 | `10` | All seven button mappings |
| 8 | `12` | Fire-interval path |
| 9 | `11` | Adjacent performance command, meaning unresolved |
| 10–17 | `09` | Four DPI stages, two reports per stage |
| 18 | `13` | Lighting path |

Thus clicking Apply after changing one DPI value also resends mapping, fire/performance, and lighting fields. The experiment did not separately change or validate those features. The left-button mapping report retained `B2=01,B3=01` in both batches; it was not intentionally remapped. The exact report list is retained in `set-feature-reports.tsv`.

The 2400 Apply is frames 1–36 at 18:05:28.235284–18:05:28.325893 IST (UTC 12:35:28). The 2000 restoration Apply is frames 37–72 at 18:06:07.174794–18:06:07.263107 IST (UTC 12:36:07). These intervals run from first setup submission through the final matching completion. The last setup submissions precede the ends at 18:05:28.325483 and 18:06:07.262819 IST respectively.

## DPI change and shared-buffer carry-over

At batch position 10, frame 19 (pcap packet offset `0x3d0`) has:

```text
07 09 10 C8 0F 00 00 00
```

The corresponding restored report at frame 55 (offset `0xb20`) has:

```text
07 09 10 A8 0F 00 00 00
```

This agrees with the statically reconstructed target-family table: displayed 2400 uses encoded `0x0C`, displayed 2000 uses `0x0A`, stage index `s=0`, current-stage index `c=0`, enabled-stage mask `0x0F`. The next report in both cases is `07 09 10 00 0F 00 00 00`. Other stage/value reports match between batches. Their acceptance is observed, but the second report's precise firmware semantics remain unresolved.

The comparison is **not** a pure one-byte delta across all 18 packets. The first seven button-mapping reports also change byte `B4` from `00` to `0F` in the restoration batch, while their mapping bytes `B2/B3` remain the same. See `apply-batch-differences.json` positions 1–7.

Static code explains this additional change with high confidence as global-buffer carry-over:

- `FUN_00428d50` initializes prefix `07 10`, then `FUN_00417b20` updates the per-button fields at `B2/B3` without clearing `B4..B7`. See `../tools/ghidra/expanded-export.log` lines 5419–5420 and 620–660.
- The performance routine `FUN_00427710` clears `B4..B7` for selector `12` (lines 4539–4543), then stores the enabled-stage mask in `B4` for all DPI reports (4611–4612, 4625, 4629).
- Lighting `FUN_004286d0` overwrites only prefix and `B2/B3`, retaining the `0F` mask (5179–5182). The next Apply's mapping reports therefore inherit it.

This is evidence that some bytes are retained application state. It does not prove that firmware ignores `B4` for selector `10`, that `0F` is required there, or that zero-filling every future command is safe. A future implementation needs a defined initialization/padding policy supported by additional evidence; it should not blindly replay the vendor's retained cross-command state.

## Timing limits

The first-to-last setup-submission spans are 90.199 ms and 88.025 ms respectively. From first setup through final matching completion, the complete batch spans are 90.609 ms and 88.313 ms. Within each batch most consecutive setup submissions are 0.297–0.812 ms apart. Between selector `11` and the first DPI report, the gaps are 83.897 ms and 81.823 ms.

Ghidra places Windows pointer-speed and wheel-line get/set calls in that exact gap in `FUN_00427710` (`expanded-export.log` lines 4548–4606), and shows no explicit Sleep between those Feature calls. Those host API operations plausibly explain the approximately 82–84 ms pause. This is an explanation of observed application behavior, not a firmware minimum-delay requirement. The capture does not establish how quickly independent writes may safely be issued, acknowledgement/retry rules, or behavior under failures.

## Configuration restoration audit

The before and after INI snapshots are both 7,731 bytes. All captured lines match except one inactive profile field at line 588:

```text
[Config6]
before: DPI_LEVEL=2
after:  DPI_LEVEL=0
```

`Init/CurConfig=1` in both snapshots, and active `[Config1]` has `DPI_LEVEL=0` before and after. Its stage value settings and all other lines match after restoration. Both captured Apply batches independently carry current-stage index 0 in `B2=0x10`. Consequently the `Config6` difference is not evidence that the active mouse stage must be switched to index 2. It is a saved inactive-profile side effect; why that section changed is not conclusively established from these snapshots alone. The two named snapshots preserve that historical post-Apply difference.

The operator subsequently restored the installed configuration through a guarded copy of the original baseline, after verifying that this was its sole difference. `config-restoration.json` records `exact_bytes_restored=true` at 18:14:02 IST and a restored SHA-256 equal to the original `541458ab...c3a8f3e3`. Thus final installed host-profile restoration is byte-exact, while `config-after-restore.ini` intentionally remains the earlier post-Apply evidence snapshot.

Hashes:

| Snapshot | SHA-256 |
|---|---|
| `config-before.ini` | `541458ab7bdd758b62b2cb25d685ff0b783ff1d6c37296d61a639867c3a8f3e3` |
| `config-after-restore.ini` | `2d5f42904fb67a814904d848ad8ac1cc09ba147715e0038eede8c8b39234f876` |
| `config-backup-before.ini` and `config-backup-after-restore.ini` | `65190e90d0cc1c416cb2a0d68fbae3acce06b61484e0d75898f4b4ecba6fbd61` |

The current-stage variable is `DAT_00609098`. `FUN_00422760` reads `DPI_LEVEL` into it (expanded log 2938–2943), and profile writers `FUN_00427a00` and `FUN_004283e0` save it (4762–4763, 5118–5120). Clicking a stage label is not guaranteed passive: the alternate advanced-page handler `FUN_00430780` changes this variable then sends a parent message (5887–5893); parent handler `FUN_00426860` calls the performance-write routine for that message (4100–4103). No stage change to compensate for an unrelated inactive-profile field was needed.

Final operator checks in `operator-events.json` record displayed stage values `[2000,2400,3200,2400]`, Windows pointer speed 8, scroll lines 2, and Basic-page left-button assignment `Left Click`, matching the recorded baseline. All USBPcap processes were stopped. The hidden helper did not accept console `q`; the specific capture parent and its elevated worker were stopped, after which the saved file audit found 724 complete records and no truncation. GamingMouse.exe was already running when discovered and remained running; its state-changing exit path was not tested.

## What this resolves and leaves open

Confirmed for the captured target/session: eight-byte ID-7 Feature SET_REPORT transport on interface 1; the 18-report Apply order; packet-level DPI encoding for stage-1 2400 and restoration to 2000; transfer completion statuses; stateful trailing bytes in mapping reports; final displayed and Windows settings matching baseline; and byte-exact installed host-profile restoration.

Not established: independently measured physical DPI or hardware-settings readback, firmware persistence after unplug/reboot, a nonvolatile commit command, physical memory type, macro playback in a live test, startup GetFeature success, and direct Linux hidraw behavior. These results strengthen a future Ubuntu protocol investigation, but are not a complete production driver specification. The approved DPI experiment is complete; further persistence, macro, reset, or profile-switch experiments were not performed.
