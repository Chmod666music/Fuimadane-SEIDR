"""Run this source ZIP with python3 on a Linux x86_64 build machine."""
from pathlib import Path
import hashlib,fcntl,shlex
import tempfile, subprocess, sys, shutil, platform, zipfile, os
if sys.platform!='linux' or platform.machine()!='x86_64':sys.exit("Use BUILD.cmake for Windows or macOS.")
with zipfile.ZipFile(sys.argv[0]) as z:
    if z.testzip():sys.exit('ZIP-fejl')
    if '--check' in sys.argv:
        print('ZIP OK. Container candidates:',[t for t in ('podman','docker') if shutil.which(t)])
        sys.exit()
    for engine in ('podman','docker'):
        if shutil.which(engine) and subprocess.run([engine,'info'],stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL).returncode==0:break
    else:sys.exit('Mangler en kørende Podman eller Docker med brugeradgang. Intet installeret.')
    digest=hashlib.sha256(Path(sys.argv[0]).read_bytes()).hexdigest()
    out=Path.home()/('SEIDR-0.1.3-alpha-'+digest[:12])
    out.mkdir(mode=0o700,exist_ok=True)
    guard=(out/'build.lock').open('a')
    try:fcntl.flock(guard,fcntl.LOCK_EX|fcntl.LOCK_NB)
    except BlockingIOError:sys.exit('Bygger allerede i '+str(out))
    src=Path(tempfile.mkdtemp(dir=out,prefix='src-'))
    z.extractall(src)
result=out/'results'
result.mkdir(exist_ok=True)
if (result/'compiled.tar').is_file():print('Genbruger kompilerede filer.',flush=True)
print('Build:',engine,'Mappe:',out,flush=True)
cmd=[engine,'run','--rm','-v',str(src)+':/src:ro','-v',str(result)+':/out','docker.io/library/debian:12-slim','bash','/src/packaging/linux.sh']
with (out/'build.log').open('a') as log:
    proc=subprocess.Popen(cmd,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True,errors='replace')
    for line in proc.stdout:
        print(line,end='',flush=True)
        log.write(line)
    status=proc.wait()
    shutil.rmtree(src)
    if status:sys.exit('Bygning stoppet. Logfil '+str(out/'build.log'))

print('0.1.3 Alpha:',result)
if '--clap' in sys.argv:
    with zipfile.ZipFile(result/'Fuimadane-SEIDR-0.1.3-alpha-Linux-x86_64.zip') as archive:
        target=Path.home()/'.clap'
        target.mkdir(exist_ok=True)
        for label in ('SEIDR','SEIDR FX'):
            name='Fuimadane - '+label+'.clap'
            data=archive.read('SEIDR-Linux/CLAP/'+name)
            if not data.startswith(bytes.fromhex("7f454c46")):sys.exit('Invalid CLAP')
            path=target/name
            if path.exists() or path.is_symlink():
                print('Eksisterende fil bevaret',path)
                continue
            with path.open('xb') as f:f.write(data)
            path.chmod(0o755)
            print('Installeret',path)
