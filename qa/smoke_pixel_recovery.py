#!/usr/bin/env python3
"""Actual X11 GUI: safe replacement, focus pause, v1-v4 loading and settings restart."""
from pathlib import Path
import sys, subprocess, tempfile, time
from Xlib import display, X, XK
from Xlib.ext import xtest
from PIL import Image
exe=Path(sys.argv[1]).resolve(); out=Path(sys.argv[2]).resolve() if len(sys.argv)>2 else None
if out: out.mkdir(parents=True,exist_ok=True)
d=display.Display(); root=d.screen().root
with tempfile.TemporaryDirectory() as td:
    folder=Path(td)/'saves';folder.mkdir()
    base='CARO_SAVE\nVERSION {}\nDIMENSIONS 7 7\nCURRENT_TURN 1\nMOVE_COUNT 0\nSTATUS 0\nLAST_MOVE -1 -1\nSCORES 0 0 0\nPLAYER1 Alice\nPLAYER2 Bob\nBOARD\n'+('. . . . . . .\n'*7)
    for v in range(1,5):
        payload=base.format(v)
        if v>=2:payload+='MATCH 0 0 0 0 0\nCLOCK 0 0 0 0 0 0\n'
        if v>=3:payload+='AI 0 1\n'
        if v>=4:payload+='SERIES 0\nHISTORY 1 -1 -1 0\n'
        (folder/f'legacy{v}.caro').write_text(payload)
    (folder/'broken.caro').write_text('INVALID\n')
    proc=None
    def launch():
        global proc,win
        proc=subprocess.Popen([str(exe)],cwd=td)
        for _ in range(100):
            win=next((w for w in root.query_tree().children if (w.get_wm_name() or '').startswith('Caro 3.0')),None)
            if win:break
            time.sleep(.05)
        assert win;win.set_input_focus(X.RevertToParent,X.CurrentTime);d.sync();time.sleep(.3)
    def click(x,y):
        pos=root.translate_coords(win,0,0);xtest.fake_input(d,X.MotionNotify,x=pos.x+x,y=pos.y+y);xtest.fake_input(d,X.ButtonPress,1);xtest.fake_input(d,X.ButtonRelease,1);d.sync();time.sleep(.15)
    def key(k):
        code=d.keysym_to_keycode(XK.string_to_keysym(k));xtest.fake_input(d,X.KeyPress,code);xtest.fake_input(d,X.KeyRelease,code);d.sync();time.sleep(.12)
    def type_name(name):
        click(530,493)
        for c in name:key(c)
    def shot(name):
        g=win.get_geometry();im=win.get_image(0,0,g.width,g.height,X.ZPixmap,0xffffffff);pic=Image.frombytes('RGB',(g.width,g.height),im.data,'raw','BGRX')
        if out:pic.save(out/(name+'.png'))
        return pic
    def text(name):return (folder/(name+'.caro')).read_text()
    def field(s,k):return next(line.split()[1:] for line in s.splitlines() if line.startswith(k+' '))
    def auto_menu():click(235,688);click(600,414)
    def save(overwrite=False):
        click(380,688);click(600,364)
        if overwrite:click(600,324)
    try:
        launch()
        # v1-v4 all load via real GUI, then save as current v4. No fabricated history.
        for v in range(1,5):
            click(600,424);type_name(f'legacy{v}');click(812,492);time.sleep(.15)
            auto_menu();s=text('_autosave');assert field(s,'VERSION')==['4'] and field(s,'MOVE_COUNT')==['0'] and field(s,'PLAYER1')==['Alice'],s
        print('PASS: v1-v4 actual GUI load, save as v4')
        click(600,484);click(600,328);click(450,433);click(750,433);shot('settings_saved');click(600,572)
        assert (Path(td)/'pixel_settings.dat').read_text().strip()=='CARO_PIXEL_SETTINGS 1 2 1 0'
        click(600,362);click(185,177);click(951,225);click(807,472);click(910,622)
        click(366,134);save();click(444,134)
        # Cancel a valid replacement: the original still has both stones.
        click(525,688);type_name('match');click(812,492);shot('replace_confirm');click(600,394);key('Escape')
        assert not list(folder.glob('recovery_*.caro'))
        # Broken target: fail safely without a recovery side effect.
        click(525,688);type_name('broken');click(812,492);click(600,324);shot('replace_invalid');assert not list(folder.glob('recovery_*.caro'));key('Escape');key('Escape')
        # Valid replacement: previous 2-stone state gets unique backup, target remains 1 stone.
        click(525,688);type_name('match');click(812,492);click(600,324);time.sleep(.25)
        backups=list(folder.glob('recovery_*.caro'));assert len(backups)==1,backups
        assert field(backups[0].read_text(),'MOVE_COUNT')==['2'] and field(text('match'),'MOVE_COUNT')==['1']
        shot('recovered_match');print('PASS: cancel, invalid save and valid replacement with independent recovery')
        # Losing keyboard focus automatically pauses the live timed game.
        other=root.create_window(1400,50,80,60,0,d.screen().root_depth,X.InputOutput,X.CopyFromParent)
        other.map();other.set_input_focus(X.RevertToParent,X.CurrentTime);d.sync();time.sleep(.4)
        paused=shot('focus_paused');time.sleep(1.1);win.set_input_focus(X.RevertToParent,X.CurrentTime);d.sync();time.sleep(.25)
        after=shot('focus_restored');assert paused.getpixel((600,200))==after.getpixel((600,200))
        # Pause button 'save as' works without resuming.
        click(600,354);click(600,364);click(600,324);s=text('match');assert field(s,'MOVE_COUNT')==['1'],s
        clk=list(map(int,field(s,'CLOCK')));assert clk[0]==3 and clk[4]>20000,clk
        other.destroy();d.sync();print('PASS: focus loss opens pause and keeps timer stopped; saved clock',clk)
        click(700,544);assert proc.wait(timeout=5)==0
        launch();click(600,484);shot('settings_restarted');assert (Path(td)/'pixel_settings.dat').read_text().strip()=='CARO_PIXEL_SETTINGS 1 2 1 0';click(600,572);click(600,362);click(185,177);click(910,622);auto_menu();s=text('_autosave');assert field(s,'MATCH')[:2]==['1','0'],s
        click(700,544);assert proc.wait(timeout=5)==0
        print('PASS: settings persisted across actual restart, applied to new match')
    finally:
        if proc and proc.poll() is None:proc.kill();proc.wait()
