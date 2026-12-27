from pathlib import Path
import subprocess, concurrent.futures
b=Path("G:/Codex/Builds/PidgePublic/dsitls")
b.mkdir(exist_ok=True)
sdk=Path("G:/Codex/Cache/PocketV3/mbedtls-3.6.8")
cc="C:/devkitPro/devkitARM/bin/arm-none-eabi-"
flags=["-march=armv5te","-mtune=arm946e-s","-mthumb","-Os","-ffunction-sections","-fdata-sections","-DARM9","-DMBEDTLS_PLATFORM_MS_TIME_ALT","-I.","-I"+str(sdk/"include"),'-DMBEDTLS_USER_CONFIG_FILE="tls_config.h"']
def compile(p):
 obj=b/(p.stem+".o")
 if not obj.exists():subprocess.run([cc+"gcc",*flags,"-c",str(p),"-o",str(obj)],check=True)
with concurrent.futures.ThreadPoolExecutor(6) as pool:list(pool.map(compile,(sdk/"library").glob("*.c")))
subprocess.run([cc+"ar","rcs",str(b/"libtls.a"),*map(str,b.glob("*.o"))],check=True)

