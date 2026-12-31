#!/usr/bin/env python3
"""Owner-local USB qualification. Requires a non-publishable diagnostic build.

Keep one raw serial descriptor open: do not toggle DTR/RTS while testing.
The private Unix socket has mode 0600. Requests are never written to logs.
Credentials may only be passed in process memory through query(), not CLI args.
"""
import argparse
import fcntl
import json
import os
from pathlib import Path
import select
import signal
import socket
import termios
import time

DEFAULT_SOCKET='/tmp/earthwild-qualification.sock'

def query(request,timeout=15,path=DEFAULT_SOCKET):
    with socket.socket(socket.AF_UNIX,socket.SOCK_STREAM) as client:
        client.settimeout(timeout+2)
        client.connect(path)
        client.sendall(json.dumps(request,ensure_ascii=False,separators=(',',':')).encode()+b'\n')
        data=bytearray()
        while b'\n' not in data:
            piece=client.recv(16384)
            if not piece:raise RuntimeError('Qualification socket closed')
            data.extend(piece)
            if len(data)>32768:raise RuntimeError('Response exceeds bound')
        reply=json.loads(data.split(b'\n',1)[0])
        if 'host_error' in reply:raise RuntimeError(reply['host_error'])
        return reply

def redacted(value):
    names=set()
    def collect(v):
        if isinstance(v,dict):
            for key,item in v.items():
                if key=='ssid' and isinstance(item,str) and item:names.add(item)
                else:collect(item)
        elif isinstance(v,list):
            for item in v:collect(item)
    collect(value)
    def clean(v):
        if isinstance(v,dict):return {k:('<network>' if k=='ssid' else clean(x)) for k,x in v.items() if k not in ('password','secret')}
        if isinstance(v,list):return [clean(x) for x in v]
        if isinstance(v,str):
            for name in names:v=v.replace(name,'<network>')
        return v
    return clean(value)

def raw_port(path):
    fd=os.open(path,os.O_RDWR|os.O_NOCTTY|os.O_NONBLOCK)
    fcntl.flock(fd,fcntl.LOCK_EX|fcntl.LOCK_NB)
    cfg=termios.tcgetattr(fd)
    cfg[0]=0;cfg[1]=0;cfg[3]=0
    cfg[2]=(cfg[2]&~(termios.PARENB|termios.CSTOPB|termios.CSIZE|termios.HUPCL))|termios.CS8|termios.CLOCAL|termios.CREAD
    for flag in ('CRTSCTS','CCTS_OFLOW','CRTS_IFLOW'):cfg[2]&=~getattr(termios,flag,0)
    cfg[4]=cfg[5]=termios.B115200;cfg[6][termios.VMIN]=0;cfg[6][termios.VTIME]=0
    termios.tcsetattr(fd,termios.TCSANOW,cfg)
    return fd

def serve(port,path,log_path,lifetime):
    fd=raw_port(port)
    listener=socket.socket(socket.AF_UNIX,socket.SOCK_STREAM)
    target=Path(path)
    if target.exists():
        try:
            with socket.socket(socket.AF_UNIX,socket.SOCK_STREAM)as old:old.connect(path)
        except OSError:target.unlink()
        else:raise RuntimeError('Another qualification server owns this socket')
    listener.bind(path);os.chmod(path,0o600);listener.listen(4)
    log=open(log_path,'ab',buffering=0);os.chmod(log_path,0o600)
    serial=bytearray();request_id=0;pending=None;deadline=0;end=time.monotonic()+lifetime;stopping=[False]
    signal.signal(signal.SIGTERM,lambda *_:stopping.__setitem__(0,True))
    def reply(value):
        nonlocal pending
        if pending:
            try:pending.sendall(json.dumps(value,separators=(',',':')).encode()+b'\n')
            except OSError:pass
            pending.close();pending=None
    print('Private USB qualification control ready',flush=True)
    try:
        while time.monotonic()<end and not stopping[0]:
            ready=select.select([fd,listener],[],[],.1)[0]
            if fd in ready:
                try:data=os.read(fd,8192)
                except BlockingIOError:data=b''
                if data:
                    log.write(data);serial.extend(data)
                    while b'\n' in serial:
                        line,_,serial=serial.partition(b'\n')
                        if b'@EW_DIAG ' in line:
                            try:value=json.loads(line.split(b'@EW_DIAG ',1)[1])
                            except (ValueError,UnicodeError):continue
                            if pending and value.get('id')==request_id:reply(value)
                    if len(serial)>16384:serial.clear()
            if listener in ready:
                client,_=listener.accept();client.settimeout(2)
                if pending:
                    client.sendall(b'{"host_error":"Device request already pending"}\n');client.close();continue
                try:
                    data=bytearray()
                    while b'\n' not in data:
                        part=client.recv(2048)
                        if not part:raise ValueError('Incomplete request')
                        data.extend(part)
                        if len(data)>2048:raise ValueError('Request exceeds bound')
                    value=json.loads(data.split(b'\n',1)[0])
                    if value.get('host')=='stop':
                        client.sendall(b'{"accepted":true}\n');client.close();stopping[0]=True;continue
                    request_id+=1;value['id']=request_id
                    wire=json.dumps(value,ensure_ascii=False,separators=(',',':')).encode()+b'\n'
                    if len(wire)>512:raise ValueError('Device command exceeds bound')
                    pending=client;deadline=time.monotonic()+12
                    os.write(fd,wire)
                    value.pop('password',None)
                    data[:]=b'\0'*len(data)
                    del wire,value,data
                except (OSError,ValueError):
                    if pending:reply({'host_error':'Invalid or failed command'})
                    else:client.sendall(b'{"host_error":"Invalid request"}\n');client.close()
            if pending and time.monotonic()>deadline:reply({'host_error':'Device reply timed out'})
    finally:
        reply({'host_error':'Qualification server stopped'})
        log.close();listener.close();os.close(fd)
        if target.exists():target.unlink()

def main():
    p=argparse.ArgumentParser(description=__doc__)
    sub=p.add_subparsers(dest='mode',required=True)
    server=sub.add_parser('serve');server.add_argument('--port',required=True);server.add_argument('--socket',default=DEFAULT_SOCKET);server.add_argument('--log',required=True);server.add_argument('--lifetime',type=int,default=3600)
    request=sub.add_parser('request');request.add_argument('op',choices=['status','wifi_on','wifi_off','reconnect','scan','check_update','repair_artwork','install_update','navigate']);request.add_argument('--page',choices=['start','team','bag','settings','map','back']);request.add_argument('--socket',default=DEFAULT_SOCKET)
    a=p.parse_args()
    if a.mode=='serve':serve(a.port,a.socket,a.log,a.lifetime)
    else:
        command={'op':a.op}
        if a.page:command['page']=a.page
        print(json.dumps(redacted(query(command,path=a.socket)),indent=2))

if __name__=='__main__':main()
