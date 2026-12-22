# Windows research: Swapitech Fighter ST-MWG-01

Research date: 2026-11-25, Asia/Kolkata. Full transfer folder:

`C:\Users\Ishaan\Documents\Windows-Recon\research\windows`

## Result and confidence

This folder contains a measured mouse-only DPI change/restoration capture, an eight-byte Feature Report protocol catalog, Ghidra pseudocode/project, the analyzed binary, input copies, inventories/hashes, and exact-target metadata. It supports further native Ubuntu 22.04 development research; it is not a complete validated driver specification. No Windows or Ubuntu app was implemented.

Start with [protocol-catalog.md](protocol-catalog.md), [controls-coverage.md](controls-coverage.md), [live-dpi/live-analysis.md](live-dpi/live-analysis.md), and [macro-persistence-analysis.txt](macro-persistence-analysis.txt). They contain per-control coverage, full report bytes, function addresses, saved-log line references, pcap frames/file offsets, and uncertainties.

Transfer this entire folder, including the adjacent Ghidra `.rep` directory and hidden extracted resource paths. [tool-provenance.md](tool-provenance.md) explains helper scope and reproduction. `artifact-manifest.sha256` provides final transfer-integrity hashes; verify it from this folder on Ubuntu with `sha256sum --check artifact-manifest.sha256`. The final inventory separates retained files from the historical installed-asset observation.

The product's DPI slider edits one of four staged values using 19 discrete choices; the completed capture confirms that slider movement produced no control transfer before Apply. The backlight labels are now correlated statically through the product skin IDs and hit-test/mode writer: Slow/Fast/Static/Off map to mode0/1/2/3 and selector13 prefixes `07 13 7F 10/13/16/17`. Only the unchanged Static replay was captured; no mode's physical change was tested. One alternate LED-page handler sends immediately on selection, so a backlight click cannot be assumed to wait for Apply. RGB color selection and brightness controls are not established by the inspected product UI/code. The coverage document records these limits and the remaining work for every major control.

| Classification | Finding | Evidence |
|---|---|---|
| Measured target metadata | FF01/usage 1 has Feature length **8 bytes including report ID**; FF00/usage 1 has Input length **3**, Feature length 0 | tools/hid-caps/vendor-caps.json |
| Measured on wire | HID SET_REPORT, Feature type 3 / ID 07, USB interface **1**, eight data bytes | 36 requests and successful completions in live-dpi/controlled-dpi-02.pcap |
| Measured + static | Stage 1, 2000 → 2400 → 2000, uses value writes `07 09 10 A8 0F 00 00 00` / `07 09 10 C8 0F 00 00 00`; each is followed by `07 09 10 00 0F 00 00 00` | Frames 19/21 and 55/57; FUN_00427710 |
| Measured + static | Apply sends 18 reports: seven mappings, selector 12, selector 11, eight DPI writes, lighting selector 13 | Two full Apply batches |
| Static-confirmed | Target branch has 19 DPI choices, 200–8800, with a non-linear index/code table and four-stage encoding | FUN_00415830, FUN_00427710, FUN_0042FA60; catalog |
| Static-confirmed | Slow/Fast/Static/Off labels map to selector13 mode prefixes; alternate LED-page selection sends immediately | ui-skin-evidence/skin_color_en.ini; tools/ghidra/controls-export.log; no lighting-mode change tested |
| Static-confirmed | Sensitivity and scroll invoke Windows host settings APIs | FUN_00427710, SPI actions 70/71 and 68/69 |
| Static-confirmed | Target macro playback uses a host sequencer, vendor input triggers, timed per-event writes, and some Windows synthesis/launch calls | FUN_00417ED0, FUN_004185B0; no live macro test |
| Static-confirmed | Startup calls broad Apply; exit sends selector 20 and sets Windows pointer speed to 10 | FUN_0041C440, FUN_00419DA0, FUN_00419EF0; startup/exit not captured |
| Family-level lead | Wuxi Instant Microelectronics / IST_GMouse software family | Signature, resources, RTTI; not an exact controller identity |
| Unresolved | Firmware persistence/commit, actual MCU/memory, retry/recovery rules, full feature coverage | No power-cycle, reset, profile-switch or macro experiment |

