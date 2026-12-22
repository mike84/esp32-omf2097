"""Run after preparation from a Visual Studio x64 developer shell."""
import subprocess
from pathlib import Path
x=Path('build/app/main/xmp').resolve()
out=Path('build/omf')
flags=['cl','/nologo','/O2','/DLIBXMP_STATIC','/I'+str(x)]
subprocess.run(flags+['/DLIBXMP_CORE_PLAYER','/DLIBXMP_CORE_DISABLE_IT','/DHAVE_POWF','/I'+str(x/'src'),'/MP','/c',
                *sorted((x/'src').glob('*.c')),*sorted((x/'src/loaders').glob('*.c'))],cwd=out,check=True)
subprocess.run(flags+['/DOMF_HOST','/std:c++17','/EHsc','/I.','../../test.cpp',*sorted(f.name for f in out.glob('*.obj') if f.name!='test.obj'),'/Fecheck.exe'],cwd=out,check=True)
subprocess.run([(out/'check.exe').resolve()],cwd=out,check=True)
