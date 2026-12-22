# Supplied installer verification on Ubuntu

The Phase 2 investigation extracted the original installer locally without
executing any Windows program. This resolves the earlier Windows report's
unproven equivalence between the existing installation and the supplied package.
The transferred Windows evidence remains unchanged.

Installer SHA-256:
173d6d6c6d4e29628f7927072ac7d89a40e1deea61b491ae8fa41a8c53c84e94

The installer is Inno Setup 5.5.7 Unicode. InnoExtract extracted 83 application
files, including GamingMouse.exe, default profiles, macro definitions and UI
assets. There are no standalone DLLs in that extracted payload.

Extracted GamingMouse.exe and retained windows/sources/GamingMouse.exe are
byte-for-byte identical, SHA-256:
dd965474e2fb9ed0d72739215fa79b7a016c25d1347c4448d339c400c7e31dc4

The four retained English UI definition files also match their package copies:
skin_main_en.ini, skin_advance_en.ini, skin_color_en.ini and language_en.ini.
Machine-readable result: [installer-verification.json](installer-verification.json).

## Tools and reproduction

Ubuntu APT packages were downloaded, verified against the APT SHA-256 metadata,
and extracted under build/deps/innoextract with dpkg-deb --extract. No packages
were installed, and no package-maintainer scripts were run.

| Package | SHA-256 |
| --- | --- |
| innoextract 1.8-1.2build1 amd64 | 2517d99c802d48b597a90cb3176a26c5c3dce01934602aa607776b0b24b12b68 |
| libboost-program-options1.74.0 1.74.0-14ubuntu3 amd64 | 8b9611edde085371815615e3529fbbab3ad02965ec24b2cc46e0c1bb60cade5c |

InnoExtract's Boost runtime search path was supplied only for that subprocess.
Extraction destination: build/installer-unpacked. Log:
build/installer-extraction.log. Per-file payload hashes:
build/installer-payload.sha256. The build directory contains third-party vendor
files for analysis; none are bundled into the native Debian package.

This verifies provenance and static analysis applicability. It does not establish
physical controller identity, memory technology, settings persistence or the
behavior of untested commands.