## Authorization and actions

The original scope was static Phase 1. Later human instructions approved Ghidra installation, a controlled live test, capture of the mouse parent despite its own keyboard collection, and Apply after its broader effects were explained. Those later permissions enabled the limited live work. Every other device remained excluded; the human reported the separate external 30FA:2350 keyboard unplugged.

The vendor installer was never run. GamingMouse.exe was already running at PID 7052 when processes were inspected; research did not launch or close it. Its startup is outside the successful capture. Research used Basic/Performance pages, changed only DPI stage 1, and clicked Apply twice. No macro recording/playback, key injection, physical keyboard interaction, Reset, profile switching, lighting-mode edit, or intentional button-mapping edit occurred. Apply itself replayed existing mapping/lighting/fire settings and invoked Windows setters, as subsequently authorized.

The computer-use skill was used for the existing vendor window: `C:\Users\Ishaan\.codex\plugins\cache\openai-bundled\computer-use\26.1120.50957\skills\computer-use\SKILL.md`. Inputs were mouse UI actions, with no typed keys or macro workflow. A window-access request timed out; a user-approved retry succeeded.

Read-only HID capability queries opened only the exact target's two vendor collections with desired access zero; verified attributes; obtained/freed preparsed data; parsed caps. Those metadata queries read no input and requested no Features. Later vendor Apply operations issued Feature writes. No hand-written protocol packet was sent directly to the mouse.

## Inputs and extraction

| Input | Bytes | SHA-256 |
|---|---:|---|
| SWAPITECH_FIGHTER_ST-MWG-01.exe | 3,978,624 | 173d6d6c6d4e29628f7927072ac7d89a40e1deea61b491ae8fa41a8c53c84e94 |
| SWAPITECH_FIGHTER_SOFTWARE_MANUAL.pdf | 6,240,233 | bbb5315c20ddd4c8212767b6170badad499be8845d09ed7cea2a8e809c01b7a6 |

Copies are under sources/. The installer is signed x86 Inno Setup, product version 1.0, signer Wuxi Instant Microelectronics Co., Ltd. 7-Zip 26.01 extracted PE sections/resources, certificate data and opaque `[0]` overlay into installer-pe-components/. It did **not** decode the Inno payload. Neither innoextract nor innounp was available; no additional extractor was installed.

The pre-existing `C:\Program Files (x86)\ST-MWG-01` directory was analyzed separately. It was not extracted by this research, and equivalence to the undecoded installer payload is unproven. It contains two executables including its uninstaller, no standalone DLL, 29 INI/DAT files, and 55 image assets. GamingMouse.exe version 1.0.0.1 is validly signed by Wuxi Instant Microelectronics, SHA-256:

`dd965474e2fb9ed0d72739215fa79b7a016c25d1347c4448d339c400c7e31dc4`

A byte-identical copy is sources/GamingMouse.exe. asset-hashes.txt and extracted-file-inventory.txt retain original installed-asset hashes/versions; not every installed asset was copied. Existing macro contents were not copied into the handoff. The 13-page manual is retained as text, page renders and contact sheet. It documents seven keys, four DPI stages and four visible profiles, sensitivity/scroll, fire 8–300 ms, and lighting modes. Host config has six ConfigN sections; see profile-format-evidence.txt.

## Static methods and reproduction

Initial analysis used imports, ASCII/UTF-16 strings, resources and focused x86 byte windows. pe_static.py is a read-only PE parser; raw-byte call-pattern counts are heuristic, not an exhaustive validated call graph. static-analysis-evidence.txt records that early stage and is superseded where later findings resolve its unknowns.

Approved Ghidra 12.2 and Temurin JDK 25.0.5.1 were unpacked under `%TEMP%\Windows-Recon-Ghidra`. Publisher-checksum matches were recorded at download; hashes/provenance are in tool-provenance.md. No driver or capture tool was installed.

