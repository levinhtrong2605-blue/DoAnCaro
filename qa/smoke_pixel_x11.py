#!/usr/bin/env python3
"""Drive the actual X11 window with XTEST; inspect save files. Needs python-xlib, Pillow (screenshots only), Xvfb.
Usage: DISPLAY=:91 python qa/smoke_pixel_x11.py /path/to/caro_pixel [screenshots-dir]
Use a private X server; no interaction with user's desktop.
"""
from pathlib import Path
import sys, subprocess, tempfile, time, os
from Xlib import display, X, XK, protocol
from Xlib.ext import xtest
from PIL import Image
exe=Path(sys.argv[1]).resolve(); out=Path(sys.argv[2]).resolve() if len(sys.argv)>2 else None
if out: out.mkdir(parents=True,exist_ok=True)
D=display.Display();root=D.screen().root
with tempfile.TemporaryDirectory() as temp:
    proc=subprocess.Popen([str(exe)],cwd=temp)
    try:
        for _ in range(80):
            win=next((w for w in root.query_tree().children if (w.get_wm_name() or '').startswith('Caro 3.0')),None)
            if win:break
            time.sleep(.05)
        assert win,'GUI window not found';time.sleep(.4)
        def click(x,y):
            g=win.get_geometry(); scale=min(g.width/1200,g.height/760);ox=int((g.width-1200*scale)/2);oy=int((g.height-760*scale)/2)
            # Window position in this isolated X server is known to be 20,20.
            p=root.translate_coords(win,0,0); wx=p.x;wy=p.y
            xtest.fake_input(D,X.MotionNotify,x=wx+ox+round(x*scale),y=wy+oy+round(y*scale));xtest.fake_input(D,X.ButtonPress,1);xtest.fake_input(D,X.ButtonRelease,1);D.sync();time.sleep(.18)
        def key(s):
            k=D.keysym_to_keycode(XK.string_to_keysym(s));xtest.fake_input(D,X.KeyPress,k);xtest.fake_input(D,X.KeyRelease,k);D.sync();time.sleep(.14)
        def shot(name):
            if out:
                g=win.get_geometry();i=win.get_image(0,0,g.width,g.height,X.ZPixmap,0xffffffff);Image.frombytes('RGB',(g.width,g.height),i.data,'raw','BGRX').save(out/(name+'.png'))
        def contents(file='match'):
            p=Path(temp)/'saves'/(file+'.caro')
            for _ in range(20):
                if p.exists():return p.read_text()
                time.sleep(.05)
            raise AssertionError(f'No save file {p}')
        def save(overwrite=False):
            click(380,688);click(600,364)
            if overwrite:click(600,324)
        shot('01_menu');click(600,484);click(600,272);shot('02_cosmic_settings');click(600,572);click(600,362);click(294,177);click(807,472);shot('03_setup');click(910,622)
        # 9x9 BO3: three legal moves plus one illegal duplicate.
        click(600,367);click(661,367);click(600,428);click(600,428);shot('04_match');save();s=contents();assert 'DIMENSIONS 9 9' in s and 'MOVE_COUNT 3' in s and 'SERIES 3' in s,s
        # Resize and undo; replay and history views are read-only.
        win.configure(width=900,height=570);D.sync();time.sleep(.35);click(95,688);click(666,688);shot('05_history');click(600,572);click(810,688);click(600,689);shot('06_replay');click(790,688);save(True);s=contents();assert 'MOVE_COUNT 2' in s,s
        # Pause and auto-save, reload via menu list.
        click(235,688);shot('07_pause');click(600,414);s=contents('_autosave');assert 'MOVE_COUNT 2' in s,s
        click(600,424);click(600,270);shot('08_loaded');
        # Confirm resignation (X has the turn), result score is recorded once.
        click(1100,688);click(600,326);shot('09_result');click(900,688);click(600,364);click(600,324);s=contents();assert 'STATUS 2' in s and 'SCORES 0 1 0' in s,s
        # Next round with sides swapped, then agree to draw and return to menu.
        click(350,688);click(953,688);click(600,326);click(1080,688);s=contents('_autosave');assert 'STATUS 3' in s and 'SCORES 1 0 1' in s,s
        click(700,544);assert proc.wait(timeout=5)==0
        print('PASS: actual X11 window; mouse, duplicate rejection, save/overwrite, resize, undo, history/replay screens, pause/autosave, load, resign, swap, draw, menu/exit')
    finally:
        if proc.poll() is None:proc.kill();proc.wait()
