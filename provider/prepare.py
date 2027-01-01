"""Prepare a field-only build of the pinned MIT licensed game mod."""
from pathlib import Path
import subprocess
root = Path(__file__).resolve().parents[1]
repo = root / 'build/flat-reference'
rev = 'cfd4ae00b140b4892d5d4039313e441e24868509'
out = root / 'build/field'
out.mkdir(exist_ok=True)
def upstream(name):
    return subprocess.check_output(['git','-C',str(repo),'show',rev+':'+name])
for name in ['LICENSE','THIRD_PARTY_LICENSES.txt','gui.h','render_hook.h','overlay.h',
             'winhttp.def','winhttp_proxy.asm']:
    (out/name).write_bytes(upstream(name))
lines=upstream('main.cpp').decode('utf-8-sig').splitlines()
def take(a,b):
    return '\n'.join(lines[a-1:b])+'\n'
assert 'ModWorkerThread' in lines[4033] and 'GetCameraView' in lines[4473]
# Keep the existing upstream frame callback. Do not start its rendering, settings,
# FOV adjustment, post-processing, material, terrain or spawning systems.
s = '#define NOMINMAX\n#define DQM4_HOST_TYPES\n#include <filesystem>\n#include <fstream>\n#include <iomanip>\n#include <sstream>\n'
s += take(1,2685)
def insert_once(text, anchor, replacement):
    assert text.count(anchor) == 1, anchor
    return text.replace(anchor, replacement)
# Share the existing field discovery pass, including actors the monster
# classifier has already ruled out. No extra game hooks or polling thread.
s=insert_once(s,'static bool ScanMonsterSliceSafe(', '#include "scene.inc"\nstatic bool ScanMonsterSliceSafe(')
skip='if (!clsPtr || clsPtr == lastRejectedCls) continue;'
start=s.index('static bool ScanMonsterSliceSafe(')
s=s[:start]+insert_once(s[start:],skip,
    'companion::scene::scan.observe(obj,clsPtr,baseIdx+curI,item.SerialNumber);\n            '+skip)
s=insert_once(s,'    g_CachedFieldMonsters.clear();','    companion::scene::scan.begin();\n    g_CachedFieldMonsters.clear();')
s=insert_once(s,'    // Merge any live UFieldEnemyComponent','    companion::scene::scan.finish();\n    // Merge any live UFieldEnemyComponent')
s=s.replace('struct CachedLibraryStatus {','struct CachedLibraryStatus {\n    bool libraryOK=false;')
s=s.replace('*outOwnedCount = 0;', '*outOwnedCount = -1;')
s=s.replace('if (SafeQueryMonsterLibrary(kindId, &s, &r, &owned)) {',
            'libEntry = {}; libEntry.ownedCount=-1;\n            if ((libEntry.libraryOK=SafeQueryMonsterLibrary(kindId, &s, &r, &owned))) {')
s=s.replace('static void UpdateOverlayFieldAllowedOnGameThread() {',
            '#include "field.inc"\n#include "flat.inc"\n#include "ring_cooldown.hpp"\nstatic void UpdateOverlayFieldAllowedOnGameThread() {')
s += '''    try {
        // Suppress duplicate camera passes only. GetTickCount64 has coarse resolution.
        const auto time=std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::steady_clock::now().time_since_epoch()).count();
        if (uint64_t(time)-companion::lastFrame<1500) return;
'''
s+=take(2701,2707)
s=insert_once(s,'    UpdateOverlayFieldAllowedOnGameThread();',
    '    UpdateOverlayFieldAllowedOnGameThread();\n    companion::ring::sync(companion::fieldActive);')
s+='            companion::lastFrame=time;\n'
s+='            companion::scene::scan.camera=static_cast<const unsigned char*>(camComp);\n'
s+='            companion::flatworld::sync(cam);\n'
s+=take(2708,2710)
s+='    } catch (...) { companion::fieldActive=false; }\n}\n'
s+=take(2777,2803)
s+=take(4034,4034)+'    if(!companion::start())return 0;\n'
s+=take(4049,4429)+'    companion::flatworld::install(addrSetScalar,addrGetScalar,addrUpdateRender);\n'+take(4474,4478)+take(4512,4557)+take(4562,len(lines))
assert s.count('if (InstallDetour(')==1
assert 'StartRenderHook(' not in s and 'SafeWriteFloatAt(desiredView' not in s
(out/'main.cpp').write_text(s,encoding='utf-8')
