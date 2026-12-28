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
ccwin='llvm/bin/clang.exe'
files=['zlib/'+f+'.c' for f in 'adler32 compress crc32 deflate infback inffast inflate inftrees trees uncompr zutil'.split()]
run(ccwin,'-c','-O2','-Izlib',*files)
run('llvm/bin/clang++.exe','-std=c++20','-O1','-Izlib',*[p5/f for f in ['native_app_builder.cpp','self_container.cpp','elf_object.cpp','sce_module_writer.cpp']],*[Path(f).stem+'.o' for f in files],'-o','native-tool.exe')
