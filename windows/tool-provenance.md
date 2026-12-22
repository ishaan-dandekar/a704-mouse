# Tool provenance and reproducibility

Recorded 2026-11-25. This describes the actual Windows research tools, not a recommendation to install or launch a tool on Ubuntu. The vendor installer was never executed. Ghidra/JDK portable extraction was expressly approved; capture tools and drivers were already installed. No Windows or Ubuntu configurator was built.

## Tool identities

`tools/installed-tool-identities.json` records on-disk paths, sizes, file/product versions and SHA-256 values read from the pre-existing 7-Zip, Wireshark, tshark, capinfos and USBPcapCMD executables. These identities are metadata reads; generating this record did not start a capture. Observed versions were 7-Zip 26.01, Wireshark tools 4.6.7, and USBPcapCMD 1.5.4.0. Do not infer that these are the latest public releases.

The portable Ghidra/JDK cache was `%TEMP%\Windows-Recon-Ghidra`, outside the transfer folder. The earlier acquisition step recorded publisher-checksum matches. The archives were rehashed locally at finalization; raw publisher-checksum response files are not part of this handoff. Recheck publisher provenance independently if obtaining tool binaries again. The exact local archive identities are retained in `tools/tool-archive-identities.json`:

| Archive | Bytes | SHA-256 |
|---|---:|---|
| ghidra_12.2_PUBLIC_20261016.zip | 569712708 | 2c2cd776db3c1f6a097ba418922378ac3649cadd5e844a6f5f088ae628a7be67 |
| OpenJDK25U-jdk_x64_windows_hotspot_25.0.5.1_2.zip | 141295462 | 849d380ab0a64d9098e7d3a2de28beb73841c3b255c8284f019ccd8748c5eb5b |

`tools/ghidra/application.properties.txt` identifies Ghidra 12.2 PUBLIC, build 2026-10-16, revision `8ca9077040cc43cd790babcfccf19475622a3e9a`. `tools/ghidra/jdk-release.txt` identifies Eclipse Adoptium Temurin 25.0.5.1+2. The large tool runtimes/archives are not copied into the handoff. The analyzed binary, complete Ghidra project and successful pseudocode exports are included, so their offline review does not depend on retaining this Windows temp directory.

Neither `innoextract` nor `innounp` was available in the researched environment. 7-Zip exposed PE sections/resources and the undecoded Inno overlay only. The pre-existing installed application is an independent analysis source, not proof that the supplied installer payload was unpacked.

## Saved evidence and helper scope

| Path | Purpose and limits |
|---|---|
| `sources/` | Byte-identical installer/manual copies and the analyzed installed GamingMouse.exe; vendor executable copies are evidence, not scripts to run. |
| `pe_static.py` | Offline PE imports/sections/strings and focused byte windows. Raw call-pattern counting is heuristic. |
| `tools/ghidra/expanded-export.log` | Successful focused Ghidra pseudocode and address/table references used by the protocol catalog. |
| `tools/ghidra/controls-export.log` | Successful additional UI/control and backlight analysis. Existing expanded-export line references were preserved. |
| `ghidra-project/MouseResearch.gpr` and adjacent `.rep/` | Complete copied analyzed project. The zero-byte `.gpr` marker is expected; database contents are in `.rep`. Keep both together. |
| `ghidra-function-decompilation.txt`, compiler logs | Failed initial script/compiler attempts, explicitly marked; not successful pseudocode. Later standalone Java export succeeded. |
| `tools/ghidra/Static*.java`, bootstrap classes and command/argument files | Offline export workaround. Paths/classpaths reference the original Windows cache and need adapting after transfer. Compiled classes are research helper outputs. |
| `tools/hid-caps/` | Exact-target parentage, raw parsed HIDP_CAPS, JSON and read-only metadata helper. Parsed caps are not raw report descriptors. The helper has hardware handles and must be reviewed separately from offline analysis scripts. |
| `tools/target_capture_mapping.py` | Exact target root-hub/known-port query used to establish its current USB address; no configuration command. Its saved mapping is session-specific and address4 must never be reused blindly. |
| `tools/capture_access_check.py` | Windows capture-device access diagnostic; not an offline parser. |
| `tools/read_windows_mouse_settings.py` | Read-only Windows pointer/scroll preference query. |
| `tools/restore-vendor-config.ps1` | Guarded host-profile restoration helper used after the approved test; it writes the installed vendor INI, requires its original context/approval, and is not an Ubuntu configuration tool. |
| `tools/analyze_control_capture.py` | Offline parser for this specific saved DPI pcap. It asserts saved bus1/address4 and the observed transfer shape, and regenerates derived JSON/TSV. It neither opens hardware nor captures new traffic. |
| `ui-skin-evidence/` | Four copied product UI/language INIs used to correlate labels/control IDs with code. No existing macro definitions were copied here. |
| `live-dpi/` | Saved approved experiment capture, transfer/audit tables, action/restoration records and before/post-Apply host-profile snapshots. `config-after-restore.ini` is the historical post-Apply snapshot, not the final byte-restored installed file. |

All research helpers are evidence/reproduction material, not production code. Existing hardware-related helpers are not run by the integrity-verification command below. File hashes identify bytes; they do not independently establish that decompiler types, firmware semantics, or reported UI effects are correct.

## USBPcap source provenance

The `tools/usbpcap-*.c`, `tools/USBPcap.h` and `tools/usbpcap-source-tree.json` snapshots came from the official `desowin/usbpcap` GitHub repository. The saved tree identifies tree SHA `477b6edcbd7e99a47f77afc0c4168a9ebee603bb` and per-file blob IDs. Original repository paths are `USBPcapCMD/{cmd,descriptors,enum,filters,iocontrol,thread}.c` and `USBPcapDriver/include/USBPcap.h`. Finalization checks each saved source against its recorded Git blob ID.

This snapshot corroborates direct-CLI flag/default behavior. It is not proven source-equivalent to the installed 1.5.4.0 binary. The installed CLI binary was also inspected statically; `usbpcapcmd-static-analysis.txt` records its imports/strings. Actual packet scope was verified independently from the resulting pcap, not assumed from source code alone.

## Transfer and integrity

Transfer the entire `research/windows` folder, including hidden/dot-prefixed extracted resource paths and all of `ghidra-project/MouseResearch.rep`. Read `windows-findings.md`, `controls-coverage.md`, `protocol-catalog.md`, then `live-dpi/live-analysis.md`.

`asset-hashes.txt` preserves the initial installed-asset observation separately from final retained-artifact hashes. Original installed profile hashes can differ from the later live-test baseline; those are distinct observation times. `extracted-file-inventory.txt` likewise distinguishes historical installed files from files actually retained here. Neither implies every installed asset was copied.

`artifact-manifest.sha256` lists all retained files except itself using portable relative paths. From this folder on Ubuntu, verification is an offline operation:

```sh
sha256sum --check artifact-manifest.sha256
```

The manifest checks transfer integrity. It must be regenerated after any evidence/index change; self-hashing is intentionally excluded. No additional live test is needed to verify these saved files.

`tools/finalize_handoff.py` generates the indexes/manifest and checks saved-file consistency only. `python3 tools/finalize_handoff.py --verify-only` verifies the existing manifest without writes, subprocesses, device handles, or network calls. Without that flag it rewrites the indexes and manifest inside this folder.
