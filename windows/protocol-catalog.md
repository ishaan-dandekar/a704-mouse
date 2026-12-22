# ST-MWG-01 protocol catalog

This is research evidence for a future Ubuntu 22.04 implementation. It is not a complete tested driver specification. Byte layouts below are reconstructed from the hash-identified installed `GamingMouse.exe` (`DD965474E2FB9ED0D72739215FA79B7A016C25D1347C4448D339C400C7E31DC4`, version 1.0.0.1). The subsequent approved DPI change/restoration capture confirms the limited on-wire subset described below. The static-analysis and capability scripts themselves send no configuration commands. Untested command variants, firmware acknowledgements beyond USB transfer completion, required timing, persistence, and recovery remain unresolved.

The main evidence file is [`tools/ghidra/expanded-export.log`](tools/ghidra/expanded-export.log). Line numbers below refer to that saved export. `FUN_...` names and `DAT_...` names are Ghidra-generated addresses, not vendor symbols. Addresses are virtual addresses in the PE image (base `0x00400000`); subtract the image base to obtain an RVA. Decompiler output can infer incomplete API argument lists in functions with reused outgoing stack arguments. The original import/call-site evidence remains in `installed-app-pe-analysis.txt` and `static-analysis-evidence.txt`.

## Approved DPI capture: observed subset

The approved 2026-11-25 test changed UI DPI stage 1 from 2000 to 2400 and applied it once, then restored 2000 and applied once. The packet evidence is [`live-dpi/controlled-dpi-02.pcap`](live-dpi/controlled-dpi-02.pcap); decoded transfers and report bytes are in [`control-transfers.json`](live-dpi/control-transfers.json) and [`set-feature-reports.tsv`](live-dpi/set-feature-reports.tsv). This was the exact target on USBPcap bus 1, address 4, established by the mouse's parent/port mapping. The capture audit reports all 724 packets at that bus/address, no truncation, 72 endpoint-0 control packets and 652 endpoint-`81` interrupt packets. Capturing the target parent, including its own keyboard collection, was separately authorized. No traffic from another USB address is present.

There are **36 `SET_REPORT` requests and 36 matching completions**, grouped as 18 requests per Apply. Every setup request has `bmRequestType=0x21`, `bRequest=0x09`, `wValue=0x0307` (Feature report type 3, ID 7), `wIndex=0x0001` (USB interface 1), and `wLength=0x0008`. Every paired completion has USB status `0x00000000`. The status establishes USB transfer success, not a separate firmware acknowledgement, persistence, calibrated DPI, or independent readback of the applied setting.

Each observed Apply batch consists of seven selector `10` button reports, one `12` report, one `11` report, eight `09` reports (two per stage), and one `13` report. Thus the vendor Apply operation repeats button, fire/performance and lighting writes even though only one DPI stage was edited. The control-transfer sequence agrees with the static broad Apply path below.

The changed stage-1 value report is frame **19**, file offset `0x3D0`, at `12:35:28.322380 UTC`: `07 09 10 C8 0F 00 00 00`. The restored value report is frame **55**, offset `0xB20`, at `12:36:07.259934 UTC`: `07 09 10 A8 0F 00 00 00`. UI stage 1 is zero-based stage `s=0`; these match encoded values `0C` (2400) and `0A` (2000) in the target table. Their immediate second reports, frames 21 and 57, are both `07 09 10 00 0F 00 00 00`. Other DPI stage pairs remain identical across the two batches. `apply-batch-differences.json` records the comparison.

[`live-dpi/config-restoration.json`](live-dpi/config-restoration.json) records that the original host configuration file was restored byte-for-byte: both original and restored SHA-256 are `541458AB7BDD758B62B2CB25D685FF0B783FF1D6C37296D61A639867C3A8F3E3`. This proves host-file restoration; the restoration Feature transfers and UI supply separate evidence for the DPI restoration. None establishes an independent hardware readback or a power-cycle persistence result.

The measured intervals between the `11` write and first `09` write are 83.897 ms and 81.823 ms. DPI report-to-report gaps in these two batches are approximately 0.297-0.535 ms. These are observations from one Windows/app run; the intervening Windows settings API calls appear in static code. They are not established minimum delays, timeout values, or evidence that a portable implementation can safely issue asynchronous writes at the same rate.

