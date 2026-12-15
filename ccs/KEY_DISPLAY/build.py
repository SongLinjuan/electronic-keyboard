"""Build with TI C2000 16.9.6, using only bundled headers/drivers.
Run: python build.py. Optional: python build.py --diagnostic 1 --sine-only
"""
from pathlib import Path
import subprocess,sys,argparse
root=Path(__file__).resolve().parent
parser=argparse.ArgumentParser();parser.add_argument('--diagnostic',type=int,choices=[0,1,2],default=0)
parser.add_argument('--sine-only',action='store_true');args=parser.parse_args()
compiler=Path('C:/ti/ccsv7/tools/compiler/ti-cgt-c2000_16.9.6.LTS')
cl=compiler/'bin/cl2000.exe'
if not cl.exists():raise SystemExit('Edit compiler path in build.py to match your TI C2000 installation.')
build=root/'build';build.mkdir(exist_ok=True)
includes=['.','vendor/DSP2833x_common/include','vendor/DSP2833x_headers/include',str(compiler/'include')]
common=root/'vendor/DSP2833x_common/source'
sources=['KEY_DIAPLAY.C','piano_audio.c','LCD1602.c','AIC23.c','music_player.c','audio_effects.c','app_controls.c']
sources += ['vendor/DSP2833x_common/source/'+n for n in [
    'DSP2833x_SysCtrl.c','DSP2833x_Gpio.c','DSP2833x_PieCtrl.c',
    'DSP2833x_PieVect.c','DSP2833x_DefaultIsr.c','DSP2833x_CpuTimers.c',
    'DSP2833x_I2C.c','DSP2833x_usDelay.asm','DSP2833x_CodeStartBranch.asm','DSP2833x_ADC_cal.asm']]
sources += ['vendor/DSP2833x_headers/source/DSP2833x_GlobalVariableDefs.c']
log=[];objects=[]
def run(command):
    p=subprocess.run(command,cwd=root,stdout=subprocess.PIPE,stderr=subprocess.STDOUT)
    output=p.stdout.decode('utf-8',errors='replace');log.append(output);print(output,end='')
    (build/'build.log').write_text('\n'.join(log),encoding='utf-8')
    if p.returncode:raise SystemExit(p.returncode)
for source in sources:
    obj='build/'+Path(source).stem+'.obj';objects.append(obj)
    cmd=[str(cl),'-v28','-ml','-mt','--float_support=fpu32','-O2','-g',
         '--display_error_number','--diag_wrap=off','--obj_directory=build',
         '--define=AUDIO_DIAGNOSTIC='+str(args.diagnostic),
         '--define=PIANO_USE_HARMONICS='+('0' if args.sine_only else '1')]
    cmd += ['--include_path='+i for i in includes]
    if Path(source).suffix.lower()=='.c':cmd+=['--c99','--c_file='+source]
    else:cmd+=[source]
    run(cmd)
run([str(cl),'-v28','-ml','-mt','--float_support=fpu32','-z','--rom_model',
    '--stack_size=0x300','--heap_size=0','--warn_sections',
    '--search_path='+str(compiler/'lib'),'--output_file=build/KEY_DISPLAY_low_noise.out',
    '--map_file=build/KEY_DISPLAY_low_noise.map']+objects+[
    '28335_RAM_lnk.cmd','DSP2833x_Headers_nonBIOS.cmd','--library=libc.a'])
print('PASS: TI compile and link. Hardware timing/audio quality still require board tests.')
