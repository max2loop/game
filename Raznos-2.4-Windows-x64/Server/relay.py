"""Private Raznos 2.4 room relay. No external packages or persistent storage."""
import argparse
import asyncio
import struct
import time
from contextlib import suppress

CREATE, JOIN, READY, WELCOME, ARRIVE, LEFT, ERROR, PULSE = range(1,9)
ROSTER, START, STATE, INPUT, BLOCKS, LOBBY, EVENT, TEAM = range(9,17)
HOST_MESSAGES = {WELCOME,ROSTER,START,STATE,BLOCKS,LOBBY,EVENT,TEAM}
rooms = {}
active = 0
welcomed = set()

def frame(op, slot=0, data=b''):
    return struct.pack('<HBB',len(data),op,slot)+data

async def read_frame(reader):
    size,op,slot=struct.unpack('<HBB',await reader.readexactly(4))
    if size>16384:
        raise ValueError('frame size')
    return op,slot,await reader.readexactly(size)

def forward(writer, data):
    if writer.is_closing():
        return
    if writer.transport.get_write_buffer_size()>1048576:
        writer.close()
        return
    writer.write(data)

async def connection(reader, writer):
    global active
    active+=1
    room=None
    number=-1
    secret=0
    try:
        if active>160:
            return
        op,slot,data=await asyncio.wait_for(read_frame(reader),7)
        if slot!=0 or op not in (CREATE, JOIN) or len(data)!=24 or data[:4]!=b'RZ21':
            return
        secret=int.from_bytes(data[4:12],'little')
        if not (0<secret<1<<40):
            return
        if op==CREATE and secret not in rooms and len(rooms)<20:
            number=0
            rooms[secret]=room={0:writer}
            forward(writer,frame(READY))
        elif op==JOIN and secret in rooms and len(rooms[secret])<10:
            room=rooms[secret]
            number=next(i for i in range(1,10) if i not in room)
            room[number]=writer
            forward(room[0],frame(ARRIVE,number,data[12:]))
        else:
            writer.write(frame(ERROR,0,b'\x01'))
            await writer.drain()
            return
        interval=time.monotonic()
        frames=0
        while rooms.get(secret) is room:
            op,slot,data=await asyncio.wait_for(read_frame(reader),22)
            if time.monotonic()-interval>1:
                interval=time.monotonic()
                frames=0
            frames+=1
            if frames>(2400 if number==0 else 240):
                return
            if op==PULSE and not data:
                forward(writer,frame(PULSE))
            elif number==0 and op==ERROR and slot>0 and slot in room:
                guest=room[slot]
                forward(guest,frame(ERROR,0,data[:1]))
                guest.close()
            elif number==0 and op in HOST_MESSAGES:
                payload=frame(op,0,data)
                for peer,w in tuple(room.items()):
                    if not peer or slot not in (peer,255):
                        continue
                    # A second arrival may be waiting while the host sends
                    # the previous guest's roster or a running match update.
                    if op==WELCOME and slot==peer and data==bytes([peer]):
                        welcomed.add(w)
                    if w in welcomed:
                        forward(w,payload)
            elif number>0 and writer in welcomed and slot==0 and ((op==INPUT and len(data)==15) or (op==TEAM and len(data)==2)):
                forward(room[0],frame(op,number,data))
            else:
                return
    except (asyncio.IncompleteReadError,asyncio.TimeoutError,OSError,ValueError):
        pass
    finally:
        if room is not None and rooms.get(secret) is room:
            if number==0:
                del rooms[secret]
                for peer,w in tuple(room.items()):
                    if peer:
                        w.close()
            elif number>0:
                room.pop(number,None)
                forward(room[0],frame(LEFT,number))
        welcomed.discard(writer)
        active-=1
        writer.close()
        with suppress(OSError,asyncio.TimeoutError):
            await asyncio.wait_for(writer.wait_closed(),1)

async def serve(address):
    server=await asyncio.start_server(connection,address,38642,limit=32768)
    print('Raznos 2.4 | TCP 38642 | Ctrl+C to stop',flush=True)
    async with server:
        await server.serve_forever()

if __name__=='__main__':
    args=argparse.ArgumentParser()
    args.add_argument('--bind',default='0.0.0.0',help='IPv4 address of the server interface')
    try:
        asyncio.run(serve(args.parse_args().bind))
    except KeyboardInterrupt:
        pass