## Device and collection matching

Always select the exact USB parent `30FA:1701` first and establish interface parentage. Neither the vendor name, VID alone, nor HID class is a sufficient selector. The application's broad enumeration uses separate lists of permitted VIDs/PIDs, but an exact `30FA:1701` branch sets its family mode variable `DAT_0060202c=1` and its DPI-choice count `DAT_00607df8=0x13` (19). See `FUN_00415830`, lines 227-247; the constants are dumped at line 13 (`30FA` at `0x00602014`, `1701` at `0x00602018`). The future implementation should use stricter paired matching than the vendor's initial broad filter.

Windows metadata and parsed HID capabilities establish two vendor collections under the target mouse's own `MI_01` interface:

| Collection | Usage page / usage | Parsed Windows report lengths | Application role |
|---|---|---|---|
| `MI_01 & Col03` | `FF00 / 1` | Input 3; Output 0; Feature 0 bytes | Vendor input/event channel, opened for read access into handle `0x00608BCC` |
| `MI_01 & Col04` | `FF01 / 1` | Input 0; Output 0; Feature 8 bytes | Feature/configuration channel, opened for write access into handle `0x00608BC8` |

These lengths and usages are **observed read-only capability metadata**, independently obtained through zero-access `CreateFileW`, `HidD_GetAttributes`, `HidD_GetPreparsedData`, and `HidP_GetCaps`, with no input read or Feature request. Exact paths, parent subtree and raw `HIDP_CAPS` structures are in [`tools/hid-caps/vendor-caps.json`](tools/hid-caps/vendor-caps.json) and `target-subtree-interfaces.txt`. Both collections verified VID/PID `30FA:1701`, device version `0100`.

`FUN_00415830` copies the `FF00` caps to `0x006087F8` and opens its read handle (lines 270-292); it copies `FF01` caps to `0x00608838` and opens its write handle (lines 298-316). `HIDP_CAPS.FeatureReportByteLength`, offset 8 within that latter structure, therefore becomes the WORD at `0x00608840`. This resolves the former unknown report length: **8 bytes including the report ID** on the current target. `FF00` must not be described as a Feature-read collection: its observed Feature length is zero.

The standard keyboard collection is `Col01` under the same mouse parent. It is distinct from both vendor collections and from the unplugged separate `30FA:2350` physical keyboard. No configurator should open that standard keyboard collection merely because it shares the mouse tree.

## Shared Feature buffer and state

The shared Feature buffer begins at VA `0x00608888`. Let `B0..B7` denote its eight bytes. Configuration paths set `B0=07`; `B1` is a selector. The static transport is `HidD_SetFeature(handle_00608BC8, buffer_00608888, length_00608840)`. Report ID `07` and the eight-byte buffer length are also confirmed by the approved capture's `SET_REPORT` transfers, in addition to the read-only capability evidence. No raw HID report descriptor has yet been obtained.

The application **reuses this global buffer**. Many paths overwrite only some bytes. Unless the caller's preceding assignments establish their values, unmentioned bytes are retained state, not proven padding or required zeros. Future command construction must not infer arbitrary zeros from this catalog. The complete performance path explicitly clears `B4..B7` before its first write and subsequently sets `B4` to the enabled-stage mask; the other paths do not all do so.

The capture demonstrates this retained state: all seven selector `10` button reports have B4=`00` in the first Apply and B4=`0F` in the restoration Apply (frames 1-13 versus 37-49). The intervening selector `09` reports set B4=`0F`; the button routine only rewrites the earlier bytes. This agrees with global-buffer carryover. It **does not prove that firmware ignores B4 for selector `10`**, nor that either byte value is safe to normalize in a new implementation.

