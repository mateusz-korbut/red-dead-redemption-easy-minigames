import ctypes, sys, struct
from ctypes import wintypes

pid = int(sys.argv[1])
addr = int(sys.argv[2], 16)
size = int(sys.argv[3]) if len(sys.argv) > 3 else 4096
out = sys.argv[4] if len(sys.argv) > 4 else 'dump.bin'

k32 = ctypes.WinDLL('kernel32', use_last_error=True)
k32.OpenProcess.restype = wintypes.HANDLE
k32.OpenProcess.argtypes = [wintypes.DWORD, wintypes.BOOL, wintypes.DWORD]
k32.ReadProcessMemory.argtypes = [wintypes.HANDLE, wintypes.LPCVOID, wintypes.LPVOID, ctypes.c_size_t, ctypes.POINTER(ctypes.c_size_t)]
PROCESS_READ = 0x0010 | 0x0400
h = k32.OpenProcess(PROCESS_READ, False, pid)
if not h:
    raise ctypes.WinError(ctypes.get_last_error())
buf = ctypes.create_string_buffer(size)
n = ctypes.c_size_t()
if not k32.ReadProcessMemory(h, ctypes.c_void_p(addr), buf, size, ctypes.byref(n)):
    raise ctypes.WinError(ctypes.get_last_error())
data = buf.raw[:n.value]
open(out, 'wb').write(data)
print('read', n.value, 'bytes to', out)
