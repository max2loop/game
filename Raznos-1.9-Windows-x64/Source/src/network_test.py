import os,subprocess as sp,sys,contextlib
from pathlib import Path
bin='build/network_test'
relay_script=(Path('Server') if Path('Server/relay.py').is_file() else Path('../Server'))/'relay.py'
sp.run(['g++','-std=c++17','-O2','-Ibuild','-Wno-narrowing','-fno-math-errno','src/network_test.cpp','-o',bin,'-l:libGL.so.1'],check=True)
mobile=bin
if '--mobile' in sys.argv:
 mobile='build/mobile_test'
 sp.run(['g++','-std=c++17','-O2','-Ibuild','-Wno-narrowing','-fno-math-errno','android/peer.cpp','-o',mobile,'-l:libGLESv2.so.2'],check=True)
def run(relay,number):
 children=[]
 def launch(*args):
  p=sp.Popen(args,stdout=sp.PIPE,text=True)
  children.append(p)
  return p
 try:
  if relay:
   server=launch(sys.executable,relay_script,'--bind','127.0.0.1')
   assert server.stdout.readline().startswith('Raznos')
  host=launch(mobile if relay else bin,'host',str(int(relay)),str(number))
  first=host.stdout.readline()
  assert first.startswith('ROOM'),first
  code=first.split()[1]
  guests=[launch(bin if relay else mobile,code) for _ in range(number-1)]
  assert host.stdout.readline().startswith('START')
  assert host.stdout.readline().startswith('LATE')
  if number==2:guests.append(launch(bin if relay else mobile,code,'late'))
  else:
   full=launch(bin if relay else mobile,code,'late')
   assert full.communicate(timeout=5)[0].startswith('REJECT')
  out=host.communicate(timeout=15)[0];print('relay' if relay else 'direct',out,flush=True)
  assert host.returncode==0 and 'PASS' in out
  world=out.splitlines()[0].split()
  assert world[1]==world[2] and int(world[3])==len(guests)+1
  for c in guests:
   data=c.communicate(timeout=6)[0];print(data,flush=True)
   assert c.returncode==0 and 'PASS' in data
   received=data.split('CLIENT ')[1].splitlines()[0].split()
   assert received[:3]==world[1:4] and received[-1]==world[-1],(received,world)
 finally:
  for p in children:
   if p.poll() is None:p.terminate()
   p.wait()
run(False,2)
run(True,2)
if '--full' in sys.argv:
 run(False,4)
 run(True,4)
 run(False,10)
 run(True,10)