| Selector (`B1`) | Static interpretation | Confidence and primary evidence |
|---|---|---|
| `09` | DPI stage/value, current-stage and enabled-stage fields | Static encoding in `FUN_00427710`, lines 4608-4634; one 2000→2400→2000 stage change and its two-write pair observed on wire |
| `10` | Per-button mapping | Static-confirmed construction/caller, `FUN_00428D50` lines 5419-5420 and `FUN_00417B20` lines 620-664 |
| `11` | Extra performance-path write with zero fields | Bytes/call order confirmed at lines 4545-4547 and observed in both Apply batches; meaning unresolved |
| `12` | Fire interval encoding | Static relation at lines 4529-4543; unchanged `07 12 00 00 00 00 00 00` observed in both Apply batches; varying interval/effect untested |
| `13` | Lighting mode | Static mapping at lines 5166-5182; unchanged `07 13 7F 16 0F 00 00 00` observed in both Apply batches; alternate modes untested |
| `15` | Six active key-code bytes during host macro replay | Host playback path confirmed in `FUN_004185B0`, lines 1092-1136 and 1236-1253; key-code domain not fully validated |
| `16` | Host macro replay button-state field | Bit manipulations and Feature writes at lines 1138-1178, cleanup 1229-1234; exact polarity/effect live-unverified |
| `17` | Host-triggered consumer/shortcut code | Explicit values and write at lines 987-1036; complete shortcut mapping not yet validated |
| `20` | Application-exit write | Presence confirmed in `FUN_00419EF0`, lines 1411-1422; no evidence that it is a persistence/commit command |

## DPI encoding for the target family

The target's exact VID/PID branch sets family mode 1. In this branch `FUN_00427710` selects each stage's encoded value from byte table `0x00602044`, indexed by the stage's zero-based UI/profile index stored at `0x00608FDC+s`. The encoded value is cached at `0x00608FD8+s`. The current stage is `c=DAT_00609098`, zero-based `0..3`. Four enable bytes are at `0x006090A0..A3`. See lines 4608-4629.

The target advertises 19 choices in this software branch. Table data are dumped at line 15; displayed DPI conversion is `FUN_0042FA60`, lines 5467-5535 and final fallback 5578:

| Zero-based index | Encoded value (hex) | Displayed DPI |
|---:|---:|---:|
| 0 | 01 | 200 |
| 1 | 02 | 400 |
| 2 | 03 | 600 |
| 3 | 04 | 800 |
| 4 | 05 | 1000 |
| 5 | 06 | 1200 |
| 6 | 07 | 1400 |
| 7 | 08 | 1600 |
| 8 | 09 | 1800 |
| 9 | 0A | 2000 |
| 10 | 0C | 2400 |
| 11 | 0D | 3200 |
| 12 | 0E | 4000 |
| 13 | 0F | 4800 |
| 14 | 10 | 5600 |
| 15 | 11 | 6400 |
| 16 | 12 | 7200 |
| 17 | 13 | 8000 |
| 18 | 14 | 8800 |

The same table/conversion function contains later entries `15/9600`, `16/10400`, `17/11200`, and `18/12800`. These are **family-level unused leads**, outside the target's 19-choice limit; they do not establish supported DPI values for this mouse. The other table at `0x0060205C` is selected for family mode 0, not the `30FA:1701` target mode.

Let `s=0..3` be the stage being written, `d` its encoded value from the table, and `E=e0+2*e1+4*e2+8*e3` where `ei` are the stage enable values. For each stage, the full performance routine makes **two consecutive Feature calls**:

| Byte | First call for stage `s` | Second call for stage `s` |
|---|---|---|
| B0 | `07` | `07` |
| B1 | `09` | `09` |
| B2 | `0x10 + c + 0x40*(d >> 4)` | `0x10 + c` |
| B3 | `(0x10*d + s + 0x08) mod 256` | `s` |
| B4 | `E` | `E` |
| B5-B7 | `00 00 00` in this full performance call sequence | same retained zeros |

In plain bit terms the first call places `d`'s low nibble in B3's high nibble and its high bits in B2 beginning at bit 6; B3's low bits contain `s+8`. B2's low bits contain the current stage, with bit 4 set. The second call retains current stage and enable mask but removes the encoded DPI value. The second call's firmware meaning is unresolved: do not label it a nonvolatile commit without evidence. Its existence and order are static-confirmed.

