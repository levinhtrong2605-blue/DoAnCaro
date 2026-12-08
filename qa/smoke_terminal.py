#!/usr/bin/env python3
"""POSIX PTY integration test. Minimal ANSI screen model; not Windows validation."""
import os, pty, fcntl, termios, struct, select, subprocess, tempfile, time, re, sys
from pathlib import Path

exe = Path(sys.argv[1] if len(sys.argv)>1 else './caro').resolve()

class Terminal:
    def __init__(self, cols, rows):
        self.master,self.slave=pty.openpty()
        self.pending=''
        self.resize(cols,rows)
        self.tmp=tempfile.TemporaryDirectory()
        self.proc=subprocess.Popen([str(exe)],stdin=self.slave,stdout=self.slave,stderr=self.slave,cwd=self.tmp.name)
        os.close(self.slave)
        self.slave=None
    def resize(self,c,r):
        self.cols,self.rows=c,r
        self.cells=[[' ']*c for _ in range(r)]
        self.x=self.y=0
        fcntl.ioctl(self.master,termios.TIOCSWINSZ,struct.pack('HHHH',r,c,0,0))
    def feed(self,data):
        s=self.pending+data.decode('utf-8','replace');self.pending='';i=0
        while i<len(s):
            ch=s[i]
            if ch=='\x1b':
                m=re.match(r'\x1b\[([?0-9;]*)([A-Za-z])',s[i:])
                if not m:
                    if i==len(s)-1 or s[i:].startswith('\x1b['): self.pending=s[i:];break
                    i+=1;continue
                nums,cmd=m.groups(); i+=len(m.group(0))
                if cmd=='H':
                    vals=nums.split(';') if nums else ['1','1']
                    self.y=min(self.rows-1,int(vals[0] or 1)-1); self.x=min(self.cols-1,int(vals[1] or 1)-1) if len(vals)>1 else 0
                elif cmd=='J' and nums=='2': self.cells=[[' ']*self.cols for _ in range(self.rows)]
                continue
            if ch=='\r':self.x=0
            elif ch=='\n':self.y=min(self.rows-1,self.y+1)
            elif ch=='\b':self.x=max(0,self.x-1)
            elif ord(ch)>=32:
                self.cells[self.y][self.x]=ch
                self.x+=1
                if self.x>=self.cols:self.x=0;self.y=min(self.rows-1,self.y+1)
            i+=1
    def drain(self,seconds=.3):
        until=time.monotonic()+seconds
        while time.monotonic()<until:
            ready,_,_=select.select([self.master],[],[],min(.05,max(0,until-time.monotonic())))
            if ready:
                try: b=os.read(self.master,65536)
                except OSError:break
                if not b:break
                self.feed(b)
    def screen(self): return '\n'.join(''.join(row) for row in self.cells)
    def expect(self,*words):
        for _ in range(30):
            self.drain(.15)
            if all(w in self.screen() for w in words):return
        raise AssertionError((words,self.screen()))
    def key(self,b):
        os.write(self.master,b);self.drain(.2)
    def close(self):
        if self.proc.poll() is None:self.proc.kill()
        self.proc.wait();os.close(self.master);self.tmp.cleanup()

if __name__ == '__main__':
    term=Terminal(112,34)
    try:
        term.expect('MENU CHINH','New Game')
        term.resize(80,24);term.expect('MENU CHINH','New Game')
        term.key(b'1');term.expect('KICH THUOC BAN CO','13 x 13')
        term.key(b'\r');term.expect('NEW GAME / CHE DO CHOI');term.key(b'\r');term.expect('NEW GAME / X')
        term.key(b'Alice\n');term.expect('NEW GAME / O')
        term.key(b'Bob\n');term.expect('NEW GAME / DONG HO');term.key(b'\r');term.expect('NEW GAME / SO VAN');term.key(b'\r');term.expect('13 x 13','X: Alice','O: Bob','Nuoc: 0/169')
        assert 'MENU CHINH' not in term.screen()
        term.key(b'\r');term.expect('Nuoc: 1/169','Luot O')
        term.resize(120,40);term.expect('13 x 13','X: Alice','O: Bob','[X]','Nuoc: 1/169')
        assert 'MENU CHINH' not in term.screen()
        term.resize(30,12);term.expect('Cua so qua nho');term.key(b'\r')
        term.resize(80,24);term.expect('13 x 13','Nuoc: 1/169','X: Alice','O: Bob')
        term.key(b'l');term.expect('LUU VAN CO','Ten tep')
        term.key(b'qa_save\n');term.expect('13 x 13','Nuoc: 1/169','qa_save')
        term.key(b'r');term.expect('DAU HANG');term.resize(100,30);term.expect('DAU HANG','Y: Dong y');term.key(b'n');term.expect('13 x 13','Nuoc: 1/169')
        term.key(b'l');term.expect('LUU VAN CO');term.key(b'qa_save\n');term.expect('Tep da ton tai');term.resize(90,28);term.expect('Tep da ton tai');term.key(b'y');term.expect('13 x 13','qa_save')
        term.key(b'\x1b');term.expect('Luu truoc khi thoat')
        term.resize(112,34);term.expect('Luu truoc khi thoat','Tu luu');term.key(b'n');term.expect('MENU CHINH','Load Game');assert 'X: Alice' not in term.screen()
        term.key(b'2');term.expect('LOAD GAME','qa_save','_autosave')
        term.key(b's');term.key(b'\r');term.expect('13 x 13','Nuoc: 1/169','X: Alice','O: Bob')
        term.key(b'\x1b');term.expect('Luu truoc khi thoat')
        term.key(b'n');term.expect('MENU CHINH');term.key(b'5')
        term.proc.wait(timeout=3);assert term.proc.returncode==0
        print('PASS: menu resize, 13x13 start, move, resize/recover, small-window input guard, save, menu clear, load, exit.')
    finally:term.close()
