#!/usr/bin/env python3
"""Actual X11 GUI two five-in-row wins, BO3 clinch, new series reset."""
from pathlib import Path
import sys, subprocess, tempfile, time
from Xlib import display, X
from Xlib.ext import xtest
from PIL import Image
exe=Path(sys.argv[1]).resolve(); out=Path(sys.argv[2]).resolve() if len(sys.argv)>2 else None
if out:out.mkdir(parents=True,exist_ok=True)
d=display.Display();root=d.screen().root
with tempfile.TemporaryDirectory() as td:
    proc=subprocess.Popen([str(exe)],cwd=td)
    try:
        for _ in range(100):
            win=next((w for w in root.query_tree().children if (w.get_wm_name() or '').startswith('Caro 3.0')),None)
            if win:break
            time.sleep(.05)
        assert win;win.set_input_focus(X.RevertToParent,X.CurrentTime);d.sync();time.sleep(.3)
        def click(x,y):
            pos=root.translate_coords(win,0,0);xtest.fake_input(d,X.MotionNotify,x=pos.x+x,y=pos.y+y);xtest.fake_input(d,X.ButtonPress,1);xtest.fake_input(d,X.ButtonRelease,1);d.sync();time.sleep(.17)
        def shot(name):
            if out:
                g=win.get_geometry();im=win.get_image(0,0,g.width,g.height,X.ZPixmap,0xffffffff);Image.frombytes('RGB',(g.width,g.height),im.data,'raw','BGRX').save(out/(name+'.png'))
        def save(overwrite=False):
            click(900,688);click(600,364)
            if overwrite:click(600,324)
            return (Path(td)/'saves/match.caro').read_text()
        click(600,362);click(185,177);click(807,472);click(910,622)
        for round_no in (1,2):
            for c in range(4):click(366+c*78,134);click(366+c*78,212)
            click(366+4*78,134);shot(f'round_{round_no}_win');s=save(round_no==2)
            assert 'STATUS 1' in s and 'MATCH 0 1 1 0 0' in s and f'SCORES {round_no} 0 0' in s and 'MOVE_COUNT 9' in s,s
            click(130,688)
        click(235,688);click(600,414);s=(Path(td)/'saves/_autosave.caro').read_text();assert 'SCORES 0 0 0' in s and 'MOVE_COUNT 0' in s and 'SERIES 3' in s,s
        click(700,544);assert proc.wait(timeout=5)==0
        print('PASS: actual GUI five-in-row twice, BO3 2-0 clinch, new series score reset')
    finally:
        if proc.poll() is None:proc.kill();proc.wait()