For stage 0, current stage 0, index 9 (displayed 2000 DPI), all stages enabled, the formula yields a first buffer `07 09 10 A8 0F 00 00 00` and a second buffer `07 09 10 00 0F 00 00 00`. Both were observed during restoration at frames 55 and 57. The corresponding change to index 10 (2400 DPI) produced `07 09 10 C8 0F 00 00 00` followed by the same second buffer at frames 19 and 21. Other combinations of current stage, enabled mask, and higher encoded values remain untested.

Other family branches use different `09` forms (`FUN_00418EA0`, lines 1321-1327; `FUN_004286D0`, lines 5187-5216). Do not substitute those forms into the target's mode-1 performance path.

## Fire interval and adjacent performance selector

`DAT_00602078` is the fire interval variable. The UI path clamps it to 8-300 (see `FUN_0041D290`, lines 2167-2185; manual range is independently recorded). For target mode 1, `FUN_00427710` divides this positive interval by 16 with integer truncation, then places the quotient in B2:B3 in high-byte/low-byte order:

`B0=07, B1=12, B2=(floor(interval/16)>>8), B3=floor(interval/16)&FF, B4..B7=00`.

Thus interval 8 produces a quotient of zero in the reconstructed bytes. This is a property of the vendor software's arithmetic, not proof of firmware timing units or a recommendation to clamp it differently. A separate family mode 2 instead divides by 8 and puts the result in B2 with B3 zero; that is not the target branch. Evidence: lines 4529-4543.

When `DAT_00607DE4 != 2`, the routine immediately follows selector `12` with `B0=07, B1=11, B2=00, B3=00` and the already-cleared remaining bytes. Selector `11`'s meaning is unknown. It then handles Windows pointer speed and wheel-line settings before writing all four DPI stage pairs. There is no explicit Sleep or return-status check around these performance Feature calls in this function. This does not establish that firmware requires no delay or acknowledgement.

## Windows settings are a separate host path

`FUN_00427710` calls `SystemParametersInfoW` for pointer speed (`70/71` hex) at lines 4548-4601 and wheel scroll lines (`68/69` hex) at lines 4603-4606. The setter flags are `3` (`SPIF_UPDATEINIFILE | SPIF_SENDCHANGE`). Sensitivity and scroll controls therefore cannot be modeled solely as USB configuration bytes.

The sensitivity lookup maps internal slider values `1..10` to Windows speed values `1,2,4,6,8,10,12,14,16,18`; branches also handle 0 and 11. The exact product UI display convention should be checked before exposing that mapping in Ubuntu. The wheel setter uses the byte `DAT_00608FF7` directly as the line count. These Windows API semantics need an explicit Ubuntu desktop/input-stack policy; copying their integer values into an unrelated Linux setting would not reproduce behavior automatically.

## Lighting and button mapping

`FUN_004286D0` maps lighting-mode variable `m=0,1,2,3` to `v=00,03,06,07` and writes `B0=07, B1=13, B2=7F, B3=10+v`. The product-label correspondence is **static-confirmed**: copied `ui-skin-evidence/skin_color_en.ini`, `[BUTTONPOS]`, defines IDs 1=Slow, 2=Fast, 3=Static, 4=Off. The rectangle loader `FUN_0041B340` fills the table at `00608048`; `FUN_004321C0` stores the hit-tested ID at `0060207C`; `FUN_00431EC0` assigns mode=ID−1 and emits the corresponding report. Precise additional evidence is `tools/ghidra/controls-export.log`: loader at line 1212, hit test at line 5006, mode assignment/sender at line 4912. The target mapping is Slow→`07 13 7F 10`, Fast→`07 13 7F 13`, Static→`07 13 7F 16`, Off→`07 13 7F 17`. Original lighting writer evidence remains `expanded-export.log` lines 5166-5187; full control coverage is in [controls-coverage.md](controls-coverage.md).

B4-B7 are retained by the lighting writer. The observed unchanged Static report carries `0F 00 00 00` from the preceding DPI path; these prefixes are not complete replay-ready packets. No lighting mode was changed or its physical behavior/persistence tested. The main combined-window handler edits the mode and waits for Apply, while the alternate standalone LED-page handler `FUN_00431EC0` sends immediately on selection. Mode clicks must therefore be treated as potentially state-changing before Apply. The target mode-1 path returns after its selector `13` write; the mode-2 extra `09` write belongs to a different family branch.

