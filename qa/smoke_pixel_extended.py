#!/usr/bin/env python3
"""X11 integration QA: keyboard focus, all AI modes, clock pause/reload, themes.
Run in an isolated Xvfb session. No third-party game assets or network required.
"""
from pathlib import Path
import sys, subprocess, tempfile, time
from Xlib import display, X, XK
from Xlib.ext import xtest
from PIL import Image

exe = Path(sys.argv[1]).resolve()
out = Path(sys.argv[2]).resolve() if len(sys.argv) > 2 else None
if out: out.mkdir(parents=True, exist_ok=True)
d = display.Display(); root = d.screen().root
with tempfile.TemporaryDirectory() as td:
    proc = subprocess.Popen([str(exe)], cwd=td)
    try:
        for _ in range(100):
            win = next((w for w in root.query_tree().children if (w.get_wm_name() or '').startswith('Caro 3.0')), None)
            if win: break
            time.sleep(.05)
        assert win, 'Missing game window'
        win.set_input_focus(X.RevertToParent, X.CurrentTime); d.sync(); time.sleep(.3)
        def move(x,y):
            g=win.get_geometry(); scale=min(g.width/1200,g.height/760); ox=int((g.width-1200*scale)/2); oy=int((g.height-760*scale)/2)
            pos=root.translate_coords(win,0,0)
            xtest.fake_input(d,X.MotionNotify,x=pos.x+ox+round(x*scale),y=pos.y+oy+round(y*scale));d.sync();time.sleep(.13)
        def click(x,y):
            move(x,y);xtest.fake_input(d,X.ButtonPress,1);xtest.fake_input(d,X.ButtonRelease,1);d.sync();time.sleep(.18)
        def key(k):
            code=d.keysym_to_keycode(XK.string_to_keysym(k));xtest.fake_input(d,X.KeyPress,code);xtest.fake_input(d,X.KeyRelease,code);d.sync();time.sleep(.15)
        def shot(name):
            g=win.get_geometry();im=win.get_image(0,0,g.width,g.height,X.ZPixmap,0xffffffff)
            pic=Image.frombytes('RGB',(g.width,g.height),im.data,'raw','BGRX')
            if out: pic.save(out/(name+'.png'))
            return pic
        def save_text(name='_autosave'):
            path=Path(td)/'saves'/(name+'.caro')
            assert path.exists(), path
            return path.read_text()
        def field(text,key):
            return next(line.split()[1:] for line in text.splitlines() if line.startswith(key+' '))
        def leave_game():
            click(235,688);click(600,414)
        # Three distinct actual theme renders, including restored cache after setting changes.
        click(600,484);shots=[]
        for i,name in enumerate(['forest','cosmic','sunset']):
            click(600,220+i*55);shots.append(shot('theme_'+name))
        assert len({im.getpixel((60,100)) for im in shots})==3, 'Themes did not change'
        click(600,572)
        # Keyboard-only navigation to setup: Tab first focus is F11, second is new game.
        key('Tab');key('Tab');key('Return');shot('keyboard_setup')
        # Keep original geometry; choose 7x7 + all three AI difficulty levels, human O.
        for level in (1,2,3):
            click(185,177);click(185+level*109,258);click(455,337);click(735,176);click(910,622)
            time.sleep(.65);shot(f'ai_{level}_start')
            # AI opens at board center. Pick upper-left, should remain free for O.
            # Board 7x7: 78px per cell, top-left=(327,95), center of first cell=(366,134).
            move(366,134);shot(f'ai_{level}_hover');click(366,134);time.sleep(.7)
            leave_game();text=save_text();assert field(text,'AI')==[str(level),'2'],text
            assert field(text,'MOVE_COUNT')==['3'],text
            assert field(text,'CURRENT_TURN')==['2'],text
            print(f'PASS: actual GUI AI level {level}, human O, 3 moves, correct next turn')
            if level<3:click(600,362)
        # New local timed game. Set ten-second per-turn timeout with skip.
        click(600,362);click(185,258);click(951,225)
        # 30 -> 60 -> 120 -> 10 seconds
        for _ in range(3):click(845,311)
        click(951,391);click(910,622);time.sleep(.6)
        # Pause and save from pause; test clock does not drain during modal.
        click(235,688);time.sleep(1.4);click(600,354);click(600,364)
        # Saving from pause returns to menu by design.
        text=save_text('match');clock=list(map(int,field(text,'CLOCK')))
        assert clock[:3]==[3,1,10000],text
        assert 7800<clock[3]<=10000,clock
        print('PASS: pause freezes timer; saved X clock',clock[3],'ms')
        # Re-open the named local save after switching from AI O. Regression:
        # checkpoint 01 wrote AI 0 2, which the unchanged v4 reader rejected.
        assert field(text,'AI')==['0','1'],text
        click(600,424);click(600,312);time.sleep(.25);shot('timed_reload')
        leave_game();text=save_text();assert field(text,'AI')==['0','1'] and field(text,'MOVE_COUNT')==['0'],text
        click(700,544);assert proc.wait(timeout=5)==0
        print('PASS: AI O -> local mode -> timed save -> reload -> autosave, with valid AI 0 1')
    finally:
        if proc.poll() is None: proc.kill();proc.wait()
