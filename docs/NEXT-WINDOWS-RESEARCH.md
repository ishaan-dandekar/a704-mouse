# Next Windows evidence handoff

The current Ubuntu app has no device-write transport. A Windows session is useful
again to resolve lifecycle/readback behavior before building that transport.
Do not boot Windows just to obtain more UI screenshots: the official binary and
skins have now been extracted and matched on Ubuntu.

## Recommended bounded investigation

First use offline analysis or an isolated process with hardware calls intercepted,
not a real-device replay. At minimum:

1. Trace the startup GetFeature call and its return handling in the already
   analyzed official binary. Establish whether the 32-byte length ever reaches
   USB for the exact 8-byte target Feature collection, and whether byte16 is
   genuinely supplied by the device. A return of false must leave readback
   capability marked unsupported. Do not invent a larger Linux report.
2. Finish command20 exit semantics and the exact reset/default/profile dispatch.
   Establish a recovery sequence without altering primary buttons. A host INI
   reset is not automatically a hardware factory-reset command.
3. Audit the report buffer across initialization, mapping, DPI, lighting and
   macro worker paths. Determine which tail bytes are protocol fields versus
   incidental retained application state. Do not normalize them by assumption.
4. Identify the controller part/revision using a reliable board/part record or
   matching vendor documentation. Software family identification alone is not
   enough to state Flash/EEPROM/SRAM or endurance. Record the absence of evidence
   rather than converting user-reported non-persistence into physical proof.

If real hardware is necessary, prepare a concrete experiment first: exact target
and current address, baseline profile and desktop preferences, packet budget,
expected side effects, cancellation and restoration. Startup and exit themselves
write settings. Reusing an old Windows USB address is unsafe.

The separate 30fa:2350 physical keyboard remains excluded. Do not record keyboard
input, open unrelated input devices, remap primary buttons or play macros.
Controlled manual mouse configuration tests can be proposed after the remaining
memory/recovery conditions have been evaluated; automatic write loops are never
part of this investigation.

## Deliverables

Put any future findings in a new folder such as windows-followup/ rather than
editing windows/. Retain exact tool versions, executable hash, raw evidence,
complete reports, API returns/errors, timestamps, baselines and restoration
results. State which claims come from simulation/static code versus the exact
physical device. Add a fresh manifest for the new folder.
