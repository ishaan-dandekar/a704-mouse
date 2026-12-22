# Additional static evidence from Ghidra

> Historical offline-analysis notes (2026-11-25): the original prose below is retained as an intermediate research record. Its no-device-operation statements apply only to these Ghidra helpers, not the complete task, which later included an approved live DPI change/restoration. Current conclusions are in [../../protocol-catalog.md](../../protocol-catalog.md), [../../controls-coverage.md](../../controls-coverage.md), and [../../live-dpi/live-analysis.md](../../live-dpi/live-analysis.md). Read-only caps in [../hid-caps/vendor-caps.json](../hid-caps/vendor-caps.json) and the capture now establish FF01 Feature length **8 bytes**, including report ID, and FF00 input length **3**. The target DPI pair was observed on wire. Product UI-to-lighting-label mapping is now static-confirmed in controls-coverage.md; changing modes remains live-untested. References below to unresolved numeric length, possible bytes beyond offset 7, no live validation, or unresolved visible LED ordering describe that earlier phase and are superseded by these later results. Raw HID report descriptors, complete firmware semantics, and power-cycle persistence remain unresolved.

These notes describe offline analysis only. No imported executable was executed, and no HID handle or device was opened by these research helpers. Function labels and global names are Ghidra-generated. Pseudocode has imperfect types and sometimes omits arguments at imported calls; use the original instructions when exact ABI details matter.

`expanded-export.log` is the successful export. `standalone-export.log` is the earlier successful smaller export. The top-level `ghidra-function-decompilation.txt` predates this workaround and records a failed attempt.

## Reproduction

`StaticExport.java` uses the previously imported/analyzed Ghidra project in the task's temporary Ghidra directory. `StaticBootstrap.java` adds the exporter directory to Ghidra's class loader. The bootstrap class must be compiled into the separate `bootstrap/` directory; putting the exporter itself on the parent Java classpath causes class-loader linkage failures. `run-export.cmd` launches only this offline exporter.

The JDK's direct `javac @javac-args.txt` invocation reports an exception while closing its JAR filesystem, but writes `StaticExport.class`. The compiled class ran and exported the functions successfully. The original headless Java-script provider did not tolerate this compiler failure.

## Matching and report sizes

- `FUN_00415830` accepts VID/PID constants containing `30FA:1701`, assigns target branch `DAT_0060202c=1`, and sets the UI DPI-step count to `0x13` (19).
- Usage-page `FF00`, usage 1 capabilities are copied to address `006087f8`; its interface is opened for read as handle global `00608bcc`.
- Usage-page `FF01`, usage 1 capabilities are copied to address `00608838`; its interface is opened for write as handle global `00608bc8`.
- The report length passed to `HidD_SetFeature` is the `FeatureReportByteLength` member at offset 8 of that FF01 `HIDP_CAPS`, global `00608840`. Its numeric runtime value is not present in the static executable.
- The vendor input report length is `InputReportByteLength` at FF00 caps+4, global `006087fc`.
- The vendor software's matching is broader than the future Ubuntu application's required matching. It does not establish exact USB-parent ancestry and uses VID/PID whitelist comparisons. The Ubuntu design must enforce exact parent `30FA:1701` and parent-owned vendor collections.

## DPI values and construction

`FUN_0042fa60` converts the index array at `00608fdc` to displayed DPI using the code table at `00602044` for the target branch:

| Index | Code | DPI |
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

The table also contains codes 15/16/17/18 for 9600/10400/11200/12800, but the target enumeration's 19-step count appears to limit the UI to the entries through 8800. Do not assume higher entries are supported by this mouse.

`FUN_00427710` handles all four DPI stages. Let `i` be stage index 0..3, `code` its table value, `selected` the index at `00609098`, and `enableMask` the four enable flags at `006090a0..006090a3`. It sends two Feature Report prefixes per stage:

1. `[07, 09, 10 + selected + 40*(code >> 4), (10*code + i + 8) & FF, enableMask, 00, 00, 00]`
2. `[07, 09, 10 + selected, i, enableMask, 00, 00, 00]`

Values above are hexadecimal except stage indices and bit counts. These are observed buffer constructions, not a live-validated protocol specification. The total report length is descriptor-derived. Bytes beyond offset 7, if any, are not established by this prefix reconstruction. The meaning of the paired writes is not confirmed.

## Apply and startup are broad writes

- `FUN_0041d290` and `FUN_00421740` update the DPI index array when the slider is adjusted. No direct HID send is present in those slider paths.
- `FUN_00419da0` is the broad apply routine. It saves host INI data, calls `FUN_00428d50` (selector `10` and button-mapping sends through `FUN_00417b20`), calls `FUN_00427710` (fire interval, selector `11`, four DPI-stage pairs, and Windows speed/scroll settings depending UI style), and calls `FUN_004286d0` (LED mode).
- The main release handler `FUN_0041e630` invokes `FUN_00419da0` for its control ID 3. The general control map and manual identify this as the Apply workflow; the call graph is the stronger evidence of its breadth.
- Startup `FUN_0041c440` ends with `Sleep(5); FUN_00419da0();`, after reading the host profile. Thus launching this executable can replay configuration immediately.
- Exit `FUN_00419ef0` sends report prefix `07 20` and sets Windows pointer speed to 10. Selector `20` semantics are not yet known.

Consequently, one click of Apply cannot be characterized as a DPI-only write, even when only the DPI field was edited. Unchanged mappings and other values are replayed.

## Windows settings

`FUN_00427710` calls `SystemParametersInfoW` with actions `70/71` (get/set mouse speed) and `68/69` (get/set wheel scroll lines). It uses `DPI_SPEED` host value `00608ff6` and `WHEEL_SPEED` value `00608ff7`. These are confirmed host setting paths. The conditional `DAT_00607de4==2` skips the Windows settings block for a different UI style.

## LED and other selectors

- `FUN_004286d0` maps host `LED_STATUS` global `00608ff4` values 0/1/2/3 to report prefix `[07,13,7F,10/13/16/17]`. The host INI linkage is confirmed by `FUN_00422760` and `FUN_00427a00`; exact visible mode ordering still needs confirmation.
- `FUN_00427710` uses selector `12` while encoding `FIRE_TIME` global `00602078`, then selector `11`. The fire encoding divides the interval by 16 for the target family; exact firmware semantics are not live-confirmed.
- `USB_SPEED` is a separate host value at `00608ff8`, not the LED global.

## Host macro interpreter

`FUN_00417ed0` reads vendor report ID `06` from the FF00 handle and signals globals consumed by `FUN_004185b0`. The latter walks host macro records with stride `428`, controls repeats, waits with `Sleep`, emits mouse movement through `mouse_event`, and sends per-event Feature Reports:

- Selector `15`: up to six key slots.
- Selector `16`: mouse-button state mask.
- Selector `17`: shortcut/media-like encodings.

This proves that these macro execution paths use a host interpreter and timing loop. It does not prove that no other firmware macro-storage feature exists. No macro was recorded or played during this research.

No physical SRAM/flash/EEPROM identity follows from these observations. Host INI/profile storage and host-assisted feature paths are established; firmware persistence and any commit operation remain unresolved.
