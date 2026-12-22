"""Offline USBPcap parser for the controlled mouse-only experiment."""
import collections
import datetime
import json
from pathlib import Path
import struct

folder = Path(__file__).resolve().parents[1] / 'live-dpi'
raw = (folder / 'controlled-dpi-02.pcap').read_bytes()
magic, major, minor, zone, sig, snaplen, linktype = struct.unpack_from('<IHHiIII',raw)
assert magic == 0xa1b2c3d4 and linktype == 249
offset, number = 24, 0
counts = collections.Counter()
control, all_meta = [], []
while offset < len(raw):
    assert offset + 16 <= len(raw), f'truncated record header at {offset}'
    sec, usec, included, original = struct.unpack_from('<IIII',raw,offset)
    packet_offset = offset + 16
    packet = raw[packet_offset:packet_offset+included]
    assert len(packet) == included, f'truncated packet at {offset}'
    header_len, irp, status, function, info, bus, address, endpoint, transfer, data_len = struct.unpack_from('<HQIHBHHBBI',packet)
    number += 1
    assert address == 4 and bus == 1, f'NON-TARGET PACKET {number}'
    counts[(bus,address,endpoint,transfer)] += 1
    meta = {'frame':number,'pcap_file_offset':packet_offset,'time_utc':datetime.datetime.fromtimestamp(sec+usec/1e6,datetime.timezone.utc).isoformat(),
            'time_epoch':sec+usec/1e6,'irp':hex(irp),'status':hex(status),'function':hex(function),'info':info,
            'bus':bus,'address':address,'endpoint':hex(endpoint),'transfer':transfer,'data_len':data_len}
    if transfer == 2:
        meta['stage'] = packet[27]
        data = packet[header_len:]
        if meta['stage'] == 0:
            request_type, request, value, index, length = struct.unpack_from('<BBHHH',data)
            meta.update({'bmRequestType':hex(request_type),'bRequest':hex(request),'wValue':hex(value),'wIndex':index,'wLength':length,'report_hex':data[8:].hex(' ')})
            assert (request_type,request,value,index,length)==(0x21,9,0x0307,1,8)
        else:
            meta['completion_data_hex'] = data.hex(' ')
        control.append(meta)
    all_meta.append(meta)
    offset = packet_offset + included
assert offset == len(raw)
audit = {'format':'pcap USBPcap DLT249','packets':number,'no_truncation':True,'all_packets_exact_bus_1_address_4':True,
         'traffic_counts':[{'bus':k[0],'address':k[1],'endpoint':hex(k[2]),'transfer':k[3],'packets':v} for k,v in counts.items()],
         'control_requests':sum('report_hex' in p for p in control),'control_completion_statuses':dict(collections.Counter(p['status'] for p in control if p['stage']!=0))}
(folder/'capture-audit.json').write_text(json.dumps(audit,indent=2)+'\n',encoding='utf-8')
(folder/'control-transfers.json').write_text(json.dumps(control,indent=2)+'\n',encoding='utf-8')
requests = [p for p in control if 'report_hex' in p]
lines = ['frame\tutc\tfile_offset\treport8\tgap_from_previous_ms']
previous = None
for p in requests:
    gap = '' if previous is None else f"{(p['time_epoch']-previous)*1000:.3f}"
    lines.append(f"{p['frame']}\t{p['time_utc']}\t0x{p['pcap_file_offset']:x}\t{p['report_hex']}\t{gap}")
    previous = p['time_epoch']
(folder/'set-feature-reports.tsv').write_text('\n'.join(lines)+'\n',encoding='utf-8')
assert len(requests) == 36
first, second = requests[:18], requests[18:]
diffs = []
for index,(a,b) in enumerate(zip(first,second),1):
    if a['report_hex'] != b['report_hex']:
        diffs.append({'batch_report':index,'changed_frame':a['frame'],'restored_frame':b['frame'],'changed':a['report_hex'],'restored':b['report_hex']})
(folder/'apply-batch-differences.json').write_text(json.dumps(diffs,indent=2)+'\n',encoding='utf-8')
print(json.dumps(audit,indent=2))
print(json.dumps(diffs,indent=2))
