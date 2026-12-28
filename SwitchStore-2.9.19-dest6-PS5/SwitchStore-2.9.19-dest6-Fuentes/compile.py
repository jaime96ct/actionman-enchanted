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
def build(item):
 p,label,opts=item
 o=b/(label+'.o')
 if o.exists() and o.stat().st_mtime>p.stat().st_mtime:return
 print(p,label,flush=True)
 cc(*opts,'-c',p,'-o',o)
items=[]
for name in 'main ui net json compat compat_svc app_heap browser_dialog audio'.split():
 items.append((src/(name+'.c'),name,['-std=c11','-ffunction-sections','-fdata-sections','-I'+str(src),'-I'+str(h/'include/SDL2')]))
for name in ['app_crt','app_cpp_runtime']:
 items.append((p5/(name+'.cpp'),name,['-std=c++20','-fno-exceptions','-fno-rtti','-ffunction-sections','-fdata-sections','-I',t/'include/c++/v1']))
for name in 'switchd extract cookies rwlock_shim dns_bound dns_wrap sharezip vendor/cjson/cJSON vendor/sqlite/sqlite3'.split():
 flags=['-std=c11','-D_GNU_SOURCE','-D_FILE_OFFSET_BITS=64','-I'+str(svc),'-I'+str(svc/'vendor/cjson'),'-I'+str(svc/'vendor/sqlite')]
 if 'sqlite3' in name:flags+='-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_OMIT_SHARED_CACHE -DSQLITE_THREADSAFE=1 -DSQLITE_TEMP_STORE=3 -DSQLITE_DEFAULT_MEMSTATUS=0'.split()
 for prefix in ([''] if 'vendor' in name else ['','in_']):
    items.append((svc/(name+'.c'),prefix+name.split('/')[-1],flags+(['-DSWITCHD_INPROC'] if prefix else [])))
with cf.ThreadPoolExecutor(4) as pool:list(pool.map(build,items))

