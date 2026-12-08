#!/usr/bin/env python3
"""Actual PTY countdown, pause, skip, result, autosave and reload smoke tests."""
from smoke_terminal import Terminal
from pathlib import Path
import re
import os

def clocks(t):
    return re.findall(r'Gio: (\d\d:\d\d)',t.screen())

def new_game(t,skip):
    t.expect('MENU CHINH')
    t.key(b'1');t.expect('KICH THUOC BAN CO')
    t.key(b'w');t.key(b'w');t.key(b'w');t.key(b'\r');t.expect('NEW GAME / CHE DO CHOI');t.key(b'\r');t.expect('NEW GAME / X')
    t.key(b'Alice\n');t.expect('NEW GAME / O');t.key(b'Bob\n');t.expect('NEW GAME / DONG HO')
    t.key(b'w');t.key(b'\r');t.expect('NEW GAME / THOI LUONG')
    t.key(b'w');t.key(b'w');t.key(b'\r');t.expect('NEW GAME / HET GIO')
    if skip: t.key(b's')
    t.key(b'\r');t.expect('NEW GAME / SO VAN');t.key(b'\r');t.expect('7 x 7','Nuoc: 0/49','Luot X','Gio: 00:10')

# Optional scenario filter for slower CI/PTY environments.
scenario=os.environ.get("CARO_CLOCK_SCENARIO", "all")
if scenario in ("all", "skip"):
    t=Terminal(112,34)
    try:
        new_game(t,True)
        t.drain(1.3); assert clocks(t)[0] < '00:10', t.screen()
        t.key(b'p');t.expect('TAM DUNG');t.drain(2.2)
        t.key(b'p');t.expect('7 x 7','Luot X')
        # After a 2-second pause, only ~2 seconds of game time should have elapsed.
        assert clocks(t)[0] >= '00:07',t.screen()
        t.drain(10.0);t.expect('Het gio - mat luot','Luot O','Nuoc: 0/49')
        t.key(b'\r');t.expect('Nuoc: 1/49','Luot X')
        t.key(b'r');t.expect('DAU HANG');t.key(b'n');t.expect('Da huy dau hang','Nuoc: 1/49')
        t.key(b'h');t.expect('XIN HOA');t.key(b'n');t.expect('Tu choi hoa')
        t.key(b'\x1b');t.expect('TAM DUNG');t.key(b'n');t.expect('MENU CHINH','_autosave')
        save=Path(t.tmp.name)/'saves'/'_autosave.caro'
        text=save.read_text();assert 'VERSION 4' in text and 'MOVE_COUNT 1' in text and 'MATCH 0 1 0 1 0' in text,text
        t.key(b'2');t.expect('LOAD GAME','_autosave');t.key(b'\r');t.expect('7 x 7','Luot X','Nuoc: 1/49')
        t.key(b'r');t.expect('DAU HANG');t.key(b'y');t.expect('Van co ket thuc','Dau hang','Thang: 1')
        t.key(b'm');t.expect('MENU CHINH')
        text=save.read_text();assert 'STATUS 2' in text and 'SCORES 0 1 0' in text and 'MATCH 0 1 4 1 0' in text,text
        # Reload final result: must not count twice.
        t.key(b'2');t.expect('LOAD GAME');t.key(b'\r');t.expect('Dau hang','Thang: 1')
        t.key(b'm');t.expect('MENU CHINH');assert 'SCORES 0 1 0' in save.read_text()
        t.key(b'5');t.proc.wait(timeout=3);assert t.proc.returncode==0
        print('PASS: real countdown, pause, skip, move, cancel resign/draw, autosave, reload, resign, score idempotence.')
    finally:t.close()

if scenario in ("all", "loss"):
    t=Terminal(112,34)
    try:
        new_game(t,False)
        t.drain(10.7);t.expect('Het gio','Van co ket thuc','Thang: 1')
        t.key(b'y');t.expect('Van moi bat dau','Nuoc: 0/49','Gio: 00:10','Luot X')
        t.key(b'h');t.expect('XIN HOA');t.key(b'y');t.expect('Dong y hoa','Hoa: 1')
        t.key(b'q');t.proc.wait(timeout=3);assert t.proc.returncode==0
        text=(Path(t.tmp.name)/'saves'/'_autosave.caro').read_text()
        assert 'STATUS 3' in text and 'SCORES 0 1 1' in text,text
        print('PASS: real per-turn timeout loss, next round clock reset, agreed draw, final autosave.')
    finally:t.close()
