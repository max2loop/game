from pathlib import Path
import subprocess as sp
import sys
exe = 'build/match_net'
sp.run(['g++','-std=c++17','-O2','-Ibuild','-Wno-narrowing','-fno-math-errno','src/match_net.cpp','-o',exe,'-l:libGL.so.1'], check=True)
relay = Path('Server/relay.py')
if not relay.is_file():
    relay = Path('..') / relay
for use_relay in (0,1):
    processes = []
    def launch(*args):
        p = sp.Popen(args,stdout=sp.PIPE,text=True)
        processes.append(p)
        return p
    try:
        if use_relay:
            server = launch(sys.executable,relay,'--bind','127.0.0.1')
            assert server.stdout.readline().startswith('Raznos')
        host = launch(exe,'host',str(use_relay))
        code = host.stdout.readline().split()[1]
        guest = launch(exe,code,'guest')
        for p in (host,guest):
            out = p.communicate(timeout=50)[0]
            print('relay' if use_relay else 'direct',p.returncode,out)
            assert p.returncode==0 and 'PASS' in out
    finally:
        for p in processes:
            if p.poll() is None:
                p.terminate()
            p.wait()
