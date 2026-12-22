"""Read cached HID attributes/caps from the exact target's Col03/Col04 only.

No HID Feature, Output, or Input report API is used. CreateFile requests zero
access. Paths were observed in the exact target's pnputil subtree, not derived
from a vendor-only or HID-class enumeration.
"""
import ctypes as c
from ctypes import wintypes as w
import json
from pathlib import Path
import subprocess

PARENT = r'USB\VID_30FA&PID_1701\5&1bff3bc1&0&7'
PATHS = [
    r'\\?\HID#VID_30FA&PID_1701&MI_01&Col03#7&2541ee9b&0&0002#{4d1e55b2-f16f-11cf-88cb-001111000030}',
    r'\\?\HID#VID_30FA&PID_1701&MI_01&Col04#7&2541ee9b&0&0003#{4d1e55b2-f16f-11cf-88cb-001111000030}',
]

class Attributes(c.Structure):
    _fields_ = [('Size', w.ULONG), ('VendorID', w.USHORT),
                ('ProductID', w.USHORT), ('VersionNumber', w.USHORT)]

class Caps(c.Structure):
    _fields_ = [('Usage',w.USHORT),('UsagePage',w.USHORT),
                ('InputReportByteLength',w.USHORT),
                ('OutputReportByteLength',w.USHORT),
                ('FeatureReportByteLength',w.USHORT),
                ('Reserved',w.USHORT*17),
                ('NumberLinkCollectionNodes',w.USHORT),
                ('NumberInputButtonCaps',w.USHORT),
                ('NumberInputValueCaps',w.USHORT),
                ('NumberInputDataIndices',w.USHORT),
                ('NumberOutputButtonCaps',w.USHORT),
                ('NumberOutputValueCaps',w.USHORT),
                ('NumberOutputDataIndices',w.USHORT),
                ('NumberFeatureButtonCaps',w.USHORT),
                ('NumberFeatureValueCaps',w.USHORT),
                ('NumberFeatureDataIndices',w.USHORT)]

k = c.WinDLL('kernel32', use_last_error=True)
h = c.WinDLL('hid', use_last_error=True)
k.CreateFileW.argtypes = [w.LPCWSTR,w.DWORD,w.DWORD,c.c_void_p,w.DWORD,w.DWORD,w.HANDLE]
k.CreateFileW.restype = w.HANDLE
k.CloseHandle.argtypes = [w.HANDLE]
h.HidD_GetAttributes.argtypes = [w.HANDLE,c.POINTER(Attributes)]
h.HidD_GetAttributes.restype = c.c_ubyte
h.HidD_GetPreparsedData.argtypes = [w.HANDLE,c.POINTER(c.c_void_p)]
h.HidD_GetPreparsedData.restype = c.c_ubyte
h.HidD_FreePreparsedData.argtypes = [c.c_void_p]
h.HidD_FreePreparsedData.restype = c.c_ubyte
h.HidP_GetCaps.argtypes = [c.c_void_p,c.POINTER(Caps)]
h.HidP_GetCaps.restype = c.c_long

tree = subprocess.check_output(['pnputil','/enum-devicetree',PARENT,'/interfaces'], text=True)
if PARENT.lower() not in tree.lower():
    raise SystemExit('Exact parent missing; no HID collection opened')
for p in PATHS:
    if p.lower() not in tree.lower():
        raise SystemExit('Expected target-child path missing; no HID collection opened')

results=[]
for p in PATHS:
    handle=k.CreateFileW(p,0,3,None,3,0,None)
    if handle==w.HANDLE(-1).value:
        raise c.WinError(c.get_last_error())
    pp=c.c_void_p()
    try:
        attrs=Attributes()
        attrs.Size=c.sizeof(attrs)
        if not h.HidD_GetAttributes(handle,c.byref(attrs)):
            raise c.WinError(c.get_last_error())
        if (attrs.VendorID,attrs.ProductID)!=(0x30fa,0x1701):
            raise RuntimeError('Attributes differ from exact target; stop')
        if not h.HidD_GetPreparsedData(handle,c.byref(pp)):
            raise c.WinError(c.get_last_error())
        caps=Caps()
        status=h.HidP_GetCaps(pp,c.byref(caps))
        if status!=0x110000:
            raise RuntimeError(f'HidP_GetCaps status {status:#x}')
        if caps.Usage!=1 or caps.UsagePage not in (0xff00,0xff01):
            raise RuntimeError('Collection is not expected vendor usage; stop')
        results.append({'path':p,'VID':f'{attrs.VendorID:04x}',
          'PID':f'{attrs.ProductID:04x}','VersionNumber':f'{attrs.VersionNumber:04x}',
          'UsagePage':f'{caps.UsagePage:04x}',
          'caps':{n:getattr(caps,n) for n,_ in Caps._fields_ if n!='Reserved'},
          'caps_raw_hex':bytes(caps).hex(),'HidP_GetCaps_status':f'{status:#x}'})
    finally:
        if pp.value:
            h.HidD_FreePreparsedData(pp)
        k.CloseHandle(handle)

out={'exact_parent':PARENT,'method':'zero-access CreateFile; HidD_GetAttributes; HidD_GetPreparsedData; HidP_GetCaps; free/close',
     'input_report_reads':0,'feature_requests':0,'output_reports':0,
     'attributes_size':c.sizeof(Attributes),'caps_size':c.sizeof(Caps),'collections':results}
text=json.dumps(out,indent=2)
Path(__file__).with_name('vendor-caps.json').write_text(text+'\n',encoding='utf-8')
print(text)
