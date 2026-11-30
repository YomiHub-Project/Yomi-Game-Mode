#!/usr/bin/env python3
# check_imports.py — Windows 7 compatibility audit for Yomi-Game Mod Launcher x86/x64 builds (0.0.8, Claude).
# Pure-Python PE reader (no pefile dependency). Fails when an exe:
#   * has a subsystem version newer than 6.1 (Windows 7),
#   * imports a DLL that does not exist on a clean Windows 7 SP1 (api-ms-win-*, ucrtbase, vcruntime140, shcore, ...),
#   * statically imports a function that first shipped in Windows 8 or later (must be loaded with GetProcAddress instead).
# ARM64 builds are Windows 10+ only and are checked for "no CRT DLLs" (static /MT) only.
# Usage: python3 tools_src/check_imports.py <exe> [<exe> ...]   -> exit code = number of failing files
import struct, sys

BAD_DLLS = ('api-ms-win-', 'ext-ms-', 'ucrtbase', 'vcruntime140', 'msvcp140', 'shcore', 'combase', 'd3d12', 'dxgi1_', 'windows.')
WIN8_PLUS = {
    'GetSystemTimePreciseAsFileTime', 'CreateFile2', 'GetOverlappedResultEx', 'SetThreadDescription', 'GetThreadDescription',
    'GetDpiForWindow', 'GetDpiForSystem', 'GetDpiForMonitor', 'SetProcessDpiAwareness', 'SetProcessDpiAwarenessContext',
    'SetThreadDpiAwarenessContext', 'EnableNonClientDpiScaling', 'AdjustWindowRectExForDpi', 'GetSystemMetricsForDpi',
    'SystemParametersInfoForDpi', 'IsWow64Process2', 'GetCurrentPackageFullName', 'GetCurrentPackageFamilyName',
    'GetPackageFamilyName', 'GetCurrentPackageId', 'WaitOnAddress', 'WakeByAddressSingle', 'WakeByAddressAll',
    'DiscardVirtualMemory', 'PrefetchVirtualMemory', 'OfferVirtualMemory', 'ReclaimVirtualMemory', 'SetDefaultDllDirectories',
    'AddDllDirectory', 'RemoveDllDirectory',   # KB2533623 on Win7 — must be dynamic
    'PathCchCombine', 'PathCchCombineEx', 'PathCchAppend', 'PathCchCanonicalize', 'PathAllocCombine',
    'RoInitialize', 'RoUninitialize', 'WindowsCreateString', 'GetProcessMitigationPolicy', 'SetProcessMitigationPolicy',
    'CreateMemoryResourceNotification2', 'GetFirmwareType', 'GetSystemFirmwareTable2', 'QueryUnbiasedInterruptTimePrecise',
    'MapViewOfFileFromApp', 'VirtualAllocFromApp', 'CopyFile2', 'GetPointerType', 'EnableMouseInPointer',
    'RegisterTouchHitTestingWindow', 'InitializeSynchronizationBarrier', 'EnterSynchronizationBarrier',
    'SetCoalescableTimer', 'GetAwarenessFromDpiAwarenessContext', 'AreDpiAwarenessContextsEqual', 'DwmSetIconicThumbnail2',
}


def rva_to_off(secs, rva):
    for va, vsz, raw, rsz in secs:
        if va <= rva < va + max(vsz, rsz):
            return rva - va + raw
    return None


def cstr(d, off):
    e = d.index(b'\0', off)
    return d[off:e].decode('latin-1')


def analyse(path):
    d = open(path, 'rb').read()
    pe = struct.unpack_from('<I', d, 0x3C)[0]
    assert d[pe:pe + 4] == b'PE\0\0', 'not a PE file'
    machine, nsec, _, _, _, optsz, _ = struct.unpack_from('<HHIIIHH', d, pe + 4)
    opt = pe + 24
    magic = struct.unpack_from('<H', d, opt)[0]
    pe32p = magic == 0x20B
    subsys_major, subsys_minor = struct.unpack_from('<HH', d, opt + 48)
    nrva_off = opt + (108 if pe32p else 92)
    imp_rva = struct.unpack_from('<I', d, nrva_off + 4 + 8)[0]
    secs = []
    so = opt + optsz
    for i in range(nsec):
        vsz, va, rsz, raw = struct.unpack_from('<IIII', d, so + i * 40 + 8)
        secs.append((va, vsz, raw, rsz))
    imports = {}
    off = rva_to_off(secs, imp_rva) if imp_rva else None
    while off is not None:
        oft, _, _, name_rva, ft = struct.unpack_from('<IIIII', d, off)
        if name_rva == 0: break
        dll = cstr(d, rva_to_off(secs, name_rva))
        fns = []
        t = rva_to_off(secs, oft or ft)
        step, flag = (8, 1 << 63) if pe32p else (4, 1 << 31)
        while t is not None:
            v = struct.unpack_from('<Q' if pe32p else '<I', d, t)[0]
            if v == 0: break
            if v & flag: fns.append('#%d' % (v & 0xFFFF))
            else: fns.append(cstr(d, rva_to_off(secs, v & 0x7FFFFFFF) + 2))
            t += step
        imports[dll] = fns
        off += 20
    arch = {0x14C: 'x86', 0x8664: 'x64', 0xAA64: 'arm64'}.get(machine, hex(machine))
    return arch, (subsys_major, subsys_minor), imports


def main(paths):
    bad_files = 0
    for p in paths:
        arch, ss, imp = analyse(p)
        probs = []
        if arch != 'arm64' and ss > (6, 1): probs.append('subsystem %d.%d > 6.1' % ss)
        for dll, fns in imp.items():
            if dll.lower().startswith(BAD_DLLS): probs.append('DLL ' + dll)
            if arch != 'arm64':
                for f in fns:
                    if f in WIN8_PLUS: probs.append('%s!%s (Win8+)' % (dll, f))
        print('%-55s %-6s subsystem %d.%d  %d DLLs  %d functions  %s' % (p.split('/')[-1], arch, ss[0], ss[1], len(imp),
              sum(len(v) for v in imp.values()), 'OK' if not probs else 'FAIL'))
        print('    DLLs: ' + ', '.join(sorted(imp)))
        for x in probs: print('    !! ' + x)
        bad_files += bool(probs)
    return bad_files


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
