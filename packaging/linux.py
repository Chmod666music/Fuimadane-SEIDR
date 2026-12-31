from pathlib import Path
import sys,subprocess,shutil,hashlib,os,zipfile,ctypes,re,json,urllib.request
def sha(f):
    h=hashlib.sha256()
    with f.open('rb') as stream:
        for chunk in iter(lambda:stream.read(1048576),b''):h.update(chunk)
    return h.hexdigest()
def download(repo,asset,folder):
    url='https://api.github.com/repos/AppImage/'+repo+'/releases/tags/continuous'
    with urllib.request.urlopen(url,timeout=35) as conn:release=json.load(conn)
    a=next((x for x in release['assets'] if x['name']==asset),None)
    if not a or not re.fullmatch('sha256:[a-f0-9]{64}',a.get('digest') or ''):stop('Intet verificerbart download til '+asset+'. Tjek GitHub-udgivelsen')
    f=folder/asset
    with urllib.request.urlopen(a['browser_download_url'],timeout=120) as conn,f.open('xb') as stream:shutil.copyfileobj(conn,stream)
    if 'sha256:'+sha(f)!=a['digest']:stop('Forkert checksum '+asset)
    f.chmod(0o755)
    return f
def stop(msg):raise SystemExit(msg)
tools=Path('/tmp')
tool=tools/'appimagetool-x86_64.AppImage'
runtime=tools/'runtime-x86_64'
if sys.argv[1]=='tools':
    download('appimagetool',tool.name,tools)
    download('type2-runtime',runtime.name,tools)
    sys.exit(0)
dest=Path(os.environ.get('SEIDR_OUT','/out'))
out=Path('SEIDR-Linux')
out.mkdir()
shutil.copytree('Notices',out/'Notices')
for doc in ['RELEASE.md','LICENSE','README.md']:shutil.copy2(doc,out)
(out/'CLAP').mkdir()
report=[]
def verify(f):
    listing=subprocess.check_output(['objdump','-T',f],text=True)
    for symbol,maximum in [('GLIBC',(2,38)),('GLIBCXX',(3,4,32))]:
        version=max(tuple(map(int,x.split('.'))) for x in re.findall(symbol+r'_([0-9.]+)',listing))
        if version>maximum:stop(f'{f} {symbol} {version}')
        report.append(f.name+' '+symbol+'_'+'.'.join(map(str,version)))
    if 'not found' in subprocess.check_output(['ldd',f],text=True,stderr=subprocess.STDOUT):stop(str(f))
for target,key,label,cid in [('GranularSynthLab','seidr','SEIDR','ABCDEF019182FAEB46756D6146675379'),('GranularLab','seidr-fx','SEIDR FX','ABCDEF019182FAEB46756D6146734678')]:
    base=Path('build')/(target+'_artefacts')/'Release'
    bundle,=(base/'VST3').glob('*.vst3')
    plugin,=bundle.glob('Contents/x86_64-linux/*.so')
    expected='Fuimadane - '+label
    if bundle.name!=expected+'.vst3' or plugin.name!=expected+'.so':stop('VST3 filename mismatch')
    info=json.loads(re.sub(r',\s*([}\]])',r'\1',(bundle/'Contents/Resources/moduleinfo.json').read_text()))
    audio=[c for c in info['Classes'] if c['Category']=='Audio Module Class']
    if len(audio)!=1 or audio[0]['CID'].upper()!=cid:stop('VST3 ID changed')
    if info['Name']!=expected or audio[0]['Name']!=expected:stop('VST3 display name mismatch')
    report.append(expected+' VST3 name and original CID verified: '+cid)
    clap=base/'CLAP'/(expected+'.clap')
    verify(clap)
    shutil.copy2(clap,out/'CLAP')
    verify(plugin)
    if not ctypes.CDLL(str(plugin.resolve())).GetPluginFactory:stop('VST3 entry')
    if cid not in (bundle/'Contents/Resources/moduleinfo.json').read_text().upper():stop('Plugin ID changed')
    shutil.copytree(bundle,out/'VST3'/bundle.name)
    exe=base/'Standalone'/('Fuimadane - '+label)
    verify(exe)
    app=Path(key+'.AppDir')
    (app/'usr/bin').mkdir(parents=True)
    shutil.copy2(exe,app/'usr/bin'/key)
    shutil.copy2('Source/SeidrIcon.png',app/(key+'.png'))
    (app/'AppRun').write_text('#!/bin/sh\nexec "$(dirname "$0")/usr/bin/'+key+'" "$@"\n')
    (app/'AppRun').chmod(0o755)
    (app/(key+'.desktop')).write_text('[Desktop Entry]\nName=Fuimadane – '+label.replace('SEIDR','SEIÐR')+'\nType=Application\nExec='+key+'\nIcon='+key+'\nCategories=AudioVideo;Audio;\nTerminal=false\n')
    image=out/('Fuimadane-'+label.replace(' ','-')+'-0.1.3-x86_64.AppImage')
    subprocess.run([tool,'--runtime-file',runtime,app,image],check=True,env=dict(os.environ,ARCH='x86_64',APPIMAGE_EXTRACT_AND_RUN='1'))
    image.chmod(0o755)
    check=Path('check-'+key)
    check.mkdir()
    subprocess.run([image.resolve(),'--appimage-extract'],cwd=check,stdout=subprocess.DEVNULL,check=True)
    root=check/'squashfs-root'
    if sha(root/'usr/bin'/key)!=sha(exe):stop('AppImage mismatch')
    if key=='seidr-fx':
        subprocess.run(['xvfb-run','-a','python3','packaging/check_fx.py',str((root/'AppRun').resolve())],
                       env=dict(os.environ, HOME=str(check.resolve()), FUI_FX_LOG=str(dest/'fx-window.log')),check=True,timeout=40)
        report.append('FX window size OK after 8x34 resize request')
    code=subprocess.run(['xvfb-run','-a','timeout','8s',root/'AppRun'],env=dict(os.environ,HOME=str(check.resolve()))).returncode
    if code!=124:stop(f'{key} exited early ({code})')
    report.append(key+' stayed open 8 seconds under Xvfb')
subprocess.run(['xvfb-run','-a','python3','packaging/probe.py',str(out/'CLAP')],check=True,timeout=45)
subprocess.run(['xvfb-run','-a','build/checks/Release/seidr_clap_test',str(out/'CLAP')],check=True,timeout=60)
report.append('CLAP synth and FX descriptors verified')
print(*report,sep='\n')
(dest/'checks.txt').write_text('\n'.join(report)+'\n')
file=dest/'Fuimadane-SEIDR-0.1.3-alpha-Linux-x86_64.zip'
pending=file.with_suffix('.partial')
with zipfile.ZipFile(pending,'w',zipfile.ZIP_DEFLATED) as z:
    for f in out.rglob('*'):
        if f.is_file():z.write(f)
with zipfile.ZipFile(pending) as z:
    if z.testzip():stop('ZIP error')
pending.replace(file)
(dest/'SHA256SUMS').write_text(sha(file)+'  '+file.name+'\n')
