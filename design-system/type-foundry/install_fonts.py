#!/usr/bin/env python3
from pathlib import Path
import argparse,os,platform,shutil,subprocess,sys
ROOT=Path(__file__).resolve().parent; SRC=ROOT/'generated'
p=argparse.ArgumentParser(); p.add_argument('--uninstall',action='store_true'); a=p.parse_args(); system=platform.system()
if system=='Windows': dest=Path(os.environ.get('LOCALAPPDATA',Path.home()))/'Microsoft'/'Windows'/'Fonts'/'IVHS Foundry 133'
elif system=='Darwin': dest=Path.home()/'Library'/'Fonts'/'IVHS Foundry 133'
else: dest=Path.home()/'.local'/'share'/'fonts'/'IVHS Foundry 133'
files=list(SRC.glob('*.ttf'))
if a.uninstall:
 if dest.exists(): shutil.rmtree(dest)
 print(f'Removed {dest}'); sys.exit(0)
if len(files)!=133: sys.exit(f'Expected 133 TTF files in {SRC}; found {len(files)}')
dest.mkdir(parents=True,exist_ok=True)
for f in files: shutil.copy2(f,dest/f.name)
if system=='Windows':
 import winreg,ctypes
 keypath=r'Software\\Microsoft\\Windows NT\\CurrentVersion\\Fonts'
 with winreg.CreateKey(winreg.HKEY_CURRENT_USER,keypath) as key:
  for f in files: winreg.SetValueEx(key,f'{f.stem} (TrueType)',0,winreg.REG_SZ,str(dest/f.name))
 for f in files: ctypes.windll.gdi32.AddFontResourceExW(str(dest/f.name),0x10,None)
 ctypes.windll.user32.SendMessageTimeoutW(0xFFFF,0x001D,0,0,0,1000,None)
elif system=='Darwin': subprocess.run(['atsutil','databases','-removeUser'],check=False)
else: subprocess.run(['fc-cache','-f',str(dest)],check=False)
print(f'Installed {len(files)} IVHS Foundry TTF cuts into {dest}; restart applications.')
