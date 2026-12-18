from pathlib import Path
import subprocess as sp,re
def run(*a,**kw):
 sp.run(a,check=True,**kw)
b=Path('build')
b.mkdir(exist_ok=True)
Path('out').mkdir(exist_ok=True)
if not (b/'atlas.bin').exists():run('python3','src/font.py')
run('g++','-std=c++17','-DWIN','-mabi=ms','-mno-red-zone','-fshort-wchar','-ffreestanding','-fpie','-fno-asynchronous-unwind-tables','-fno-unwind-tables','-fno-stack-protector','-fno-exceptions','-fno-rtti','-fno-ident','-fno-math-errno','-Wno-narrowing','-O2','-Ibuild','-c','src/win.cpp','-o','build/raznos.o')
run('objcopy','-R','.note.GNU-stack','build/raznos.o')
undef=sp.check_output(['nm','-u','build/raznos.o']).decode().splitlines()
lib={k:[] for k in ['kernel32','user32','gdi32','opengl32','winmm','msvcrt','ws2_32','iphlpapi','bcrypt','advapi32']}
for line in undef:
 n=line.split()[-1]
 if n in 'GetModuleHandleW ExitProcess Sleep QueryPerformanceCounter QueryPerformanceFrequency GlobalAlloc GlobalFree GlobalLock GlobalUnlock GlobalSize'.split():l='kernel32'
 elif n in 'ChoosePixelFormat SetPixelFormat SwapBuffers'.split():l='gdi32'
 elif n.startswith(('gl','wgl')):l='opengl32'
 elif n in ('RegSetKeyValueW','RegGetValueW'):l='advapi32'
 elif n=='BCryptGenRandom':l='bcrypt'
 elif n=='GetIpAddrTable':l='iphlpapi'
 elif n in 'socket bind listen accept connect closesocket ioctlsocket setsockopt send recv WSAStartup WSAGetLastError'.split():l='ws2_32'
 elif n.startswith('wave'):l='winmm'
 elif n in 'sin cos sincos tan atan2 memset memcpy memmove sqrt pow'.split():l='msvcrt'
 else:l='user32'
 lib[l].append(n)
libs=[]
for dll,funcs in lib.items():
 stem='build/'+dll
 print(dll,funcs)
 assert 'sincos' not in funcs
 Path(stem+'.def').write_text('LIBRARY '+dll+'.dll\nEXPORTS\n '+'\n '.join(funcs)+'\n')
 run('as','-o',stem+'.o',input=''.join('.globl '+n+'; '+n+': ret\n' for n in funcs).encode())
 run('ld','-mi386pep','-shared','--out-implib',stem+'.a',stem+'.def',stem+'.o','-o',stem+'.dll')
 libs.append(stem+'.a')
run('ld','-mi386pep','--subsystem','windows','--stack','8388608,131072','--no-insert-timestamp','--nxcompat','--dynamicbase','-s','-e','start','build/raznos.o',*libs,'-o','out/Raznos.exe')
