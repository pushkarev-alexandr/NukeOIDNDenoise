import ctypes
import os
from pathlib import Path

import nuke


def _load_oidn_plugin():
    series = f"{nuke.NUKE_VERSION_MAJOR}.{nuke.NUKE_VERSION_MINOR}"
    versions = {"15.1": "2.2.2", "16.0": "2.2.2", "17.0": "2.2.2", "17.1": "2.5.1"}
    if series not in versions:
        return
    root = Path(__file__).resolve().parent
    runtime = root / "runtime" / versions[series]
    # Keep both the DLL directory registration and library handle alive for
    # backend modules loaded later when OIDN first creates a device.
    nuke._oidn_dll_dir = os.add_dll_directory(str(runtime))
    if series in ("15.1", "16.0"):
        # These versions ship classic TBB. Its loader needs the separate oneTBB
        # runtime resident when OIDN dynamically opens its CPU module.
        nuke._oidn_tbb = ctypes.WinDLL(str(runtime / "tbb12.dll"))
    nuke._oidn_library = ctypes.WinDLL(str(runtime / "OpenImageDenoise.dll"))
    nuke.pluginAddPath((root / series).as_posix())


_load_oidn_plugin()
