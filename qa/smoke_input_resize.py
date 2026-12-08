#!/usr/bin/env python3
"""POSIX PTY: typed text survives resize; no hidden replay/new round."""
from smoke_terminal import Terminal
from pathlib import Path

t=Terminal(112,34)
try:
    t.expect('MENU CHINH');t.key(b'1');t.expect('KICH THUOC BAN CO');t.key(b'\r');t.expect('CHE DO CHOI');t.key(b'\r')
    t.expect('NEW GAME / X');t.key(b'Alix');t.expect('Alix_');t.resize(40,12);t.expect('NEW GAME / X','Alix_')
    t.key(b'\x7fce');t.expect('Alice_');t.resize(10,5);t.expect('Phong to');t.resize(112,34);t.expect('NEW GAME / X','Alice_');t.key(b'\r')
    t.expect('NEW GAME / O');t.key(b'Bob\r');t.expect('DONG HO');t.key(b'\r');t.expect('SO VAN');t.key(b'\r');t.expect('X: Alice','O: Bob','Nuoc: 0/169')
    t.key(b'\r');t.expect('Nuoc: 1/169');t.key(b'l');t.expect('LUU VAN CO');t.key(b'qa_res');t.expect('qa_res_');t.resize(55,12);t.expect('LUU VAN CO','qa_res_');t.key(b'ize\r');t.expect('Cua so qua nho');t.resize(112,34);t.expect('qa_resize','Nuoc: 1/169')
    f=Path(t.tmp.name)/'saves'/'qa_resize.caro';assert f.is_file();assert 'PLAYER1 Alice' in f.read_text()
    t.key(b'r');t.expect('DAU HANG');t.key(b'y');t.expect('Dau hang','Thang: 1');t.resize(30,12);t.expect('Cua so qua nho','Esc: Menu');t.key(b'y');t.resize(112,34);t.expect('Dau hang','Thang: 1');t.key(b'q');t.proc.wait(timeout=3)
    print('PASS: name and filename input survive resize, backspace, tiny-window recovery, and guarded result controls.')
finally:t.close()
