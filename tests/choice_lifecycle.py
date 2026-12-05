"""Compile the production adapter against an instrumented native-choice model."""
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

root = Path(__file__).resolve().parents[1]
with TemporaryDirectory() as output:
    directory = Path(output)
    adapter = (root / "src/Plugin.ipp").read_text()
    adapter = adapter.replace('#include "mouse_win32.hpp"', '')
    adapter = adapter.replace('#include "choice_trace.hpp"', 'void TraceChoice(const char*, const Manager*, int = -1) {}')
    adapter = adapter.replace('#include "choice_mouse.hpp"', r'''
class ChoiceMouse {
    bool active=false, ownPress=false, release=false, activation=false;
    std::optional<Point> queued;
public:
    ChoiceMouse(){assert(engineAlive);++liveMouseOwners;}
    ~ChoiceMouse(){assert(engineAlive && !active);--liveMouseOwners;}
    bool selecting=false;
    bool Prepare(bool take){active=true;selecting=take;return true;}
    void DiscardChoices(){queued.reset();}
    bool Selecting()const{return selecting;}
    void Leave(bool=false){active=false;selecting=false;queued.reset();}
    bool TakeFocusLoss(){return std::exchange(activation,false);}
    void SignalActivation(){activation=true;}
    bool BlocksNative()const{return active||ownPress;}
    bool IsActive()const{return active;}
    void AfterNativePoll(){if(release) ownPress=release=false;}
    std::optional<Point> Position()const{return active?std::optional<Point>{{cursor.x,cursor.y}}:std::nullopt;}
    struct Actions {std::optional<Point> click,wheelAt;int wheel;};
    Actions Take(){return {std::exchange(queued,std::nullopt),{},0};}
    void Inject(Point p){queued=p;ownPress=true;release=false;}
    void Release(){release=true;}
};
''')
    (directory / "Plugin.ipp").write_text(adapter)
    exe = directory / "choice-lifecycle"
    subprocess.run(["c++", "-std=c++20", "-Wall", "-Wextra", "-Werror",
                    "-I", str(directory), "-I", str(root / "src"),
                    str(root / "tests/choice_lifecycle.cpp"), "-o", str(exe)], check=True)
    subprocess.run([str(exe)], check=True)
    subprocess.run([str(exe), "--quit-without-ui"], check=True)
    subprocess.run([str(exe), "--quit-bypassed"], check=True)
