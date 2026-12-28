import os,subprocess as sp
from pathlib import Path
w=Path.cwd()
os.environ.update(ZIG_GLOBAL_CACHE_DIR=str(w/'zigcache'),ZIG_LOCAL_CACHE_DIR=str(w/'ziglocal'))
zig=str(w/'compiler/ziglang/zig.exe')
n=Path('store/native')
def run(*a):sp.run(list(map(str,a)),check=True)
import concurrent.futures as cf
b=Path('obj'); b.mkdir(exist_ok=True)
sdk=Path('sdk/opt/ps5-payload-sdk').resolve(); t=sdk/'target'; h=t/'user/homebrew';svc=n/'service'; src=n/'src'
p5=n/'tools/ps5app'
def cc(*args):run(zig,'clang','-target','x86_64-sie-ps5','-fvisibility-nodllstorageclass=default','-isysroot',sdk,'-isystem','compiler/ziglang/lib/include','-isystem',t/'include','-fno-stack-protector','-fno-plt','-femulated-tls','-O2','-I'+str(h/'include'),*args)
dest=Path('PPSA99422')
os.environ['PATH']=str(w/'llvm/bin')+os.pathsep+os.environ['PATH']
def ld(*args):run(zig,'ld.lld','-m','elf_x86_64',*args)
common=['-pie','--eh-frame-hdr','-z','max-page-size=0x4000','-mllvm','-emulated-tls','--hash-style=gnu','-L',t/'lib','-L',h/'lib']
wrap=['--wrap=pthread_rwlock_'+x for x in 'init destroy rdlock wrlock tryrdlock trywrlock unlock'.split()]
libs='-lcurl -lpsl -lssl -lcrypto -lzstd -larchive -llzma -lbz2 -lz'.split()
def objs(names):return [b/(x+'.o') for x in names.split()]
ld(*common,'-T',sdk/'ldscripts/elf_x86_64.x',t/'lib/crt1.o','-lc',*objs('switchd extract cookies rwlock_shim dns_bound dns_wrap sharezip cJSON sqlite3'),'-o',b/'switchd.elf','--wrap=getaddrinfo',*wrap,*libs,'-lpthread','-lm','-lkernel_web','-lSceLibcInternal','-lSceNet')
stubs=[]
for name in ['libSceCommonDialog','libSceWebBrowserDialog']:
 run(zig,'clang','--target=x86_64-unknown-freebsd','-c',n/'tools/stubs'/(name+'.S'),'-o',b/(name+'.o'))
 ld('-shared','-soname',name+'.so',b/(name+'.o'),'-o',b/(name+'.so'))
 stubs.append(b/(name+'.so'))
ld(*common,'-T',p5/'ps5-pie.ld',*['--wrap='+x for x in 'malloc calloc realloc free posix_memalign malloc_usable_size fcntl'.split()],*wrap,'--version-script',p5/'app-symbols.map','-e','_start','-o',b/'pie.elf',*objs('app_crt app_cpp_runtime main ui net json compat compat_svc app_heap browser_dialog audio in_switchd in_extract in_cookies in_rwlock_shim in_dns_bound in_sharezip cJSON sqlite3'),'--start-group',*[h/'lib'/('lib'+x+'.a') for x in 'SDL2_ttf SDL2_image SDL2 freetype png16 jpeg webp webpdemux z bz2 m'.split()],*libs,'-lpthread','--end-group','--as-needed',*stubs,*sorted((t/'lib').glob('*.so')))
tool=w/'native-tool.exe'
run(tool,'link','--in',b/'pie.elf','--out',b/'eboot.elf','--stub',stubs[1],'--stub',stubs[0],'--stub-dir',t/'lib','--module-sdk','0x02000009','--companion-sdk','0x08050001','--file-name','eboot.elf')
run(tool,'self','--sign','--in',b/'eboot.elf','--out',b/'eboot.bin','--magic','0x1D3D154F')
run(tool,'self','--inspect','--file',b/'eboot.bin')

