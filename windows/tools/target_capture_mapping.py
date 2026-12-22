"""Read-only hub/capture mapping for the known ST-MWG-01 parent on port 7.

No HID device is opened. No configuration or feature request is issued.
Queries USBPcap1's hub link, then only port 7 of the exact known root hub.
"""
import ctypes as C
from ctypes import wintypes as W
import json

k = C.WinDLL('kernel32', use_last_error=True)
k.CreateFileW.argtypes = [W.LPCWSTR,W.DWORD,W.DWORD,C.c_void_p,W.DWORD,W.DWORD,W.HANDLE]
k.CreateFileW.restype = W.HANDLE
k.DeviceIoControl.argtypes = [W.HANDLE,W.DWORD,C.c_void_p,W.DWORD,C.c_void_p,W.DWORD,C.POINTER(W.DWORD),C.c_void_p]
k.DeviceIoControl.restype = W.BOOL
k.CloseHandle.argtypes = [W.HANDLE]

def read_ioctl(path, code, payload=b'', size=4096):
    h = k.CreateFileW(path,0,3,None,3,0,None)
    if h == W.HANDLE(-1).value:
        raise C.WinError(C.get_last_error())
    try:
        inp = C.create_string_buffer(payload) if payload else None
        out = C.create_string_buffer(size)
        returned = W.DWORD()
        if not k.DeviceIoControl(h,code,inp,len(payload),out,size,C.byref(returned),None):
            raise C.WinError(C.get_last_error())
        return out.raw[:returned.value]
    finally:
        k.CloseHandle(h)

expected = r'\\?\USB#ROOT_HUB30#4&24f1d31e&0&0#{f18a0e88-c30c-11d0-8815-00a0c906bed8}'
link_bytes = read_ioctl(r'\\.\USBPcap1', 0x22200c)
link = link_bytes.decode('utf-16le').rstrip('\0')
print(json.dumps({'capture_device':r'\\.\USBPcap1','returned_hub_link':link}))
normalized = link.replace('\\??\\','\\\\?\\')
if normalized.lower() != expected.lower():
    raise SystemExit('Hub link differs from exact known parent; no port query performed')
raw = read_ioctl(expected,0x220448,(7).to_bytes(4,'little'))
print(json.dumps({'connection_index':7,'connection_info_ex_hex':raw.hex()}))
descriptor = raw[4:22]
vid = int.from_bytes(descriptor[8:10],'little')
pid = int.from_bytes(descriptor[10:12],'little')
if (vid,pid) != (0x30fa,0x1701):
    raise SystemExit('Port is not exact target; stop')
print(json.dumps({'vid':hex(vid),'pid':hex(pid),'device_descriptor_hex':descriptor.hex(),
                  'device_address':int.from_bytes(raw[25:27],'little'),
                  'open_pipes':int.from_bytes(raw[27:31],'little'),
                  'connection_status':int.from_bytes(raw[31:35],'little'),
                  'layout':'packed USB_NODE_CONNECTION_INFORMATION_EX (35-byte fixed header)'}))
