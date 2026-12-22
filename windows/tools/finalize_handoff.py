"""Offline indexes, checks and SHA-256 manifest for this research handoff.

Uses only files under research/windows; no subprocesses, devices, or network.
Run with --verify-only to check the existing manifest without writing anything.
"""
import hashlib
import json
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
MANIFEST = ROOT / 'artifact-manifest.sha256'
INVENTORY = ROOT / 'extracted-file-inventory.txt'
HASHES = ROOT / 'asset-hashes.txt'
INVENTORY_MARKER = '=== FINAL RETAINED-ARTIFACT INVENTORY (2026-11-25) ==='
HASH_MARKER = '=== FINAL RETAINED-ARTIFACT SHA-256 (2026-11-25) ==='


def digest(path):
    hasher = hashlib.sha256()
    with path.open('rb') as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b''):
            hasher.update(chunk)
    return hasher.hexdigest()


def paths():
    return sorted((p for p in ROOT.rglob('*') if p.is_file()),
                  key=lambda p: p.relative_to(ROOT).as_posix())


def rel(path):
    return path.relative_to(ROOT).as_posix()


def verify_manifest():
    records = []
    for line in MANIFEST.read_text(encoding='utf-8-sig').splitlines():
        expected, name = line.split('  ', 1)
        path = (ROOT / name).resolve()
        assert path.is_relative_to(ROOT), name
        assert path.is_file(), f'Missing: {name}'
        assert digest(path) == expected, f'Hash mismatch: {name}'
        records.append(name)
    actual = {rel(p) for p in paths() if p != MANIFEST}
    assert set(records) == actual, sorted(set(records) ^ actual)
    assert len(records) == len(set(records)), 'Duplicate manifest path'
    return {'verified_files': len(records), 'all_manifest_hashes_match': True,
            'unlisted_files': 0, 'total_bytes_including_manifest':
            sum(p.stat().st_size for p in paths())}


if '--verify-only' in sys.argv:
    print(json.dumps(verify_manifest(), indent=2))
    raise SystemExit(0)

# Historical entries remain separately visible, including early installed-profile
# hashes. Subsequent runs replace only the generated section.
inventory_history = INVENTORY.read_text(encoding='utf-8-sig').split(INVENTORY_MARKER)[0]
hash_history = HASHES.read_text(encoding='utf-8-sig').split(HASH_MARKER)[0]

inventory_heading = (
    'HISTORICAL SCOPE NOTICE (added 2026-11-25)\n'
    'The original inventory below records PE extraction and a pre-existing installed\n'
    'directory at the initial observation time. Installed assets were not all copied.\n'
    'The vendor app was found already running; research did not launch or close it.\n'
    'Later separately approved live work is in live-dpi/. See windows-findings.md.\n'
    'Current portable files are listed in the FINAL RETAINED section at the end.\n\n')
hash_heading = (
    'HISTORICAL SCOPE NOTICE (added 2026-11-25)\n'
    'Original input/component/installed-asset hashes below are initial observations,\n'
    'not a statement that every installed asset is retained here. In particular early\n'
    'installed profile hashes and the later live-test baseline are different records.\n'
    'Current retained-artifact hashes are in the FINAL RETAINED section at the end.\n'
    'artifact-manifest.sha256 is the portable, complete final integrity list.\n\n')
if not inventory_history.startswith('HISTORICAL SCOPE NOTICE'):
    inventory_history = inventory_heading + inventory_history
if not hash_history.startswith('HISTORICAL SCOPE NOTICE'):
    hash_history = hash_heading + hash_history

versions = {
    'sources/GamingMouse.exe': 'FileVersion=1.0.0.1; ProductVersion=1.0.0.1',
    'sources/SWAPITECH_FIGHTER_ST-MWG-01.exe': 'FileVersion=not specified; ProductVersion=1.0',
}
excluded = {INVENTORY, HASHES, MANIFEST}
retained = [p for p in paths() if p not in excluded]
inventory_lines = [INVENTORY_MARKER,
    'Scope: actual files retained under research/windows; paths are relative.',
    'Index excludes itself, asset-hashes.txt and artifact-manifest.sha256 to avoid',
    'self-reference. The manifest separately covers both indexes.',
    'Format: path | bytes | observed PE versions where available', '']