Ghidra headless import/analysis succeeded. Script compilation initially failed with a JDK JAR-filesystem AccessDeniedException; PyGhidra also failed. Therefore top-level ghidra-function-decompilation.txt is a **failed-run log**, not pseudocode. A standalone Java bootstrap then successfully exported selected functions. Authoritative output: tools/ghidra/expanded-export.log; workaround/source: tools/ghidra/protocol-notes.md and StaticExport.java/StaticBootstrap.java. Ghidra-generated names encode VAs, image base 00400000; subtract base for RVA. Pseudocode has imperfect types/prototypes; original instructions control exact ABI details.

The complete analyzed project is ghidra-project/MouseResearch.gpr plus adjacent .rep directory. Open with Ghidra 12.2 or compatible version. Helpers reference original Windows temp paths and need adjustment on Ubuntu. Saved logs and source binary are independently usable offline. No imported vendor executable was executed by Ghidra.

## Exact target and descriptors

Active parent: `USB\VID_30FA&PID_1701\5&1bff3bc1&0&7`, revision 0100, ContainerID `{e4795b04-ce41-11f1-8cdf-806e6f6e6963}`. PnP ancestry establishes MI_00 mouse and MI_01 collections: Col01 keyboard, Col02 consumer, Col03 FF00, Col04 FF01, Col05 system control. The keyboard collection belongs to the mouse, distinct from physical 30FA:2350. Cached SubClass_00/Prot_01 does not establish a boot-keyboard interface.

The app initially filters separate VID/PID lists, then recognizes exact 30FA:1701 as family mode 1. It uses FF00/1 input and FF01/1 configuration. Ubuntu must enforce exact paired VID/PID and USB-parent ancestry before selecting its vendor interface/collection. Never match only INSTANT, VID or HID class; do not open the standard keyboard collection for configuration.

A zero-access query obtained USBPcap1's hub link, verified the known target root hub, then queried **only port 7** using IOCTL_USB_GET_NODE_CONNECTION_INFORMATION_EX. Returned descriptor confirmed 30FA:1701, USB 1.10, bcdDevice 1.00, EP0 maximum packet 8, current USB address **4**, interrupt pipes 81/82 (maximum packet 8, interval 10). These endpoint maxima differ conceptually from FeatureReportByteLength. DEVPKEY_Device_Address=7 corresponded to the port here and was not used as the USB capture address. Raw bytes/provenance: live-dpi/target-capture-mapping.json.

No raw HID report descriptor was obtained; parsed HIDP_CAPS and cached collection metadata are retained. An early registry name enumeration incidentally showed the known 2350 key name. Later exact-target/root-hub property queries incidentally listed sibling instance names as relation metadata. No sibling properties, descriptors, input handles or packets were queried/captured. This incidental name exposure is disclosed rather than claimed as perfect name-only exclusion.

## Capture and restoration

Wireshark 4.6.7 and USBPcap 1.5.4.0 were already installed; USBPcap's service was already running. Direct CLI used the verified target address, with an absolute output path:

```text
USBPcapCMD.exe -d \\.\USBPcap1 --devices 4 -o controlled-dpi-02.pcap
```

Capture-all, address 0/new-device capture, and descriptor injection were omitted. Interactive/extcap defaults were avoided. Official source snapshots under tools/ corroborate address filtering; they are not proven identical to the installed build. `-I` is a registry initializer, not descriptor injection, and was not used.

The user explicitly relaxed the earlier boundary on capture of the mouse's own keyboard collection. No keyboard input was requested or injected. The final audit confirms all **724 packets** are bus 1/address 4: 72 control records and 652 interrupt records on endpoint 81. No other address appears. Parent-only capture does not independently separate its collections.

Office baseline: DPI 2000/2400/3200/2400, all enabled, current stage zero; sensitivity 5; scroll 2; fire 8 ms; left button Left Click. Windows pointer speed 8, wheel lines 2. Slider initially overshot to 3200, corrected to 2400 before Apply; no captured control preceded Apply. Applied change was 2000→2400, then restoration 2400→2000. Action evidence: live-dpi/operator-events.json.

