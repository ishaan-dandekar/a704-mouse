"""Check capture-driver access only; no filtering or read is started."""
from target_capture_mapping import k, W, C
h = k.CreateFileW(r'\\.\USBPcap1',0xc0000000,3,None,3,0,None)
if h == W.HANDLE(-1).value:
    print('READ_WRITE_ACCESS_DENIED', C.get_last_error())
else:
    print('READ_WRITE_ACCESS_OK_NO_CAPTURE_STARTED')
    k.CloseHandle(h)
