"""Load the installed VST3 modules and check that their factories enumerate classes."""
import ctypes as ct
import sys
from pathlib import Path

platform, suffix, entry, leave = {
    'win32': ('x86_64-win', '.vst3', 'InitDll', 'ExitDll'),
    'darwin': ('MacOS', '', 'bundleEntry', 'bundleExit'),
    'linux': ('x86_64-linux', '.so', 'ModuleEntry', 'ModuleExit'),
}[sys.platform]
for name in ('Foundry', 'FoundryMulti'):
    binary = Path(sys.argv[1]) / (name+'.vst3') / 'Contents' / platform / (name+suffix)
    module = ct.CDLL(str(binary))
    init = getattr(module, entry)
    init.restype = ct.c_bool
    if not (init() if sys.platform == 'win32' else init(None)):
        raise RuntimeError(f'Failed to initialize {binary}')
    module.GetPluginFactory.restype = ct.POINTER(ct.POINTER(ct.c_void_p))
    factory = module.GetPluginFactory()
    # FUnknown.release and IPluginFactory.countClasses in the VST3 ABI.
    call = ct.CFUNCTYPE(ct.c_int32, ct.c_void_p)
    count = call(factory[0][4])(factory)
    call(factory[0][2])(factory)
    getattr(module, leave)()
    if count < 1:
        raise RuntimeError(f'No VST3 classes in {binary}')
    print(binary, count, 'classes')
