#!/usr/bin/env python3
"""Actual X11 GUI load of an empty timed legacy-v4 match, skip, keyboard, OS close."""
from pathlib import Path
import sys, subprocess, tempfile, time
from Xlib import display, X, XK, protocol
from Xlib.ext import xtest
from PIL import Image
exe=Path(sys.argv[1]).resolve(); out=Path(sys.argv[2]).resolve() if len(sys.argv)>2 else None
if out:out.mkdir(parents=True,exist_ok=True)
d=display.Display();root=d.screen().root
with tempfile.TemporaryDirectory() as td:
    folder=Path(td)/'saves';folder.mkdir()
    (folder/'timed.caro').write_text('CARO_SAVE\nVERSION 4\nDIMENSIONS 7 7\nCURRENT_TURN 1\nMOVE_COUNT 0\nSTATUS 0\nLAST_MOVE -1 -1\nSCORES 0 0 0\nPLAYER1 Player 1\nPLAYER2 Player 2\nBOARD\n'+('. . . . . . .\n'*7)+'MATCH 0 0 0 0 0\nCLOCK 3 1 10000 900 10000 0\nAI 0 1\nSERIES 0\nHISTORY 1 -1 -1 0\n')
    proc=subprocess.Popen([str(exe)],cwd=td)
    try:
        for _ in range(80):
            win=next((w for w in root.query_tree().children if (w.get_wm_name() or '').startswith('Caro 3.0')),None)
            if win:break
            time.sleep(.05)
        assert win;win.set_input_focus(X.RevertToParent,X.CurrentTime);d.sync();time.sleep(.3)
        def click(x,y):
            pos=root.translate_coords(win,0,0);xtest.fake_input(d,X.MotionNotify,x=pos.x+x,y=pos.y+y);xtest.fake_input(d,X.ButtonPress,1);xtest.fake_input(d,X.ButtonRelease,1);d.sync();time.sleep(.18)
        def key(k):
            code=d.keysym_to_keycode(XK.string_to_keysym(k));xtest.fake_input(d,X.KeyPress,code);xtest.fake_input(d,X.KeyRelease,code);d.sync();time.sleep(.15)
        def shot(name):
            if out:
                g=win.get_geometry();im=win.get_image(0,0,g.width,g.height,X.ZPixmap,0xffffffff);Image.frombytes('RGB',(g.width,g.height),im.data,'raw','BGRX').save(out/(name+'.png'))
        click(600,424);click(600,270);time.sleep(1.3);shot('clock_skip')
        key('Right');key('Return');time.sleep(.15)
        atom=d.intern_atom('WM_PROTOCOLS');delete=d.intern_atom('WM_DELETE_WINDOW')
        def close():
            win.send_event(protocol.event.ClientMessage(window=win,client_type=atom,data=(32,[delete,X.CurrentTime,0,0,0])));d.sync();time.sleep(.25)
        close();shot('close_confirmation');click(600,400);close();click(600,326)
        assert proc.wait(timeout=5)==0
        text=(folder/'_autosave.caro').read_text();assert 'MOVE_COUNT 1' in text and 'CURRENT_TURN 1' in text and 'MATCH 0 0 0 1 0' in text and 'STATUS 0' in text,text
        print('PASS: actual X11 GUI v4 timed load, skip, O keyboard move, cancel close, confirm autosave and exit')
    finally:
        if proc.poll() is None:proc.kill();proc.wait()