`FUN_00428D50` sets B0:B1 to `07 10`, then calls `FUN_00417B20` (lines 5419-5420). For target family mode 1, the latter loops over buttons: B2 is a button ID from byte array `0x00609008`, B3 is a translated action from DWORD array `0x00608FA4`, then it calls SetFeature. Other bytes are not reset here. The physical button-ID array and the complete action-label catalog must still be correlated before remapping any control.

The translation includes direct values 0-5; action 6 is retained and marked for host handling; actions `0F/10` become `0B/0C`; actions `0B..10` otherwise subtract 4; macro/other values outside those cases become zero while a host macro structure is copied into RAM (`0x0060FE90 + button_index*0x428`). See lines 620-660. This demonstrates a host-assisted mapping path, but is insufficient to assign every numeric action a user-visible name safely. Preserve the original left-click binding in future experiments.

## Host macro/shortcut execution evidence

The host reads the `FF00` vendor input handle in `FUN_00417ED0` (lines 783-818). It recognizes input report byte 0 equal to `06`, tests subsequent event bytes and flags, and sets host replay state. The read length comes from `FF00`'s InputReportByteLength, independently observed as 3 bytes. A second family reader appears at `FUN_00418040`, lines 844-890. These are static code paths, not input reports recorded during this metadata inspection.

`FUN_004185B0` contains the replay loop: it retrieves event/timing entries from host RAM, maintains six active key-code bytes, writes selectors `15`, `16`, or `17`, uses `mouse_event` for relative mouse actions, and calls `Sleep` between events (lines 1050-1253). Selector `15` sets B2-B7 to the six active key-code bytes. Selector `16` changes bits 0-2 of the B3 state for event codes `F0..F2`; selector `17` sets B2/B3 to shortcut/consumer values. Cleanup sleeps 10 ms, writes selector `16`, sleeps 10 ms, clears all six key-code bytes, then writes selector `15` (lines 1229-1253).

The replay delay is at least 15 ms in this path, with special fire-loop minimum behavior of 60 ms and optional randomized adjustment, before `Sleep(uVar12 & FFFF)` at line 1217. These are **host event playback timings**, not measured USB command pacing or device-firmware macro storage timings. This evidence now supports the specific conclusion that at least one macro playback implementation runs on the host and asks the device to emit actions; it does not prove every supported macro/shortcut is exclusively host-executed or that no firmware macro facility exists.

## Apply, exit, and persistence limits

`FUN_00419DA0` writes `Init/CurConfig` to a host INI, calls the profile writer `FUN_00427A00`, button writer `FUN_00428D50`, full performance writer `FUN_00427710`, and lighting writer `FUN_004286D0`, then writes the profile again (lines 1351-1371). It is a broad configuration path rather than a DPI-only transaction. Profile dispatch also calls the full performance routine (`FUN_00426860`, line 4101). Slider update handlers shown in `FUN_00421740` and `FUN_00430B90` change host state/paint but contain no Feature calls in their exported bodies (lines 2678-2705 and 6033-6056).

The exit routine `FUN_00419EF0` sends selector `20` and calls the Windows pointer-speed setter with value 10 (lines 1411-1422). Closing the app is therefore not a neutral observation step. Selector `20` is not identified as a save, reset, commit, or persistence command.

No result in this catalog establishes power-cycle persistence or identifies SRAM, Flash, EEPROM, or an exact controller part. The host INI/profile writes are confirmed separately. The current capture verifies one stage-value change and restoration; it does not verify every setting or justify shipping a complete configurator.

The next research scope should first finish offline call-path review and retain the exact byte/call ordering already observed. A separately approved descriptor-only inspection of the exact parent/interface could obtain the missing raw HID report descriptor without requesting Feature values. Any additional live setting test should vary one field and restore it, preserve left-click, exclude macros/shortcut playback, and account for vendor Apply's 18-write batch and Windows settings side effects. Testing other DPI/current-stage/enable combinations, report readback, and app-exit or power-cycle persistence should be individually scoped; none should be inferred from the approved single-stage test. No further live test is performed by this catalog.
