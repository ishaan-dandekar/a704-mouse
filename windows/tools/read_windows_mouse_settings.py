"""Read Windows pointer speed and wheel lines without changing them."""
import ctypes as C
import json
u = C.WinDLL('user32', use_last_error=True)
results = {}
for name, action in [('pointer_speed',0x70),('wheel_scroll_lines',0x68)]:
    value = C.c_uint()
    if not u.SystemParametersInfoW(action,0,C.byref(value),0):
        raise C.WinError(C.get_last_error())
    results[name] = value.value
print(json.dumps(results))