Successful file: live-dpi/controlled-dpi-02.pcap. It contains 36 eight-byte SET_REPORT submissions and 36 paired status-zero completions. First Apply began 18:05:28.235284 IST; restore began 18:06:07.174794 IST. This confirms bytes and USB transfer success, not calibrated physical DPI, a separate firmware acknowledgement or persistence. No startup GetFeature, shutdown selector 20, or identified commit exchange was captured. Earlier controlled-dpi.pcap is header-only (24 bytes), not packet evidence.

Mapping packets also carry B4=00 initially and B4=0F in restoration, consistent with the app's reused global buffer. This does not prove B4 is ignored/safe to normalize. Full reports, frames, offsets, IRPs/statuses, timing and differences are retained. The 82–84 ms gap before DPI writes coincides with Windows setters in static code, not an established firmware delay requirement.

After restoration, UI displayed original DPI values and Left Click; Windows remained speed 8/wheel lines 2. Active Config1 matched. Vendor saving changed inactive Config6 DPI_LEVEL from 2 to 0; the post-Apply snapshot preserves that side effect. A guarded copy restored exact pre-test config.ini bytes, verified SHA-256 `541458ab7bdd758b62b2cb25d685ff0b783ff1d6c37296d61a639867c3a8f3e3`; proof: live-dpi/config-restoration.json. Backup INI was unchanged.

Hidden console q did not stop the capture worker; its specific parent and elevated worker were stopped. capinfos/offline parser verified 724 complete records, no truncation, and no USBPcapCMD remained. The pre-existing vendor app was left running because its exit path changes state. Restoration evidence covers UI/profile values, restoration writes, Windows reads and exact file bytes; no complete unknown hardware snapshot/readback is claimed.

## Host execution and persistence

The target startup creates an FF00 report-ID-06 reader and host macro interpreter. It sequences/repeats/cancels and waits on host, sends selectors 15/16/17 for some actions, and uses Windows APIs for other movement/launch actions. This specific macro path needs a running host process; undocumented autonomous firmware facilities are not excluded. No macro was executed.

Sensitivity/scroll are Windows host preferences. Ubuntu parity must explicitly define desktop/session/input-stack behavior; Windows integer values are not automatically Linux device settings.

Startup GetFeature requests fixed **32 bytes** on FF01 despite measured Feature length 8, ignores its Boolean return, then examines byte 16. This static anomaly is unverified at runtime because startup was not captured. Do not treat it as a proven Linux read operation.

Host INI persistence is confirmed. Survival across exit, replug, reboot or profile switching is untested. Selector 20 is an exit write, not identified commit; the second DPI write must not be called a nonvolatile commit. No physical SRAM/Flash/EEPROM or exact MCU is identified from these results or non-persistence.

## Next scope (not executed)

1. On Ubuntu, collect exact 30FA:1701 USB/HID descriptors and hidraw ancestry read-only; correlate interface 1, vendor pages and report IDs. No report writes, input-device unbinding or unrelated-device inspection during that audit.
2. Before another Windows experiment, separately scope/approve it. Useful next evidence is startup/GetFeature return tracing or one isolated uncertainty. Prepare capture before launch; preserve host profile/Windows values; leave left click unchanged; account for startup/exit automatic writes. Re-derive current address from the exact parent/port, use only that nonzero address, omit all/new/injection flags, abort on topology change. Never reuse address 4 blindly.
3. Establish an elevated capture lifecycle first; this run's hidden-worker shutdown issue is documented. Verify stop/no truncation; retain complete bytes/statuses/action times; restore UI, Windows values and exact profile bytes.
4. Validate high DPI bits, stage/enable masks, retained bytes, failure/retry/recovery one variable at a time. Reset, profile switching, macros, lighting changes and power-cycle persistence need their own explicit scope/restoration plan. No direct static-derived packet replay was tested.
5. Before production, distinguish USB completion from firmware state/readback, define initialization/recovery, validate persistence claims, and decide which features need an Ubuntu host service. No production code is included.

The approved DPI change/restoration is complete. Further live experiments or software/driver installation require explicit new scope/approval; completed authorized work is not being requested again.
