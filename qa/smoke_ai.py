#!/usr/bin/env python3
"""Real terminal AI integration: human on both sides, save/load, turns and result."""
from smoke_terminal import Terminal
from pathlib import Path

def start(t,level,human_o):
    t.expect('MENU CHINH');t.key(b'1');t.expect('KICH THUOC BAN CO')
    for _ in range(3): t.key(b'w')
    t.key(b'\r');t.expect('NEW GAME / CHE DO CHOI');t.key(b's');t.key(b'\r');t.expect('NEW GAME / DO KHO')
    if level=='easy':t.key(b'w')
    if level=='hard':t.key(b's')
    t.key(b'\r');t.expect('NEW GAME / CHON QUAN')
    if human_o:t.key(b's')
    t.key(b'\r');t.expect('NEW GAME / NGUOI CHOI');t.key(b'Trong\n');t.expect('NEW GAME / DONG HO')
    t.key(b'\r');t.expect('NEW GAME / SO VAN');t.key(b'\r');t.expect('7 x 7')

t=Terminal(112,34)
try:
    start(t,'hard',True)
    t.expect('X: May (Kho)','O: Trong','Nuoc: 1/49','Luot O','May danh tai D4')
    # Center occupied by AI; invalid placement must not cause AI to move again.
    t.key(b'\r');t.expect('Nuoc: 1/49','Luot O','da co quan')
    t.key(b'd');t.key(b'\r');t.expect('Nuoc: 3/49','Luot O','May danh tai')
    t.key(b'\x1b');t.expect('TAM DUNG');t.key(b'n');t.expect('MENU CHINH','_autosave')
    save=Path(t.tmp.name)/'saves'/'_autosave.caro';data=save.read_text()
    assert 'MOVE_COUNT 3' in data and 'AI 3 2' in data and 'CURRENT_TURN 2' in data,data
    t.key(b'2');t.expect('LOAD GAME');t.key(b'\r');t.expect('Nuoc: 3/49','O: Trong','Luot O')
    t.key(b'r');t.expect('DAU HANG','Trong');t.key(b'y');t.expect('Dau hang','Thang: 1')
    t.key(b'q');t.proc.wait(timeout=3);assert t.proc.returncode==0
    assert 'STATUS 1' in save.read_text() and 'SCORES 1 0 0' in save.read_text()
    print('PASS: hard AI starts as X, occupied-cell guard, alternating turns, save/load human O, resign.')
finally:t.close()

t=Terminal(112,34)
try:
    start(t,'medium',False)
    t.expect('X: Trong','O: May (Vua)','Nuoc: 0/49','Luot X')
    t.key(b'\r');t.expect('Nuoc: 2/49','Luot X','May danh tai')
    t.key(b'h');t.expect('XIN HOA','May dong y hoa');t.key(b'y');t.expect('Dong y hoa','Hoa: 1')
    t.key(b'q');t.proc.wait(timeout=3);assert t.proc.returncode==0
    print('PASS: medium AI plays O, human X starts, draw offer and result.')
finally:t.close()
