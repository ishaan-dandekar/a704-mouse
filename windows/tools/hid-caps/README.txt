Exact-target vendor collection capability evidence
=================================================

Observed on 2026-11-25. Only the exact 30FA:1701 parent subtree was enumerated.
The two opened paths were observed under that subtree (Col03 and Col04 of MI_01).
Neither the keyboard collection (Col01) nor any consumer/system/mouse collection
was opened. No other device was opened.

This scope describes the capability-metadata operation only. The overall task
subsequently included a separately approved vendor DPI change/restoration USB
capture, documented in protocol-catalog.md and live-dpi/. It must not be read as
a claim that the entire research task remained static-only.

Method: CreateFileW with desiredAccess=0, share read/write, OPEN_EXISTING;
HidD_GetAttributes; HidD_GetPreparsedData; HidP_GetCaps; free and close.
HidD_GetFeature, HidD_SetFeature, ReadFile, WriteFile, and vendor commands were
not called. These are parsed Windows HID capability records, not raw HID report
descriptor bytes or a live feature-report response.

Both vendor collection attributes verify VID 30FA, PID 1701, Version 0100.

Col03: UsagePage FF00, Usage 1. InputReportByteLength 3. Output length 0.
FeatureReportByteLength 0. One input value capability / data index.

Col04: UsagePage FF01, Usage 1. FeatureReportByteLength 8. Input/output length 0.
One feature value capability / data index. The 8-byte Windows HID feature-report
buffer length includes the report-ID byte. The report ID itself is not exposed
by HidP_GetCaps; ID 07 comes from static application code evidence.

vendor-caps.json retains exact paths and raw 64-byte HIDP_CAPS structures.
target-subtree-interfaces.txt retains the parentage evidence.
read_vendor_caps.py is the reproducible research script. It stops if either
observed path is missing from the exact parent subtree, VID/PID differ, or the
collection usage differs from the expected vendor usage.
