#!/usr/bin/env python3
"""Real POSIX PTY history/undo/replay, save/load, and Best-of side swap."""
from smoke_terminal import Terminal
from pathlib import Path

def start(t,ai=False):
    t.expect('MENU CHINH');t.key(b'1');t.expect('KICH THUOC BAN CO')
    for _ in range(3):t.key(b'w')
    t.key(b'\r');t.expect('CHE DO CHOI')
    if ai:t.key(b's')
    t.key(b'\r')
    if ai:
        t.expect('DO KHO');t.key(b'\r');t.expect('CHON QUAN');t.key(b's');t.key(b'\r');t.expect('NGUOI CHOI');t.key(b'Alice\n')
    else:
        t.expect('NEW GAME / X');t.key(b'Alice\n');t.expect('NEW GAME / O');t.key(b'Bob\n')
    t.expect('DONG HO');t.key(b'\r');t.expect('SO VAN')
    if not ai:t.key(b's')
    t.key(b'\r');t.expect('7 x 7')

t=Terminal(112,34)
try:
    start(t);t.expect('BO3','Luot X');t.key(b'\r');t.expect('Nuoc: 1/49','Luot O');t.key(b'd');t.key(b'\r');t.expect('Nuoc: 2/49','Luot X')
    t.key(b'i');t.expect('LICH SU NUOC DI','1. X: Hang 4 / Cot 4','2. O: Hang 4 / Cot 5');t.resize(90,28);t.expect('LICH SU NUOC DI');t.key(b'i');t.expect('Nuoc: 2/49')
    t.key(b'v');t.expect('XEM LAI 0/2','Nuoc: 0/49');t.key(b'd');t.expect('XEM LAI 1/2','Nuoc: 1/49');t.key(b'd');t.expect('XEM LAI 2/2','Nuoc: 2/49');t.key(b'a');t.expect('XEM LAI 1/2');t.key(b'v');t.expect('Nuoc: 2/49','Luot X')
    t.key(b'u');t.expect('Da hoan tac','Nuoc: 1/49','Luot O');t.key(b'p');t.expect('TAM DUNG');t.key(b'n');t.expect('MENU CHINH')
    save=Path(t.tmp.name)/'saves'/'_autosave.caro';data=save.read_text();assert 'VERSION 4' in data and 'SERIES 3' in data and 'HISTORY 1 -1 -1 1' in data,data
    t.key(b'2');t.expect('LOAD GAME');t.key(b'\r');t.expect('Nuoc: 1/49','Luot O','BO3');t.key(b'u');t.expect('Nuoc: 0/49','Luot X')
    t.key(b'r');t.expect('DAU HANG');t.key(b'y');t.expect('Dau hang','Thang: 1');t.key(b'b');t.expect('X: Bob','O: Alice','BO3','Van 2/3')
    # Alice as O resigns after Bob places a stone. Bob wins the series (2-0).
    t.key(b'\r');t.expect('Luot O');t.key(b'r');t.expect('DAU HANG','Alice');t.key(b'y');t.expect('Bob thang chung cuoc','Thang: 2')
    t.key(b'v');t.expect('XEM LAI 0/1');t.key(b'd');t.expect('XEM LAI 1/1');t.key(b'v');t.expect('Bob thang chung cuoc')
    t.key(b'y');t.expect('Van moi bat dau','Van 1/3','Thang: 0');t.key(b'p');t.expect('TAM DUNG');t.key(b'n');t.expect('MENU CHINH');t.key(b'5');t.proc.wait(timeout=3)
    assert 'SCORES 0 0 0' in save.read_text()
    print('PASS: local undo, history/replay modal resize, V4 save/load, color swap, BO3 clinch and new series.')
finally:t.close()

t=Terminal(112,34)
try:
    start(t,True);t.expect('X: May (Vua)','O: Alice','Nuoc: 1/49','Luot O');t.key(b'u');t.expect('Khong co nuoc di co the hoan tac','Nuoc: 1/49');t.key(b'd');t.key(b'\r');t.expect('Nuoc: 3/49','Luot O');t.key(b'u');t.expect('Nuoc: 1/49','Luot O');t.key(b'i');t.expect('1. X: Hang 4 / Cot 4');assert '2. O:' not in t.screen();t.key(b'i');t.expect('Nuoc: 1/49');t.key(b'p');t.expect('TAM DUNG');t.key(b'n');t.expect('MENU CHINH');t.key(b'5');t.proc.wait(timeout=3)
    print('PASS: PvE undo removes human move plus AI response; cannot remove AI opening.')
finally:t.close()