for path in retained:
    name = rel(path)
    line = f'{name} | {path.stat().st_size}'
    if name in versions:
        line += ' | ' + versions[name]
    inventory_lines.append(line)
INVENTORY.write_text(inventory_history.rstrip() + '\n\n' +
                     '\n'.join(inventory_lines) + '\n', encoding='utf-8')

hash_lines = [HASH_MARKER,
    'Scope: actual retained files, including the updated inventory.',
    'Excludes asset-hashes.txt itself and artifact-manifest.sha256.',
    'Format: path | bytes | SHA-256', '']
for path in paths():
    if path in {HASHES, MANIFEST}:
        continue
    hash_lines.append(f'{rel(path)} | {path.stat().st_size} | {digest(path)}')
HASHES.write_text(hash_history.rstrip() + '\n\n' + '\n'.join(hash_lines) + '\n',
                  encoding='utf-8')

# Validate JSON, relative Markdown references, and critical copied evidence.
json_count = 0
for path in paths():
    if path.suffix.lower() == '.json':
        json.loads(path.read_text(encoding='utf-8-sig'))
        json_count += 1
broken_links = []
link_count = 0
for path in ROOT.rglob('*.md'):
    for href in re.findall(r'\]\(([^)]+)\)', path.read_text(encoding='utf-8-sig')):
        href = href.strip('<>').split('#', 1)[0]
        if not href or re.match(r'^[A-Za-z][A-Za-z0-9+.-]*:', href):
            continue
        link_count += 1
        if not (path.parent / href).exists():
            broken_links.append(f'{rel(path)}: {href}')
assert not broken_links, broken_links

expected_assets = {
    'sources/SWAPITECH_FIGHTER_ST-MWG-01.exe':
        '173d6d6c6d4e29628f7927072ac7d89a40e1deea61b491ae8fa41a8c53c84e94',
    'sources/SWAPITECH_FIGHTER_SOFTWARE_MANUAL.pdf':
        'bbb5315c20ddd4c8212767b6170badad499be8845d09ed7cea2a8e809c01b7a6',
    'sources/GamingMouse.exe':
        'dd965474e2fb9ed0d72739215fa79b7a016c25d1347c4448d339c400c7e31dc4',
    'live-dpi/controlled-dpi-02.pcap':
        'ad725e5911ab3041adaa5e701d6e74f0872bd818708f5fcb588b00019a71ad89',
    'live-dpi/config-before.ini':
        '541458ab7bdd758b62b2cb25d685ff0b783ff1d6c37296d61a639867c3a8f3e3',
}
for name, expected in expected_assets.items():
    assert digest(ROOT / name) == expected, name

source_tree = json.loads((ROOT / 'tools/usbpcap-source-tree.json').read_text(encoding='utf-8-sig'))
blobs = {item['path']: item['sha'] for item in source_tree['tree'] if item['type'] == 'blob'}
source_pairs = [(f'tools/usbpcap-{name}.c', f'USBPcapCMD/{name}.c')
                for name in ('cmd', 'descriptors', 'enum', 'filters', 'iocontrol', 'thread')]
source_pairs.append(('tools/USBPcap.h', 'USBPcapDriver/include/USBPcap.h'))
for local, remote in source_pairs:
    raw = (ROOT / local).read_bytes()
    blob_hash = hashlib.sha1(b'blob ' + str(len(raw)).encode() + b'\x00' + raw).hexdigest()
    assert blob_hash == blobs[remote], f'Git blob mismatch: {local}'

project = ROOT / 'ghidra-project/MouseResearch.rep'
assert (ROOT / 'ghidra-project/MouseResearch.gpr').exists()
assert (project / 'idata/00/00000000.prp').is_file()
assert len(list(project.rglob('*.gbf'))) >= 1

MANIFEST.write_text(''.join(f'{digest(p)}  {rel(p)}\n' for p in paths() if p != MANIFEST),
                    encoding='utf-8')
summary = verify_manifest()
summary.update({'valid_json_files': json_count, 'valid_relative_markdown_links': link_count,
                'critical_asset_hashes_match': len(expected_assets),
                'usbpcap_source_blobs_match_saved_tree': len(source_pairs),
                'ghidra_project_marker_and_database_present': True})
print(json.dumps(summary, indent=2))
