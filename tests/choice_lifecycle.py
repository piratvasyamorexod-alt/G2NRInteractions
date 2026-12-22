"""Compile the production adapter against instrumented engine and Win32 boundaries."""
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory

root = Path(__file__).resolve().parents[1]
with TemporaryDirectory() as output:
    directory = Path(output)
    adapter = (root / "src/Plugin.ipp").read_text()
    adapter = adapter.replace('#include "mouse_win32.hpp"', '#include "mock_mouse_win32.hpp"')
    adapter = adapter.replace('#include "choice_mouse.hpp"', '#include "mock_choice_mouse.hpp"')
    adapter = adapter.replace('#include "mouse_direct_input.hpp"', '')
    mouse = (root / "src/choice_mouse.hpp").read_text()
    mouse = mouse.replace("G2NRMouse::ReleaseGothicMouse()", "(mock::ReleaseDirectInput(), true)")
    mouse = mouse.replace("reinterpret_cast<int(__cdecl*)()>(0x004D3D30)();", "std::abort();")
    (directory / "mock_choice_mouse.hpp").write_text(mouse)
    adapter = adapter.replace('#include "choice_trace.hpp"', 'void TraceChoice(const char*, const Manager*, int = -1) {}\n'
                              'void TraceRecipe(const char*, const Manager*, int, int, int, int, int, int, int, int, int, int, unsigned long) {}\n'
                              'void TraceRecipeFingerprint(const char*, const char*, int, std::uint32_t, std::uint32_t, unsigned, unsigned long) {}')
    win32 = (root / "src/mouse_win32.hpp").read_text()
    win32 = win32.replace('#include <Windows.h>', '').replace('#include <commctrl.h>', '')
    win32 = win32.replace('#pragma comment(lib, "comctl32.lib")', '')
    # Keep the actual pointer implementation and ChoiceMouse lifecycle. Supply
    # mouse messages at the event queue boundary, in place of Windows callbacks.
    first = win32.index("class MouseEvents")
    last = win32.index("class InventoryPointer", first)
    event_stub = r'''
class MouseEvents {
    bool (*filter)(UINT, POINT) = nullptr;
    bool activation = false;
    std::optional<POINT> queued;
public:
    static inline MouseEvents* active = nullptr;
    struct State { std::optional<POINT> leftClick, wheelPosition; int wheel = 0; };
    MouseEvents(){assert(mock::engineAlive);++mock::liveMouseOwners;}
    ~MouseEvents(){assert(mock::engineAlive && active!=this);--mock::liveMouseOwners;}
    void Filter(bool (*callback)(UINT, POINT)){filter=callback;}
    bool Restart(HWND){active=this;return true;}
    void Stop(){if(active==this)active=nullptr;Discard();}
    void Discard(){queued.reset();}
    bool TakeFocusLoss(){return std::exchange(activation,false);}
    void SignalActivation(){activation=true;}
    void Inject(POINT point){queued=point;assert(filter(WM_LBUTTONDOWN,point));}
    void InjectRight(POINT point,UINT message=WM_RBUTTONDOWN,bool swallowed=true){assert(filter(message,point)==swallowed);}
    void ReleaseRight(bool swallowed=true){assert(filter(WM_RBUTTONUP,mock::cursor)==swallowed);}
    void Release(){assert(filter(WM_LBUTTONUP,mock::cursor));}
    State Take(){return {std::exchange(queued,std::nullopt),{},0};}
};

'''
    win32 = win32[:first] + event_stub + win32[last:]
    (directory / "mock_mouse_win32.hpp").write_text(win32)
    (directory / "Plugin.ipp").write_text(adapter)
    exe = directory / "choice-lifecycle"
    subprocess.run(["c++", "-std=c++20", "-Wall", "-Wextra", "-Werror",
                    "-I", str(directory), "-I", str(root / "src"),
                    str(root / "tests/choice_lifecycle.cpp"), "-o", str(exe)], check=True)
    subprocess.run([str(exe)], check=True)
    subprocess.run([str(exe), "--quit-without-ui"], check=True)
    subprocess.run([str(exe), "--quit-bypassed"], check=True)

subprocess.run([sys.executable, str(root / "tests/font_assets.py")], check=True)
