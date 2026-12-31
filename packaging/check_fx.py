"""Measure the standalone FX window inside a private Xvfb display."""
import subprocess as sp, sys, time, os
def geometry(wid):
    out=sp.check_output(['xdotool','getwindowgeometry','--shell',wid],text=True)
    fields=dict(line.split('=',1) for line in out.splitlines() if '=' in line)
    return int(fields['WIDTH']),int(fields['HEIGHT'])
def check():
    proc=sp.Popen([sys.argv[1]])
    try:
        until=time.monotonic()+15
        while time.monotonic()<until:
            if proc.poll() is not None: raise SystemExit('FX exited early')
            ids=sp.run(['xdotool','search','--onlyvisible','--name','SEIDR FX'],capture_output=True,text=True).stdout.split()
            if ids:
                wid=max(ids,key=lambda x:geometry(x)[0])
                w,h=geometry(wid)
                if w>=960 and h>=720:break
            time.sleep(.15)
        else: raise SystemExit('No usable FX window within 15 seconds')
        print('FX initial window',w,h,flush=True)
        time.sleep(1.2)
        sp.run(['xdotool','windowsize',wid,'8','34'],check=True)
        time.sleep(1.5)
        w,h=geometry(wid)
        print('FX after 8x34 resize request',w,h,flush=True)
        if w<960 or h<720: raise SystemExit('FX window did not recover')
        time.sleep(.6)
        w,h=geometry(wid)
        if w<960 or h<720: raise SystemExit('FX window collapsed again')
    finally:
        log=os.environ.get("FUI_FX_LOG")
        if log and os.path.isfile(log):
            with open(log) as f:print("FX trace:",f.read()[-1000:],flush=True)
        if proc.poll() is None:proc.terminate()
        try:proc.wait(3)
        except sp.TimeoutExpired:proc.kill();proc.wait()
check()
