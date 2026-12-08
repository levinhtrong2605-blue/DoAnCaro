#!/usr/bin/env python3
"""Actual X11 EWMH fullscreen/maximize/restore test. Requires a running WM (Openbox)."""
from pathlib import Path
import sys, subprocess, tempfile, time
from Xlib import display, X, XK, protocol
from Xlib.ext import xtest
from PIL import Image

exe = Path(sys.argv[1]).resolve()
out = Path(sys.argv[2]).resolve() if len(sys.argv)>2 else None
if out: out.mkdir(parents=True, exist_ok=True)
d = display.Display(); root = d.screen().root
atom = d.intern_atom

def wait_for(fn, desc):
    for _ in range(100):
        d.sync()
        result = fn()
        if result: return result
        time.sleep(.05)
    raise AssertionError(desc)

def find_window():
    prop = root.get_full_property(atom('_NET_CLIENT_LIST'), X.AnyPropertyType)
    if prop is not None:
        for wid in prop.value:
            w = d.create_resource_object('window', int(wid))
            if (w.get_wm_name() or '').startswith('Caro 3.0'): return w
    return None

with tempfile.TemporaryDirectory() as td:
    proc = subprocess.Popen([str(exe)], cwd=td)
    try:
        win = wait_for(find_window, 'missing WM-managed window')
        def dims():
            g = win.get_geometry(); return (g.width, g.height)
        def states():
            prop = win.get_full_property(atom('_NET_WM_STATE'), X.AnyPropertyType)
            return set(prop.value) if prop is not None else set()
        def click(x,y):
            w,h=dims(); scale=min(w/1200,h/760); ox=int((w-1200*scale)/2); oy=int((h-760*scale)/2)
            pos=root.translate_coords(win,0,0)
            xtest.fake_input(d,X.MotionNotify,x=pos.x+ox+round(x*scale),y=pos.y+oy+round(y*scale));xtest.fake_input(d,X.ButtonPress,1);xtest.fake_input(d,X.ButtonRelease,1);d.sync();time.sleep(.22)
        def key(s):
            k=d.keysym_to_keycode(XK.string_to_keysym(s));xtest.fake_input(d,X.KeyPress,k);xtest.fake_input(d,X.KeyRelease,k);d.sync();time.sleep(.22)
        def shot(name):
            if out:
                w,h=dims();im=win.get_image(0,0,w,h,X.ZPixmap,0xffffffff);Image.frombytes('RGB',(w,h),im.data,'raw','BGRX').save(out/(name+'.png'))
        def wm_state(action,a,b=0):
            e=protocol.event.ClientMessage(window=win,client_type=atom('_NET_WM_STATE'),data=(32,[action,a,b,1,0]));root.send_event(e,event_mask=X.SubstructureRedirectMask|X.SubstructureNotifyMask);d.sync()
        full=atom('_NET_WM_STATE_FULLSCREEN'); maxv=atom('_NET_WM_STATE_MAXIMIZED_VERT'); maxh=atom('_NET_WM_STATE_MAXIMIZED_HORZ')
        screen=(d.screen().width_in_pixels,d.screen().height_in_pixels)
        win.set_input_focus(X.RevertToParent,X.CurrentTime);d.sync();time.sleep(.5)
        orig=dims();assert orig[0]<screen[0] and orig[1]<screen[1],(orig,screen)
        click(600,362);click(294,177);click(910,622)
        wm_state(1,full);wait_for(lambda: full in states() and dims()==screen,'WM fullscreen did not fill screen');time.sleep(.3)
        key('F11');wait_for(lambda: full not in states() and dims()==orig,'F11 did not exit WM fullscreen');time.sleep(.3)
        click(1090,43) # fullscreen button
        wait_for(lambda: full in states() and dims()==screen,'fullscreen did not fill screen');time.sleep(.3)
        click(600,367);shot('fullscreen_match')
        key('F11');wait_for(lambda: full not in states() and dims()==orig,'F11 did not restore size');time.sleep(.3)
        click(661,367);shot('restored_match')
        wm_state(1,maxv,maxh);wait_for(lambda: {maxv,maxh}<=states() and dims()[0]>orig[0],'maximize failed');time.sleep(.3)
        click(600,428);shot('maximized_match')
        wm_state(0,maxv,maxh);wait_for(lambda: not ({maxv,maxh}&states()) and dims()==orig,'unmaximize failed');time.sleep(.3)
        click(380,688);click(600,364)
        save=Path(td)/'saves'/'match.caro';wait_for(save.exists,'missing saved match')
        text=save.read_text();assert 'MOVE_COUNT 3' in text and 'DIMENSIONS 9 9' in text,text
        assert '. . . . X O . . .' in text and '. . . . X . . . .' in text,text
        click(235,688);click(600,414);click(700,544);assert proc.wait(timeout=5)==0
        print(f'PASS: actual Openbox fullscreen {screen}, restore {orig}, maximize/unmaximize, WM-initiated fullscreen then F11 restore, mouse coordinates correct after all transitions; saved three expected stones.')
    finally:
        if proc.poll() is None:proc.kill();proc.wait()
