#include <array>
#include <cassert>
#include <cstring>
#include <map>
#include <string>
#include <vector>
#include <cstdint>
#define __fastcall
#define CALLBACK
#define __cdecl
#define SIGNATURE_OF(...) nullptr
#define GOTHIC_NAMESPACE mock
#define G2NRI_LIFECYCLE_TEST
namespace Union {
enum class HookType {Hook_Detours};
template<class T> struct Hook {
    T ptr{};
    template<class... A> decltype(auto) operator()(A... args) {return ptr(args...);}
};
template<class T> auto CreateHook(void*, T, HookType) {return Hook<T>{};}
}
namespace mock {
constexpr int FALSE=0,TRUE=1,GA_ROOT=1,VK_LBUTTON=2,VK_RBUTTON=3,CURSOR_SHOWING=1;
constexpr int KEY_ESCAPE=1,KEY_RETURN=28,KEY_NUMPADENTER=156,KEY_UP=200,KEY_DOWN=208,KEY_LEFT=203,KEY_RIGHT=205,
    MOUSE_BUTTONLEFT=524,MOUSE_BUTTONRIGHT=525,MOUSE_WHEELUP=522,MOUSE_WHEELDOWN=523;
constexpr int zPAR_TYPE_INT=2,zPAR_TYPE_STRING=3,zPAR_TYPE_FUNC=5,zPAR_TYPE_INSTANCE=7,zPAR_FLAG_CONST=1,zPAR_FLAG_CLASSVAR=4;
constexpr int zRND_ALPHA_FUNC_BLEND=1,zRND_ALPHA_SOURCE_MATERIAL=2;
using HWND=void*;
using HCURSOR=void*;
using HMODULE=void*;
using LPCWSTR=const wchar_t*;
using LRESULT=long;
using UINT=unsigned;
using WPARAM=std::uintptr_t;
using LPARAM=std::intptr_t;
using UINT_PTR=std::uintptr_t;
using DWORD_PTR=std::uintptr_t;
using Subclass=LRESULT(*)(HWND,UINT,WPARAM,LPARAM,UINT_PTR,DWORD_PTR);
constexpr UINT WM_ACTIVATEAPP=11, WM_NCDESTROY=1, WM_SETCURSOR=2, WM_MOUSEMOVE=3, WM_LBUTTONDOWN=4,
    WM_LBUTTONDBLCLK=5, WM_LBUTTONUP=6, WM_MOUSEWHEEL=7, WM_RBUTTONDOWN=8,
    WM_RBUTTONUP=9, WM_RBUTTONDBLCLK=10, HTCLIENT=1;
constexpr int GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS=1, GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT=2;
constexpr int zINPUT_MOUSE=2;
using zBOOL=int;
struct POINT{int x,y;};
struct RECT{int left,top,right,bottom;};
struct CURSORINFO{unsigned cbSize,flags;void* hCursor;};
struct zCCSCamera { static inline int playing = 0; };
bool focus=true, down=false, rightDown=false, deviceRightDown=false;
bool recipeTestVmIdle=true;
std::uint64_t now=0;
std::uint64_t GetTickCount64(){return now;}
int nativeHandlers=0;
POINT cursor{};
RECT clipping{-400,-400,3000,2000};
int nativeCursorCount=-1, cursorWarps=0, deviceChanges=0, deviceReleases=0;
bool useSystemCursor=false;
struct zCInput {
    bool enabled=true;
    int GetMouseButtonPressedRight(){return deviceRightDown;}
    int GetDeviceEnabled(int device){assert(device==zINPUT_MOUSE);return enabled;}
    void SetDeviceEnabled(int device,int on){assert(device==zINPUT_MOUSE);enabled=on!=0;++deviceChanges;}
};
struct zCInput_Win32 : zCInput { unsigned short GetKey(int,int){return 0;} } input;
zCInput* zinput=&input;
void ReleaseDirectInput(){assert(!input.enabled);++deviceReleases;}

bool ClientToScreen(HWND,POINT*){return true;}
bool GetClipCursor(RECT* r){*r=clipping;return true;}
bool ClipCursor(const RECT* r){clipping=*r;return true;}
HCURSOR SetCursor(HCURSOR cursor){return cursor;}
int ShowCursor(int show){return nativeCursorCount += show ? 1 : -1;}
bool SetCursorPos(int x,int y){cursor={x,y};++cursorWarps;return true;}
bool GetModuleHandleExW(int,LPCWSTR,HMODULE*){return false;}
LPCWSTR MAKEINTRESOURCEW(int){return nullptr;}
HCURSOR LoadCursorW(HMODULE,LPCWSTR){return reinterpret_cast<HCURSOR>(3);}
unsigned GetWindowThreadProcessId(HWND,void*){return 1;}
unsigned GetCurrentThreadId(){return 1;}
bool SetWindowSubclass(HWND,Subclass,UINT_PTR,DWORD_PTR){return true;}
bool RemoveWindowSubclass(HWND,Subclass,UINT_PTR){return true;}
LRESULT DefSubclassProc(HWND,UINT,WPARAM,LPARAM){return 0;}
unsigned LOWORD(LPARAM value){return static_cast<unsigned>(value)&0xffff;}
unsigned HIWORD(LPARAM value){return static_cast<unsigned>(value >> 16)&0xffff;}
HWND hWndApp=reinterpret_cast<HWND>(1);
HWND GetForegroundWindow(){return focus?hWndApp:nullptr;}
HWND GetAncestor(HWND wnd,int){return wnd;}
bool GetCursorPos(POINT* p){*p=cursor;return true;}
bool ScreenToClient(HWND,POINT*){return true;}
bool GetClientRect(HWND,RECT* p){*p={0,0,1920,1080};return true;}
bool PtInRect(const RECT* r,POINT p){return p.x>=0&&p.x<r->right&&p.y>=0&&p.y<r->bottom;}
int MulDiv(int a,int b,int c){return a*b/c;}
int GetAsyncKeyState(int key){return (key==VK_RBUTTON ? rightDown : down) ? 0x8000 : 0;}
bool GetCursorInfo(CURSORINFO* info){
    info->flags=useSystemCursor && nativeCursorCount>=0 ? CURSOR_SHOWING : 0;
    info->hCursor=info->flags ? reinterpret_cast<void*>(3) : nullptr;
    return true;
}
unsigned codePage=1251;
unsigned GetACP(){return codePage;}
int WideCharToMultiByte(int,int,const wchar_t*,int,char* output,int size,void*,void*){
    std::strncpy(output,"Mine all",size);return 9;
}
struct zSTRING {
    std::string text;
    zSTRING()=default;
    explicit zSTRING(const char* x):text(x){}
    const char* ToChar()const{return text.c_str();}
    int Length()const{return static_cast<int>(text.size());}
};
struct zCOLOR {unsigned long dword;};
struct zCFont{
    int height=17;
    std::array<int, 256> widths{};
    int GetFontX(const zSTRING& value){return value.Length()*(height==17 ? 9 : height / 2);}
    int GetFontY(){return height;}
    int GetWidth(char code){return widths[static_cast<unsigned char>(code)];}
    void* GetFontTexture(){return this;}
} font;
struct FontManager{
    std::array<zCFont,6> assets{{{20},{24},{28},{34},{41},{47}}};
    int Load(const zSTRING& name) {
        for (unsigned i=0;i<assets.size();++i)
            if (name.text=="G2NRI_DIALOG"+std::to_string(assets[i].height)+".TGA") return i;
        return -1;
    }
    int GetNumber(){return static_cast<int>(assets.size());}
    zCFont* GetFont(int i){return &assets.at(i);}
} fontManager;
FontManager* zfontman=&fontManager;
struct Options {
    bool largeDialogueText = true;
    int ReadBool(const zSTRING& section, const char* key, int fallback) {
        assert(section.text == "G2NRInteractions" && std::string_view(key) == "LargeDialogueText" && fallback == 1);
        return largeDialogueText;
    }
} optionsStore;
Options* zoptions=&optionsStore;
bool engineAlive=true;
int viewCreations=0, liveViews=0, liveMouseOwners=0;
std::vector<std::array<int,4>> drawnBoxes;
std::vector<std::string> drawnLabels;
int nativeSpeechDraws = 0;
void* nativeSpeechTexture = nullptr;
void* lastNativeViewTexture = nullptr;
void* speechSkinLoaded = nullptr;
int nativeSpeechEffect = 0;
int nativeSpeechMessages = 0;
zCFont* nativeSpeechFont = nullptr;
unsigned long nativeSpeechInk = 0;
float nativeSpeechDuration = 0;
std::string nativeSpeechText, nativeSpeaker;
zCFont* nativeSpeakerFont = nullptr;
zCFont* lastChoiceDrawFont = nullptr;
struct zCView{
    zCView* owner{};
    void* backTex{};
    int speechEffect{};
    zCFont* font=&mock::font;
    zCOLOR fontColor{};
    zCOLOR color{};
    int alphafunc{}, alpha=255;
    int pposx{},pposy{},psizex{1920},psizey{1080};
    int vposx{},vposy{},vsizex{8192},vsizey{8192};
    int px1=50,py1=50,px2=8142,py2=8142;
    struct List {
        List* next{};
        List* GetNextInList(){return next;}
        struct Line {int posy;} *line{};
        Line* GetData(){return line;}
    } textLines;
    bool pluginView=false;
    zCView()=default;
    zCView(int,int,int,int):pluginView(true){assert(engineAlive);++viewCreations;++liveViews;}
    ~zCView(){if(pluginView){assert(engineAlive);--liveViews;}}
    void InsertBack(const zSTRING& name){backTex=this;if(name.text=="G2NRI_SPEECH.TGA")speechSkinLoaded=backTex;}
    void SetAlphaBlendFunc(int){}
    void SetTransparency(int){}
    void SetColor(zCOLOR){}
    void Blit(){drawnBoxes.push_back({pposx,pposy,psizex,psizey});}
    void CreateText(int,int,const zSTRING& label,float,zCOLOR&,int,int){drawnLabels.push_back(label.text);}
    void SetFont(zCFont* newFont){font=newFont;lastChoiceDrawFont=newFont;}
    void PrintMessageCXY(const zSTRING&,const zSTRING&,float,zCOLOR&){}
    void SetSize(int w,int h) { vsizex=w; vsizey=h; psizex=w*owner->psizex/8192; psizey=h*owner->psizey/8192; }
    void SetPos(int x,int y) { vposx=x; vposy=y; pposx=x*owner->psizex/8192; pposy=y*owner->psizey/8192; }
    void ClrPrintwin(){}
    void DrawItems(){}
    int anx(int value){return pluginView ? value : 8192*value/psizex;}
    int any(int value){return pluginView ? value : 8192*value/psizey;}
    int nay(int value){return value;}
} screenStorage;
zCView* screen=&screenStorage;
struct Renderer{int GetAlphaBlendSource(){return 0;} void SetAlphaBlendSource(int){} } renderer;
Renderer* zrenderer=&renderer;
struct zCViewDraw {};
struct zCViewFX : zCViewDraw {
    int HasOpened=1, HasClosed=0;
    float TimeOpen=0, TimeClose=0, DurationOpen=0.25f, DurationClose=0.25f;
    void Blit(){}
};
struct zCViewPrint : zCViewFX {void Blit(){}};
struct NativeLine {zSTRING Text;};
struct zCViewDialogChoice : zCViewPrint {
    void* ViewParent{this};
    int IsDone=0, Choices=0, ChoiceSelected=0;
    struct {zCFont* Font=&font;} ViewFont;
    struct Array:std::vector<NativeLine*>{int GetNumInList() const {return static_cast<int>(size());}} ListTextLines;
    int IsActive(){return !IsDone;}
    int HasFinished(){return IsDone;}
    int GetEnableHandleEvent(){return !IsDone;}
    bool selectRefused=false, inputRefused=false;
    void Select(int index){assert(index>=0&&index<Choices);if(!selectRefused) ChoiceSelected=index;}
    int confirmedKey=0;
    int HandleEvent(int key){if(key==KEY_RETURN || key==MOUSE_BUTTONLEFT){confirmedKey=key;++nativeHandlers;if(inputRefused)return 0;IsDone=1;return 1;}return 0;}
    void AddChoice(zSTRING&,int){}
};
void* activeMenu = nullptr;
void* advertisedStats = nullptr;
struct zCMenu { static void* GetActive(){return activeMenu;} };
void* GetPropW(HWND, const wchar_t*) { return advertisedStats; }
struct oCDocumentManager {
    bool active=false;
    bool GetEnableHandleEvent(){return active;}
    static oCDocumentManager& GetDocumentManager(){static oCDocumentManager doc; return doc;}
};
struct oCItemContainer {
    struct Node {Node* GetNextInList(){return nullptr;} oCItemContainer* GetData(){return nullptr;}};
    static inline Node contList;
    bool IsOpen(){return false;}
};
struct oCWorld {} world;
struct oCMobInter {
    zSTRING onStateFuncName{"GOLDHACKEN"};
    bool ready=true;
    bool IsInState(void*,int state){return ready && state==1;}
} vein, otherVein;
struct oCNpc;
struct zCEventMessage {
    virtual ~zCEventMessage() = default;
};
struct oCMsgConversation : zCEventMessage {
    enum {EV_OUTPUT=4, EV_OUTPUTSVM=5, EV_OUTPUTSVM_OVERLAY=18};
    int subtype=EV_OUTPUT;
    bool running=false, deleted=false;
    oCNpc* target{};
    int GetSubType() const {return subtype;}
    int IsDeleted() {return deleted;}
    int IsInUse() {return running;}
};
template<class T> T* zDYNAMIC_CAST(zCEventMessage* event){return dynamic_cast<T*>(event);}
struct EventManager {
    std::vector<zCEventMessage*> messages;
    int GetNumMessages() const {return static_cast<int>(messages.size());}
    zCEventMessage* GetEventMessage(int i) {return messages[i];}
};
struct oCNpc{
    oCMobInter* mob{};
    oCNpc* talkingWith{};
    int instance=-1;
    int aiscriptvars[100]{};
    int GetInstance(){return instance;}
    auto* GetInteractMob(){return mob;}
    auto* GetTalkingWith(){return talkingWith;}
    EventManager events;
    oCMsgConversation speech;
    oCNpc* messageListener{};
    bool cutscene=false;
    int forceSkips=0;
    EventManager* GetEM(int allocate) {assert(!allocate);return &events;}
    bool IsInGlobalCutscene() const {return cutscene;}
    zCEventMessage* GetTalkingWithMessage(oCNpc* listener) {return listener==messageListener ? &speech : nullptr;}
    void StopRunningOU() {assert(speech.running);++forceSkips;speech.running=false;}
    struct {bool open=false; bool IsOpen(){return open;}} inventory2;
} hero,npc;
oCNpc* player=&hero;
struct oCInfoChoice {zSTRING Text; int Function=0;};
struct NativeChoiceNode {
    oCInfoChoice* data{};
    NativeChoiceNode* next{};
    auto* GetNextInList() const {return next;}
    auto* GetData() const {return data;}
};
struct oCInfo {
    struct {zSTRING description; int information=0, nr=0;} pd;
    int instance=0;
    NativeChoiceNode listChoices;
    zSTRING& GetText(){return pd.description;}
    void Info(){}
};
struct oCInfoManager{
    oCInfo* GetInfoUnimportant(oCNpc*,oCNpc*,int){return nullptr;}
};
struct oCInformationManager {
    enum zTInfoMgrMode{INFO_MGR_MODE_IMPORTANT,INFO_MGR_MODE_INFO,INFO_MGR_MODE_CHOICE,INFO_MGR_MODE_TRADE};
    zCViewDialogChoice* DlgStatus{};
    zCViewDialogChoice* DlgChoice{};
    oCNpc* Player=&hero;
    oCNpc* Npc=&npc;
    oCInfo* Info{};
    int IsDone=0,IsWaitingForSelection=1,IsWaitingForEnd=0,IsWaitingForScript=0,IsWaitingForOpen=0,IsWaitingForClose=0,IndexBye=2;
    zTInfoMgrMode Mode=INFO_MGR_MODE_INFO;
    void CollectInfos(){}
    void Update(){}
    void OnTermination(){}
    void OnExit(){}
    void SetNpc(oCNpc*){}
    void OnInfo(oCInfo*){}
    void OnChoice(oCInfoChoice*){}
} nativeManager;
struct CGameManager {
    int speechSkips=0;
    int linesRemaining=0;
    int HandleCancelKey(int key) {
        assert(key==KEY_ESCAPE && hero.GetTalkingWith()==&npc);
        if (linesRemaining<=0) return 0;
        if (--linesRemaining==0) hero.speech.running=npc.speech.running=false;
        ++speechSkips;
        return 1;
    }
    void Done(){}
} gameManager;
CGameManager* gameMan=&gameManager;
struct oCGame{
    enum{GAME_VIEW_CONVERSATION,GAME_VIEW_AMBIENT,GAME_VIEW_CINEMA};
    zCView* array_view[3]{};
    struct {int vsizex=1000;} healthBar;
    decltype(healthBar)* hpBar=&healthBar;
    bool paused=false;
    bool IsOnPause(){return paused;}
    oCWorld* GetGameWorld(){return &world;}
    void Render(){}
    void LoadGame(int,const zSTRING&){}
    void LoadSavegame(int,int){}
    void ChangeLevel(const zSTRING&,const zSTRING&){}
    void Done(){}
} gameStorage;
oCGame* ogame=&gameStorage;
struct zCInputCallback{static int DoEvents(int){return 0;}};
struct Symbol{
    int type=0,ele=1,value=0,flags=0;
    zSTRING string;
    std::vector<int> ints{};
    int base=-1;
    bool HasFlag(int flag){return (flags&flag)!=0;}
    void GetValue(int& out,int index){out=ints.empty()?value:ints.at(index);}
    void SetValue(int in,int index){if (ints.empty())value=in;else ints.at(index)=in;}
    void GetValue(zSTRING& out,int){out=string;}
    void GetStackPos(int& out,int){out=value;}
};
struct Parser{
    std::map<std::string,Symbol> symbols;
    std::map<std::string,int> ids;
    struct {unsigned char* stack;int stacksize;} stack{};
    Symbol* GetSymbol(const zSTRING& name){
        auto it=symbols.find(name.text);
        return it!=symbols.end()?&it->second:nullptr;
    }
    Symbol* GetSymbol(int id) {
        for (const auto& [name,index] : ids)
            if (index==id) return GetSymbol(zSTRING(name.c_str()));
        return nullptr;
    }
    int GetBaseClass(Symbol* symbol) {return symbol?symbol->base:-1;}
    int GetIndex(const zSTRING& name){return ids.contains(name.text)?ids[name.text]:-1;}
} parserStorage;
Parser* parser=&parserStorage;
}
using namespace mock;

#include "Plugin.ipp"

bool PointerActive() { return ui && ui->mouse.IsActive(); }

int nativeTextures=0, nativeTexts=0, nativeLeft=0, nativeEsc=0, nativeArrows=0, nativeRight=0;
bool drawNativeList=true;
int digs=0, skill=0, exits=0;
zCViewDialogChoice views[2];
NativeLine lines[4];
oCInfo options[4];
int optionCount=3;
int simulatedReserve=3;
std::string simulatedCounter="GOLDMOB_01_AMOUNT";
oCInfoManager infoManager;

void Render() {
    drawnBoxes.clear();
    drawnLabels.clear();
    GameRender(ogame, nullptr);
}
void Tick() { TrackManager(&nativeManager, nullptr); }
auto& View() { return *nativeManager.DlgChoice; }

void ClickAt(G2Interactions::Box box) {
    InventoryMouse::MouseEvents::active->Inject({box.x + 1, box.y + 1});
    PollChoice();
    assert(DispatchInput(MOUSE_BUTTONLEFT | 0x8000) == TRUE);
    InventoryMouse::MouseEvents::active->Release();
}

void OpenMine() {
    focus = true;
    nativeManager.IsWaitingForScript = nativeManager.IsWaitingForEnd = 0;
    nativeManager.IsDone = 1;
    StartInfoSession(&nativeManager, &hero);
    nativeManager.Mode = Manager::INFO_MGR_MODE_INFO;
    nativeManager.IsDone = nativeManager.IsWaitingForClose = 0;
    nativeManager.IsWaitingForSelection = 1;
    nativeManager.IsWaitingForOpen = 0;
    nativeManager.DlgChoice = &views[0];
    View().HasOpened = 1;
    View().HasClosed = 0;
    View().TimeOpen = View().TimeClose = 0;
    View().IsDone = 0;
    View().selectRefused = View().inputRefused = false;
    vein.ready = true;
    hero.mob = &vein;
    parser->symbols["PLAYER_MOBSI_PRODUCTION"].value = 17;
    CollectOptions(&nativeManager, nullptr);
    Render();
    assert(frame);
}

void NativeExit() {
    const int before = nativeEsc;
    assert(DispatchInput(KEY_ESCAPE) == 1);
    // The test fixture explicitly ends the UI; a real Escape may leave it open.
    if (frame || PointerActive()) UseNativeUI("test-native-termination");
    assert(nativeEsc == before + 1 && !frame && !PointerActive());
    PollChoice(); // Drain the captured press before testing a fresh native click.
    const int beforeLeft = nativeLeft;
    DispatchInput(MOUSE_BUTTONLEFT);
    assert(nativeLeft == beforeLeft + 1);
}

int main(int argc, char** argv) {
    // Synthetic stand-in bytes with the same hashes, no game script goes into this fixture.
    std::vector<unsigned char> data(3000000);
    const auto set = [&](const Fingerprint& f, std::array<unsigned char,5> tail) {
        std::copy(tail.begin(),tail.end(),data.begin()+f.offset+f.length-5);
        parser->symbols[f.symbol]={zPAR_TYPE_FUNC,1,f.offset,zPAR_FLAG_CONST,{}};
    };
    set(goldScript[0],{117,45,0,216,153});
    set(goldScript[1],{66,194,1,68,0});
    set(goldScript[2],{244,93,0,94,210});
    set(goldScript[3],{145,250,1,82,207});
    set(mines[1].script[0],{159,7,0,25,19});
    set(mines[1].script[1],{10,19,0,74,9});
    set(mines[1].script[2],{106,50,0,95,121});
    set(mines[2].script[0],{197,245,0,211,17});
    set(mines[2].script[1],{232,77,0,34,19});
    set(mines[2].script[2],{136,22,0,70,89});
    for (int i=1;i<=2;++i) {
        const auto& mine=mines[i];
        parser->symbols[mine.production]={zPAR_TYPE_INT,1,113-i,zPAR_FLAG_CONST,{}};
        parser->ids[mine.instance]=100+i;
        parser->ids[mine.script[1].symbol]=110+i;
        for (std::size_t site=1;site<=mine.counters;++site) {
            char name[24]{};
            std::snprintf(name,sizeof(name),"%s_%02u_AMOUNT",mine.counterPrefix,static_cast<unsigned>(site));
            parser->symbols[name]={zPAR_TYPE_INT,1,0,0,{}};
        }
    }
    set(archolosEnd,{221,84,0,185,10});
    set(archolosLearn,{153,138,0,204,15});
    // A real parser sees only one generation of this shared function.
    parser->symbols[endProduction.symbol].value=endProduction.offset;
    set(mines[3].script[0],{14,155,0,1,231});
    set(mines[3].script[1],{82,31,0,31,124});
    set(mines[3].script[2],{105,118,0,120,248});
    set(mines[3].extraScript[0],{181,58,0,70,2});
    set(mines[3].extraScript[1],{208,223,0,123,201});
    set(mines[4].script[0],{105,232,0,229,32});
    set(mines[4].script[1],{37,30,1,25,35});
    set(mines[4].script[2],{152,108,0,152,229});
    set(mines[4].extraScript[0],{126,226,2,253,175});
    set(mines[4].extraScript[1],{108,104,0,205,223});
    set(mines[5].script[0],{191,84,0,113,34});
    set(mines[5].script[1],{32,122,1,115,64});
    set(mines[5].script[2],{184,233,2,118,72});
    set(mines[5].extraScript[0],{30,152,2,196,8});
    set(mines[5].extraScript[1],{124,179,1,31,12});
    set(mines[6].script[0],{5,131,0,80,208});
    set(mines[6].script[1],{84,192,4,77,124});
    set(mines[6].script[2],{129,164,0,198,210});
    set(mines[6].extraScript[0],{118,32,0,19,180});
    set(mines[6].extraScript[1],{136,2,0,96,117});
    set(mines[6].extraScript[3],{56,180,0,53,36});
    set(mines[6].extraScript[4],{105,237,2,231,38});
    set(mines[7].script[0],{94,160,0,194,149});
    set(mines[7].script[1],{62,124,1,2,50});
    set(mines[7].script[2],{218,14,0,124,90});
    set(mines[7].extraScript[0],{5,116,0,72,77});
    set(mines[7].extraScript[1],{121,196,1,75,216});
    set(mines[7].extraScript[3],{3,246,0,12,23});
    set(mines[7].extraScript[4],{101,254,1,45,241});
    constexpr int archProduction[]{40, 41, 42, 51, 31};
    for (int kind=3;kind<=7;++kind) {
        const auto& mine=mines[kind];
        parser->symbols[mine.production]={zPAR_TYPE_INT,1,archProduction[kind-3],zPAR_FLAG_CONST,{}};
        parser->ids[mine.instance]=100+kind;
        parser->ids[mine.script[1].symbol]=110+kind;
        const auto count=mine.counters+mine.extraCounters+(mine.namedCounter ? 1 : 0);
        for (std::size_t site=0;site<count;++site)
            parser->symbols[MiningCounterName(mine,site)]={zPAR_TYPE_INT,1,0,0,{}};
    }
    for (auto name : {"GOLDCOUNTER_PICKAXEBROKE","GOLDCOUNTER_NEEDTOTAKEBREAK","SQ119_NEEDTOREST"})
        parser->symbols[name]={zPAR_TYPE_INT,1,0,0,{}};
    parser->stack={data.data(),static_cast<int>(data.size())};
    parser->symbols["MOBSI_NONE"]={zPAR_TYPE_INT,1,0,zPAR_FLAG_CONST,{}};
    for (unsigned i=1;i<=53;++i) {
        char name[24]{};
        std::snprintf(name,sizeof(name),"GOLDMOB_%02u_AMOUNT",i);
        parser->symbols[name]={zPAR_TYPE_INT,1,0,0,{}};
    }
    parser->ids["PC_GOLDHACKEN_ADDON_HOUR"]=1;
    parser->ids["PC_GOLDHACKEN_ADDON_HOUR_INFO"]=111;
    options[1].instance=1;
    options[1].pd.information=111;
    parser->symbols["DIALOG_ENDE"]={zPAR_TYPE_STRING,1,0,zPAR_FLAG_CONST,zSTRING("Leave")};
    parser->symbols["PLAYER_MOBSI_PRODUCTION"]={zPAR_TYPE_INT,1,0,0,{}};
    parser->symbols["MOBSI_GOLDHACKEN"]={zPAR_TYPE_INT,1,17,zPAR_FLAG_CONST,{}};
    options[0].pd.description=zSTRING("Chance");
    options[1].pd.description=zSTRING("Dig");
    options[2].pd.description=zSTRING("Leave");
    NativeTextureHook.ptr=[](zCViewDraw*,void*){++nativeTextures;};
    NativeTextHook.ptr=[](zCViewDialogChoice*,void*){++nativeTexts;};
    ChoiceEventHook.ptr=[](zCViewDialogChoice* view, void*, int key){return view->HandleEvent(key);};
    ChoiceFxHook.ptr=[](zCViewFX* view,void*){
        if (view->TimeOpen > 0 && view->TimeOpen >= view->DurationOpen) {
            view->TimeOpen=0;
            view->HasOpened=1;
            view->HasClosed=0;
        }
        if (view->TimeClose > 0 && view->TimeClose >= view->DurationClose) {
            view->TimeClose=0;
            view->HasOpened=0;
            view->HasClosed=1;
        }
        // Native background can draw without a text pass while the view is closing.
        PaintNativeTexture(view,nullptr);
    };
    BlitHook.ptr=[](zCViewPrint*,void*){
        AdvanceChoiceFX(&View(),nullptr);
        PaintNativeText(&View(),nullptr);
    };
    DrawHook.ptr=[](zCViewDraw*,void*){BlitChoice(&View(),nullptr);};
    InputHook.ptr=[](int key){
        if (key==KEY_ESCAPE) {
            ++nativeEsc;
            if (hero.GetTalkingWith()==&npc && gameMan->linesRemaining>0) gameMan->HandleCancelKey(key);
            if (nativeManager.DlgChoice) View().IsDone=0;
            return 1;
        }
        if (key==KEY_RETURN && ReadyToChoose(View())) return View().HandleEvent(key);
        if ((key & 0x7fff)==MOUSE_BUTTONRIGHT) { ++nativeRight; return 1; }
        if (key==KEY_UP) { ++nativeArrows; View().Select((std::max)(0,View().ChoiceSelected-1)); }
        if (key==MOUSE_BUTTONLEFT) ++nativeLeft;
        return 0;
    };
    PollHook.ptr=[](){};
    SpeechFrameHook.ptr=[](zCView* view,void*) {
        lastNativeViewTexture = view->backTex;
        if (view == ogame->array_view[oCGame::GAME_VIEW_CONVERSATION]) {
            nativeSpeechTexture = view->backTex;
            nativeSpeechEffect = view->speechEffect;
            ++nativeSpeechDraws;
        }
    };
    PrepareSpeechHook.ptr=[](zCView* view,void*,const zSTRING& speaker,const zSTRING& text,float duration,zCOLOR& ink) {
        ++nativeSpeechMessages;
        nativeSpeechFont=nativeSpeakerFont=view->font;
        nativeSpeaker=speaker.text;
        nativeSpeechInk=ink.dword;
        nativeSpeechDuration=duration;
        nativeSpeechText=text.text;
    };
    RenderHook.ptr=[](oCGame*,void*){
        if (auto* speech = ogame->array_view[oCGame::GAME_VIEW_CONVERSATION]) PaintSpeechFrame(speech,nullptr);
        if (drawNativeList) DrawChoice(&View(),nullptr);
    };
    ReadOptionHook.ptr=[](oCInfoManager*,void*,oCNpc*,oCNpc*,int i){return &options[i];};
    OptionTextHook.ptr=[](oCInfo* info,void*)->zSTRING& {return info->pd.description;};
    AddOptionHook.ptr=[](zCViewDialogChoice* view,zSTRING& text,int i){
        lines[i].Text=text;
        view->ListTextLines.push_back(&lines[i]);
        ++view->Choices;
    };
    CollectHook.ptr=[](Manager* m,void*){
        View().ListTextLines.clear();
        View().Choices=0;
        for(int i=0;i<optionCount;i++){
            auto* info=ReadOption(&infoManager,nullptr,m->Npc,m->Player,i);
            AddOption(&View(),info->pd.description,i);
        }
    };
    AcceptInfoHook.ptr=[](Manager*,oCInfo* info){
        if (info==&options[0]) ++skill;
        else if (info==&options[1]) {
            if (simulatedReserve-- > 0) {
                ++digs;
                ++parser->symbols[simulatedCounter].value;
            } else {
                parser->symbols["PLAYER_MOBSI_PRODUCTION"].value=0;
            }
        }
        else if (info==&options[2]) ++exits;
    };
    SetNpcHook.ptr=[](Manager* m, oCNpc* target){m->Npc=target; m->Player=&hero;};
    ExitInfoHook.ptr=[](Manager* m,void*){m->IsWaitingForEnd=1;};
    TradeBeginHook.ptr=[](Manager* m,void*) {
        assert(!PointerActive());
        m->Mode=Manager::INFO_MGR_MODE_TRADE;
    };
    EndInfoHook.ptr=[](Manager* m,void*){
        m->IsDone=1;
        m->IsWaitingForEnd=0;
        m->Npc=m->Player=nullptr;
    };
    UpdateHook.ptr=[](Manager*,void*){};
    DoneHook.ptr=[](oCGame*,void*) {assert(!liveViews && !PointerActive());};
    NewGameHook.ptr=[](oCGame*,void*,int,const zSTRING&) {
        assert(loadDepth>0 && !finalShutdown && !liveViews && !PointerActive());
        assert(!EnsureVisuals());
    };
    LoadSaveHook.ptr=[](oCGame*,void*,int,zBOOL) {
        assert(loadDepth>0 && !finalShutdown && !liveViews && !PointerActive());
        assert(!EnsureVisuals());
    };
    ChangeLevelHook.ptr=[](oCGame*,void*,const zSTRING&,const zSTRING&) {
        assert(loadDepth>0 && !finalShutdown && !liveViews && !PointerActive());
        assert(!EnsureVisuals());
    };
    ManagerDoneHook.ptr=[](CGameManager*,void*) {
        // This is the boundary at which native input, graphics and class registries go away.
        assert(finalShutdown && !ui && !PointerActive() && !liveViews && !liveMouseOwners);
        assert(!frame && !pointerSession && !manager);
        engineAlive=false;
    };
    if (argc>1 && std::string_view(argv[1])=="--quit-bypassed") {
        OpenMine();
        assert(liveViews==4 && liveMouseOwners==1);
        // Model an exit that skipped the lifecycle hook. CRT must never destroy the UI.
        engineAlive=false;
        return 0;
    }
    if (argc>1) {
        assert(!ui && !viewCreations && !liveMouseOwners);
        ManagerDone(&gameManager,nullptr);
        assert(finalShutdown && !ui && !engineAlive);
        return 0;
    }
    auto complete = [&] {
        assert(View().IsDone);
        AcceptInfo(&nativeManager,&options[View().ChoiceSelected]);
        View().IsDone=0;
        Tick();
    };

    OpenMine();
    simulatedReserve=20;
    auto row=frame->panel.Row(2);
    View().Select(1);
    cursor={row.x+1,row.y+1};
    Render();
    assert(!keyboardHighlight && !exits && !digs);
    DispatchInput(KEY_UP);
    Render();
    assert(keyboardHighlight && nativeArrows==1);
    ClickAt(row);
    assert(frame && !frame->interactive && PointerActive() && !input.enabled);
    complete();
    assert(exits==1 && digs==0);
    Render();
    View().Select(1);
    ClickAt(frame->panel.Row(0));
    complete();
    assert(skill==1 && digs==0);
    Render();
    ClickAt(frame->panel.Row(1));
    complete();
    assert(digs==1);

    // Reproduce the reported shape: selection appears accepted, yet the callback never fires.
    OpenMine();
    ClickAt(frame->panel.Row(1));
    assert(handoff.State()==ChoiceHandoff::Phase::Pending && View().IsDone);
    assert(frame && !frame->interactive && PointerActive() && !input.enabled);
    now+=1600;
    Tick(); Render();
    assert(handoff.State()==ChoiceHandoff::Phase::NativeOnly && !frame && nativeTextures>0);
    const int handledBefore=nativeHandlers;
    NativeExit();
    assert(digs==1 && nativeHandlers==handledBefore);

    // Refused selection and refused Enter both hand off immediately.
    OpenMine();
    View().Select(0);
    View().selectRefused=true;
    ClickAt(frame->panel.Row(2));
    assert(!View().IsDone && handoff.State()==ChoiceHandoff::Phase::NativeOnly);
    NativeExit();
    OpenMine();
    View().inputRefused=true;
    ClickAt(frame->panel.Row(1));
    assert(!View().IsDone && handoff.State()==ChoiceHandoff::Phase::NativeOnly);
    NativeExit();

    // Unexpected view change must leave subsequent clicks to the replacement native view.
    OpenMine();
    ClickAt(frame->panel.Row(1));
    nativeManager.DlgChoice=&views[1];
    CollectOptions(&nativeManager,nullptr);
    Tick(); Render();
    assert(!frame && !PointerActive());
    NativeExit();

    // A native callback can begin a legitimate script longer than the submission deadline.
    OpenMine();
    ClickAt(frame->panel.Row(1));
    AcceptInfo(&nativeManager,&options[1]);
    nativeManager.IsWaitingForScript=1;
    now+=1600;
    Tick(); Render();
    assert(handoff.State()==ChoiceHandoff::Phase::Confirmed && PointerActive() && !input.enabled);
    ExitInfoSession(&nativeManager,nullptr);
    NativeExit();
    // Native acceptance, inactive-window signal while foreground remains the game,
    // a busy recollection, and a fresh ready choice, without rendering a new frame.
    OpenMine();
    simulatedReserve=2;
    const int initial=digs;
    assert(frame->panel.miningTab.w > 0);
    ClickAt(frame->panel.miningTab);
    assert(miningRun && handoff.State()==ChoiceHandoff::Phase::Pending);
    nativeManager.IsWaitingForSelection=0;
    nativeManager.IsWaitingForClose=1;
    InventoryMouse::MouseEvents::active->SignalActivation();
    PollChoice();
    assert(miningRun && handoff.State()==ChoiceHandoff::Phase::Pending);
    const int texturesBefore = nativeTextures;
    const int textsBefore = nativeTexts;
    View().TimeClose = 0.050f;
    View().Choices = 0;
    View().ListTextLines.clear();
    Render();
    assert(View().HasClosed && View().DurationClose == 0.25f);
    assert(nativeTextures == texturesBefore && nativeTexts == textsBefore);
    zCViewDialogChoice status;
    nativeManager.DlgStatus = &status;
    status.TimeClose = 0.050f;
    AdvanceChoiceFX(&status,nullptr);
    PaintNativeText(&status,nullptr);
    assert(!status.HasClosed && nativeTextures == texturesBefore + 1 && nativeTexts == textsBefore + 1);
    nativeManager.DlgStatus = nullptr;

    auto finishCycle = [&] {
        assert(View().IsDone);
        AcceptInfo(&nativeManager,&options[View().ChoiceSelected]);
        View().IsDone=0;
        nativeManager.IsWaitingForClose=0;
        nativeManager.IsWaitingForScript=1;
        CollectOptions(&nativeManager,nullptr);
        Tick();
        assert(!View().IsDone);
        nativeManager.IsWaitingForScript=0;
        if (miningRun) {
            nativeManager.IsWaitingForOpen=1;
            View().HasOpened=0;
            View().HasClosed=0;
            View().TimeOpen=0.050f;
            const int backgrounds = nativeTextures;
            Render();
            assert(View().HasOpened && View().DurationOpen == 0.25f && nativeTextures == backgrounds);
            nativeManager.IsWaitingForOpen=0;
        }
        nativeManager.IsWaitingForSelection=1;
        Tick();
    };
    finishCycle();
    assert(miningRun && View().IsDone && digs==initial+1);
    finishCycle();
    assert(miningRun && View().IsDone && digs==initial+2);
    finishCycle();
    assert(!miningRun && !View().IsDone && digs==initial+2);
    nativeManager.IsWaitingForEnd=1;
    View().TimeClose=0.125f;
    const int depletedTextures=nativeTextures;
    Render();
    assert(nativeTextures==depletedTextures && drawnBoxes.empty() && !PointerActive());
    EndInfoSession(&nativeManager,nullptr);
    OpenMine();
    assert(frame->interactive && nativeTextures==depletedTextures);
    NativeExit();

    OpenMine();
    ClickAt(frame->panel.miningTab);
    NativeExit();
    assert(!miningRun);
    nativeManager.IsWaitingForClose=1;
    View().TimeClose=0.050f;
    const int restoredTextures = nativeTextures;
    Render();
    assert(!View().HasClosed && nativeTextures == restoredTextures + 1);

    OpenMine();
    ClickAt(frame->panel.miningTab);
    focus=false;
    PollChoice();
    assert(!miningRun && !PointerActive());
    focus=true;
    NativeExit();

    OpenMine();
    ClickAt(frame->panel.miningTab);
    now+=8001;
    Tick();
    assert(!miningRun && !PointerActive());
    NativeExit();

    // First gold frame includes the right tab before selectability or mob readiness.
    OpenMine();
    nativeManager.IsWaitingForSelection=0;
    nativeManager.IsWaitingForOpen=1;
    View().HasOpened=0;
    View().HasClosed=1;
    View().TimeOpen=0.125f;
    vein.ready=false;
    const auto fullPanel=frame->panel.frame;
    const auto fullTab=frame->panel.miningTab;
    const int firstGoldTextures=nativeTextures;
    const int firstGoldHandlers=nativeHandlers;
    ReleaseView();
    CollectOptions(&nativeManager,nullptr);
    Render();
    assert(frame->panel.miningTab.w > 0 && !frame->interactive && PointerActive() && !input.enabled);
    assert(drawnBoxes.front()[2] == fullPanel.w / 2 && nativeTextures == firstGoldTextures);
    assert(drawnBoxes.size() > 5); // The tab is drawn with the scaled panel.
    assert(fullTab.Right() > fullPanel.x + fullPanel.w / 2);
    ClickAt(fullTab);
    assert(nativeHandlers == firstGoldHandlers && !miningRun);
    View().TimeOpen=0.25f;
    Render();
    nativeManager.IsWaitingForOpen=0;
    nativeManager.IsWaitingForSelection=1;
    vein.ready=true;
    Render();
    assert(frame->interactive && drawnBoxes.front()[2] == fullPanel.w);
    assert(std::find(drawnLabels.begin(),drawnLabels.end(),"Mine all") != drawnLabels.end());
    ClickAt(frame->panel.Row(2)); // END
    ExitInfoSession(&nativeManager,nullptr);
    View().TimeClose=0.125f;
    View().ListTextLines.clear();
    View().Choices=0;
    Render();
    assert(!frame->interactive && drawnBoxes.front()[2] == fullPanel.w / 2);
    assert(nativeTextures == firstGoldTextures);
    View().TimeClose=0.25f;
    Render();
    assert(drawnBoxes.empty() && nativeTextures == firstGoldTextures);
    EndInfoSession(&nativeManager,nullptr);
    Tick(); Render(); // The native termination cleared Npc and Player before the final draw.
    assert(drawnBoxes.empty() && nativeTextures == firstGoldTextures);
    OpenMine(); // real SetNpc boundary, same actor and reused view
    assert(frame->interactive && nativeTextures == firstGoldTextures);

    // A native self-dialog may exist without any recognisable MobSI script or parser data.
    OpenMine();
    auto* savedParser = parser;
    parser=nullptr;
    const auto previousInfoHandler=AcceptInfoHook.ptr;
    AcceptInfoHook.ptr=[](Manager*,oCInfo* info){assert(info==&options[1]);};
    vein.onStateFuncName=zSTRING("");
    options[0].pd.description=zSTRING("Same label");
    options[1].pd.description=zSTRING("Same label");
    options[2].pd.description=zSTRING("Leave");
    ReleaseView();
    CollectOptions(&nativeManager,nullptr);
    View().HasOpened=0;
    View().HasClosed=1;
    View().TimeOpen=0.125f;
    nativeManager.IsWaitingForOpen=1;
    nativeManager.IsWaitingForSelection=0;
    const int selfTextures=nativeTextures;
    Render();
    assert(frame && !frame->interactive && frame->panel.miningTab.w==0 && nativeTextures==selfTextures);
    View().TimeOpen=0.25f;
    Render();
    nativeManager.IsWaitingForOpen=0;
    nativeManager.IsWaitingForSelection=1;
    Render();
    const int selfHandlers=nativeHandlers;
    const auto prayerRow=frame->panel.Row(1);
    cursor={prayerRow.x+1,prayerRow.y+1};
    const G2Interactions::Point beforePrayer{cursor.x,cursor.y};
    View().Select(0);
    ClickAt(prayerRow);
    assert(View().ChoiceSelected==1 && nativeHandlers==selfHandlers+1);
    assert(PointerActive() && !input.enabled && ui->mouse.Position()==beforePrayer);
    AcceptInfo(&nativeManager,&options[1]);
    nativeManager.Mode=Manager::INFO_MGR_MODE_CHOICE;
    nativeManager.Info=&options[1];
    CollectSubchoicesHook.ptr=[](Manager*,oCInfo*) {
        View().ListTextLines.clear();
        View().Choices=0;
        zSTRING make("Make"), back("Back");
        AddOption(&View(),make,0);
        AddOption(&View(),back,1);
        View().IsDone=0;
        View().ChoiceSelected=1;
        return 1;
    };
    assert(CollectSubchoices(&nativeManager,&options[1])==1);
    Tick(); Render();
    assert(frame->interactive && frame->choices.at(1)=="Back" && nativeTextures==selfTextures);
    assert(ui->mouse.Position()==beforePrayer && cursorWarps==0);
    assert(DispatchInput(KEY_RETURN)==1 && View().ChoiceSelected==1 && nativeHandlers==selfHandlers+2);
    oCInfoChoice selfBack;
    AcceptSubchoiceHook.ptr=[](Manager* m,oCInfoChoice*) {
        m->Mode=Manager::INFO_MGR_MODE_INFO;
        m->Info=nullptr;
        View().IsDone=0;
        CollectOptions(m,nullptr);
    };
    AcceptSubchoice(&nativeManager,&selfBack);
    Tick(); Render();
    assert(frame->interactive && frame->choices.at(1)=="Same label" && nativeTextures==selfTextures);
    NativeExit();
    nativeManager.IsDone=1;
    StartInfoSession(&nativeManager,&hero);
    nativeManager.IsDone=0;
    CollectOptions(&nativeManager,nullptr);
    Render();
    assert(frame->interactive && frame->panel.miningTab.w==0 && nativeTextures==selfTextures);

    // Mode, exact view and live participants are required independently of the labels.
    nativeManager.Mode=Manager::INFO_MGR_MODE_IMPORTANT;
    Render();
    assert(!PointerActive() && nativeTextures==selfTextures+1);
    nativeManager.Mode=Manager::INFO_MGR_MODE_INFO;
    nativeManager.Player=&npc;
    Render();
    assert(!PointerActive() && nativeTextures==selfTextures+2);
    nativeManager.Player=&hero;
    nativeManager.DlgStatus=&View();
    Render();
    assert(!PointerActive() && nativeTextures==selfTextures+3);
    nativeManager.DlgStatus=nullptr;
    hero.inventory2.open=true;
    Render();
    assert(!PointerActive() && nativeTextures==selfTextures+4);
    hero.inventory2.open=false;
    oCDocumentManager::GetDocumentManager().active=true;
    Render();
    assert(!PointerActive() && nativeTextures==selfTextures+5);
    oCDocumentManager::GetDocumentManager().active=false;
    AcceptInfoHook.ptr=previousInfoHandler;
    parser=savedParser;
    vein.onStateFuncName=zSTRING("GOLDHACKEN");

    // Normal NPC options, native nested CollectChoices, long script, BACK, and trade return.
    auto startNpc = [&] {
        OpenMine();
        nativeManager.IsDone=1;
        StartInfoSession(&nativeManager,&npc);
        nativeManager.IsDone=0;
        hero.mob=nullptr;
        nativeManager.Info=nullptr;
        nativeManager.Mode=Manager::INFO_MGR_MODE_INFO;
        options[0].pd.description=zSTRING("Train health");
        options[1].pd.description=zSTRING("Show goods");
        options[2].pd.description=zSTRING("Leave");
        // A forced greeting can speak before the first choice frame even exists.
        auto* choices = nativeManager.DlgChoice;
        nativeManager.DlgChoice = nullptr;
        drawNativeList = false;
        nativeManager.IsWaitingForScript = 1;
        zCView conversation;
        conversation.owner = screen;
        conversation.backTex = &conversation;
        zCView::List::Line line{8};
        zCView::List node;
        node.line = &line;
        conversation.textLines.next = &node;
        ogame->array_view[oCGame::GAME_VIEW_CONVERSATION] = &conversation;
        // A forced greeting starts in IMPORTANT before a choice list exists.
        nativeManager.Mode = Manager::INFO_MGR_MODE_IMPORTANT;
        conversation.speechEffect = 12;
        const zSTRING cyrillic("\xC2\xF3\xEB\xFC\xF4\xE8\xE0\xF1 \xB8 \xC6");
        std::string paragraph;
        for (int i=0;i<15;++i) paragraph+=cyrillic.text + " ";
        const zSTRING longSpeech(paragraph.c_str());
        zCOLOR nativeInk{0xCCAAAAAA};
        const int messages = nativeSpeechMessages;
        // Model the stock DialogMessageCXY call which opens the view and then
        // invokes the hook at PrintMessageCXY with a separate dialog timer.
        const auto speak = [&] {
            conversation.px1=conversation.py1=50;
            conversation.px2=conversation.py2=8142;
            PrepareSpeech(&conversation,nullptr,cyrillic,longSpeech,-1.0f,nativeInk);
        };
        speak();
        assert(nativeSpeechMessages==messages+1 && nativeSpeechFont->height==47 && nativeSpeakerFont==nativeSpeechFont);
        assert(nativeSpeechDuration==-1.0f && nativeSpeechText==longSpeech.text && nativeSpeaker==cyrillic.text);
        assert(nativeSpeechInk==0xCCF6EEDF && conversation.font==&font && nativeInk.dword==0xCCAAAAAA);
        assert(conversation.psizex<=1600 && conversation.psizey>4*47 && conversation.psizey<=540);
        assert(conversation.px1>50 && conversation.px2<8142 && conversation.py1>50 && conversation.py2<8142);
        optionsStore.largeDialogueText=false;
        speak();
        assert(nativeSpeechFont->height==34);
        optionsStore.largeDialogueText=true;
        screen->psizex=640;screen->psizey=480;
        speak();
        assert(nativeSpeechFont->height==28 && nativeSpeechText==longSpeech.text);
        assert(conversation.psizex<=640 && conversation.pposy+conversation.psizey<480);
        const zSTRING word(std::string(300, 'X').c_str());
        PrepareSpeech(&conversation,nullptr,cyrillic,word,-1.0f,nativeInk);
        assert(nativeSpeechFont==&font && conversation.vsizex==8192);
        screen->psizex=1920;screen->psizey=1080;
        speak();
        PaintSpeechFrame(&conversation,nullptr);
        assert(speechSkinLoaded && nativeSpeechTexture == speechSkinLoaded && nativeSpeechEffect == 12);
        assert(conversation.backTex == &conversation);
        zCView ambient;
        ambient.owner = screen;
        ambient.backTex = &ambient;
        ogame->array_view[oCGame::GAME_VIEW_AMBIENT] = &ambient;
        PrepareSpeech(&ambient,nullptr,cyrillic,longSpeech,123.0f,nativeInk);
        assert(nativeSpeechFont==&font && nativeSpeechInk==nativeInk.dword);
        codePage=1252;
        PrepareSpeech(&conversation,nullptr,cyrillic,longSpeech,3210.0f,nativeInk);
        assert(nativeSpeechFont==&font && nativeSpeechInk==nativeInk.dword);
        codePage=1251;
        PaintSpeechFrame(&ambient,nullptr);
        assert(lastNativeViewTexture == &ambient && ambient.backTex == &ambient);
        ogame->array_view[oCGame::GAME_VIEW_AMBIENT] = nullptr;
        nativeManager.Player = &npc;
        PaintSpeechFrame(&conversation,nullptr);
        assert(nativeSpeechTexture == &conversation);
        nativeManager.Player = &hero;
        const int beforeSpeech = nativeSpeechDraws;
        Render();
        assert(!frame && PointerActive() && !input.enabled);
        assert(nativeSpeechDraws == beforeSpeech + 1 && conversation.backTex == &conversation);
        assert(speechSkinLoaded && nativeSpeechTexture == speechSkinLoaded);
        assert(nativeSpeechTexture != &conversation);
        const int warpsBefore=cursorWarps;
        for (int i=0;i<2;++i) {
            const int effect=conversation.speechEffect;
            focus=false;
            PollChoice(); Tick(); Render();
            assert(!PointerActive() && input.enabled);
            focus=true;
            Tick(); Render(); PollChoice();
            assert(PointerActive() && !input.enabled && cursorWarps==warpsBefore);
            assert(nativeSpeechEffect==effect && nativeSpeechTexture==speechSkinLoaded && conversation.font==&font);
        }
        const G2Interactions::Point greetingCursor{cursor.x,cursor.y};
        const int greetingDevices=deviceChanges;
        const int beforeSkip=gameMan->speechSkips;
        const int beforeNativeRight=nativeRight;
        const int beforeNativeChoice=nativeHandlers;
        const int beforeEscape=nativeEsc;
        hero.talkingWith=&npc;
        gameMan->linesRemaining=2;
        npc.speech.target=&hero;
        npc.speech.running=true;
        npc.events.messages={&npc.speech};
        auto* mouse=InventoryMouse::MouseEvents::active;
        mouse->InjectRight(cursor);
        assert(DispatchInput(MOUSE_BUTTONRIGHT)==TRUE && nativeRight==beforeNativeRight);
        PollHook.ptr=[](){ assert(DispatchInput(MOUSE_BUTTONRIGHT | 0x8000)==TRUE); };
        PollChoice();
        assert(gameMan->speechSkips==beforeSkip+1 && gameMan->linesRemaining==1);
        mouse->InjectRight(cursor);
        PollChoice();
        assert(gameMan->speechSkips==beforeSkip+1 && nativeRight==beforeNativeRight);
        focus=false;
        mouse->ReleaseRight();
        focus=true;
        mouse->InjectRight(cursor);
        PollChoice();
        assert(gameMan->speechSkips==beforeSkip+2 && nativeRight==beforeNativeRight);
        mouse->ReleaseRight();
        PollChoice();
        assert(gameMan->speechSkips==beforeSkip+2 && nativeHandlers==beforeNativeChoice && nativeEsc==beforeEscape+2);
        PollHook.ptr=[](){};
        hero.talkingWith=nullptr;
        nativeManager.Mode = Manager::INFO_MGR_MODE_INFO;
        Tick(); Render();
        assert(PointerActive() && deviceChanges==greetingDevices && ui->mouse.Position()==greetingCursor);
        const auto boxes = drawnBoxes.size();
        // Engine still owns each frame, even when the previous line has been
        // removed and its window is animating out before its successor opens.
        conversation.textLines.next = nullptr;
        conversation.speechEffect = 34;
        PaintSpeechFrame(&conversation,nullptr);
        assert(nativeSpeechEffect == 34 && nativeSpeechTexture == speechSkinLoaded);
        assert(conversation.backTex == &conversation && drawnBoxes.size() == boxes);
        conversation.textLines.next = &node;
        conversation.speechEffect = 78;
        PaintSpeechFrame(&conversation,nullptr);
        assert(nativeSpeechEffect == 78 && nativeSpeechTexture == speechSkinLoaded);
        assert(conversation.backTex == &conversation && drawnBoxes.size() == boxes);
        nativeManager.Mode = Manager::INFO_MGR_MODE_TRADE;
        PaintSpeechFrame(&conversation,nullptr);
        assert(nativeSpeechTexture == &conversation);
        nativeManager.Mode = Manager::INFO_MGR_MODE_INFO;
        ogame->array_view[oCGame::GAME_VIEW_CONVERSATION] = nullptr;
        nativeManager.IsWaitingForScript = 0;
        nativeManager.DlgChoice = choices;
        drawNativeList = true;
        CollectOptions(&nativeManager,nullptr);
        Render();
        assert(frame && frame->interactive && frame->panel.miningTab.w==0);
    };
    startNpc();
    const int npcTextures = nativeTextures;
    const int npcHandlers = nativeHandlers;
    const auto firstNpcRow=frame->panel.Row(0);
    assert(PointerActive() && !input.enabled);
    cursor={firstNpcRow.x+1,firstNpcRow.y+1};
    const G2Interactions::Point beforeChoice{cursor.x,cursor.y};
    const int beforeSwitch=deviceChanges, beforeRelease=deviceReleases;
    ClickAt(firstNpcRow);
    assert(PointerActive() && !input.enabled && deviceChanges==beforeSwitch);
    assert(ui->mouse.Position()==beforeChoice && cursorWarps==0);
    AcceptInfo(&nativeManager,&options[0]);
    nativeManager.IsWaitingForScript=1;
    View().HasClosed=1;
    View().HasOpened=0;
    now+=2300;
    Tick(); Render();
    assert(handoff.State()==ChoiceHandoff::Phase::Confirmed && !frame->interactive);
    assert(nativeTextures == npcTextures);

    // In a spoken line the native view can be detached entirely. The cursor moves,
    // a busy left click is discarded, and the original cancel keys still reach the game.
    auto* outgoing=&View();
    outgoing->ListTextLines.clear();
    outgoing->Choices=0;
    nativeManager.DlgChoice=nullptr;
    drawNativeList=false;
    Tick(); Render();
    assert(!frame && PointerActive() && !input.enabled && !drawnBoxes.empty());
    const auto beforeMotion=drawnBoxes.back();
    cursor={firstNpcRow.x+20,firstNpcRow.y+11};
    Render();
    assert(ui->mouse.Position()->x==cursor.x && drawnBoxes.back()!=beforeMotion);
    assert(drawnBoxes.back()[0]==cursor.x && drawnBoxes.back()[1]==cursor.y);
    assert(nativeCursorCount==0);
    useSystemCursor=true;
    Render();
    assert(drawnBoxes.empty() && PointerActive() && nativeCursorCount==0);
    useSystemCursor=false;
    const int nativeBeforeBusyClick=nativeLeft;
    ClickAt(firstNpcRow);
    assert(nativeHandlers==npcHandlers+1 && nativeLeft==nativeBeforeBusyClick);

    const int skipEsc=nativeEsc, skipRight=nativeRight, skipSpeech=gameMan->speechSkips;
    assert(DispatchInput(KEY_ESCAPE)==1 && nativeEsc==skipEsc+1);
    assert(DispatchInput(MOUSE_BUTTONRIGHT)==TRUE && nativeRight==skipRight+1); // No dialogue partner.
    PollChoice();

    hero.talkingWith=&npc;
    gameMan->linesRemaining=3;
    hero.speech.target=&npc;
    hero.speech.running=true;
    hero.events.messages={&hero.speech};
    auto* speechMouse=InventoryMouse::MouseEvents::active;
    speechMouse->InjectRight(cursor);
    speechMouse->InjectRight(cursor,WM_RBUTTONDBLCLK); // Same held press from another hook.
    PollHook.ptr=[](){assert(DispatchInput(MOUSE_BUTTONRIGHT | 0x8000)==TRUE);};
    PollChoice();
    PollChoice();
    assert(nativeEsc==skipEsc+2 && gameMan->speechSkips==skipSpeech+1 && nativeRight==skipRight+1);
    speechMouse->ReleaseRight();
    speechMouse->InjectRight(cursor,WM_RBUTTONDBLCLK); // Actual next press, after release.
    speechMouse->ReleaseRight();
    PollChoice();
    PollHook.ptr=[](){};
    assert(nativeEsc==skipEsc+3 && gameMan->speechSkips==skipSpeech+2);
    assert(gameMan->linesRemaining==1 && hero.speech.running);

    speechMouse->InjectRight(cursor);
    speechMouse->ReleaseRight();
    oCMsgConversation arrived;
    arrived.target=&npc;
    arrived.running=true;
    hero.events.messages={&arrived};
    PollChoice(); // Pending edge belongs to the old line, not the next one.
    assert(nativeEsc==skipEsc+3 && arrived.running);

    speechMouse->InjectRight(cursor);
    speechMouse->ReleaseRight();
    ++choiceGeneration;
    PollChoice(); // Stale list generation.
    assert(nativeEsc==skipEsc+3 && arrived.running);
    speechMouse->InjectRight({-1,-1},WM_RBUTTONDOWN,false);
    speechMouse->ReleaseRight(false);
    assert(DispatchInput(MOUSE_BUTTONRIGHT)==TRUE && nativeRight==skipRight+2);
    PollChoice(); // Outside the game client is not remapped.
    assert(nativeEsc==skipEsc+3);

    // DirectInput-first: one native Escape, no second one when the window
    // observer catches the same physical press through a wrapper.
    rightDown=true;
    assert(DispatchInput(MOUSE_BUTTONRIGHT)==TRUE);
    speechMouse->InjectRight(cursor);
    assert(DispatchInput(MOUSE_BUTTONRIGHT | 0x8000)==TRUE);
    PollChoice();
    assert(nativeEsc==skipEsc+4 && gameMan->speechSkips==skipSpeech+3);
    speechMouse->ReleaseRight();
    rightDown=false;
    PollChoice();
    hero.talkingWith=nullptr;
    assert(PointerActive() && !input.enabled);
    nativeManager.IsWaitingForScript=0;
    nativeManager.IsWaitingForSelection=1;
    nativeManager.DlgChoice=outgoing;
    drawNativeList=true;
    const auto beforeNested=ui->mouse.Position();
    InventoryMouse::MouseEvents::active->Inject({firstNpcRow.x+1,firstNpcRow.y+1});
    CollectSubchoicesHook.ptr=[](Manager* m,oCInfo*) {
        m->DlgChoice=&views[1];
        View().ListTextLines.clear();
        View().Choices=0;
        zSTRING more("Raise health by ten"), back("Back");
        AddOption(&View(),more,0);
        AddOption(&View(),back,1);
        View().ChoiceSelected=0;
        View().IsDone=0;
        View().HasOpened=0;
        View().HasClosed=1;
        View().TimeOpen=0.125f;
        return 1;
    };
    nativeManager.Mode=Manager::INFO_MGR_MODE_CHOICE;
    nativeManager.Info=&options[0];
    nativeManager.IsWaitingForOpen=1;
    nativeManager.IsWaitingForSelection=0;
    assert(CollectSubchoices(&nativeManager,&options[0])==1);
    Render();
    assert(frame->choices.at(1)=="Back" && !frame->interactive && nativeTextures==npcTextures);
    ClickAt(frame->panel.Row(1));
    assert(nativeHandlers==npcHandlers+1);
    View().TimeOpen=0.25f;
    Render();
    nativeManager.IsWaitingForOpen=nativeManager.IsWaitingForScript=0;
    nativeManager.IsWaitingForSelection=1;
    Tick(); Render();
    assert(frame->interactive && nativeTextures==npcTextures);
    const int beforeChoiceRight=nativeEsc;
    auto* choiceMouse=InventoryMouse::MouseEvents::active;
    choiceMouse->InjectRight({-1,-1},WM_RBUTTONDOWN,false);
    choiceMouse->ReleaseRight(false);
    PollChoice();
    assert(nativeEsc==beforeChoiceRight && nativeHandlers==npcHandlers+1);
    assert(ui->mouse.Position()==beforeNested && cursorWarps==0 && !input.enabled);
    assert(deviceChanges==beforeSwitch && deviceReleases==beforeRelease);
    PollChoice();
    assert(nativeHandlers==npcHandlers+1);
    InventoryMouse::MouseEvents::active->Release();
    PollChoice();

    const auto back = frame->panel.Row(1);
    cursor={back.x+1,back.y+1};
    Render();
    assert(!keyboardHighlight && frame->panel.Highlight(ui->mouse.Position(),keyboardHighlight,frame->selected).row==1);
    DispatchInput(KEY_UP);
    Render();
    assert(keyboardHighlight && frame->panel.Highlight(ui->mouse.Position(),keyboardHighlight,frame->selected).row==0);
    ClickAt({frame->panel.frame.x,frame->panel.frame.y,1,1});
    assert(nativeHandlers==npcHandlers+1);
    ClickAt(back);
    assert(View().ChoiceSelected==1 && nativeHandlers==npcHandlers+2);
    oCInfoChoice backAction;
    AcceptSubchoiceHook.ptr=[](Manager* m,oCInfoChoice*) {
        m->Mode=Manager::INFO_MGR_MODE_INFO;
        m->Info=nullptr;
        View().IsDone=0;
        CollectOptions(m,nullptr);
    };
    AcceptSubchoice(&nativeManager,&backAction);
    Tick(); Render();
    assert(frame->interactive && frame->choices.at(0)=="Train health" && nativeTextures==npcTextures);

    View().Select(1);
    DispatchInput(KEY_UP);
    Render();
    assert(View().ChoiceSelected==0 && keyboardHighlight);
    View().Select(1);
    assert(DispatchInput(KEY_RETURN)==1 && View().ChoiceSelected==1);
    BeginTrade(&nativeManager,nullptr);
    Tick(); Render();
    assert(!PointerActive() && nativeTextures==npcTextures+1 && input.enabled && nativeCursorCount==-1);
    const int tradeRight=nativeRight, tradeEscape=nativeEsc;
    assert(DispatchInput(MOUSE_BUTTONRIGHT)==1 && nativeRight==tradeRight+1);
    assert(DispatchInput(KEY_ESCAPE)==1 && nativeEsc==tradeEscape+1);
    nativeManager.Mode=Manager::INFO_MGR_MODE_INFO;
    View().IsDone=0;
    CollectOptions(&nativeManager,nullptr);
    Tick(); Render();
    assert(frame->interactive && frame->choices.at(1)=="Show goods" && nativeTextures==npcTextures+1);
    PollChoice(); // Native mouse was released after the previous trade press.
    const int choiceEsc=nativeEsc, choiceRight=nativeRight;
    PollGetKeyHook.ptr=[](zCInput_Win32*,void*,int,int){return static_cast<unsigned short>(0);};
    PollHook.ptr=[](){const auto key=ReadPollKey(&input,nullptr,1,1);if(key)InputHook(key);};
    auto* activeChoiceMouse=InventoryMouse::MouseEvents::active;
    activeChoiceMouse->InjectRight(cursor);
    assert(DispatchInput(MOUSE_BUTTONRIGHT)==TRUE && nativeEsc==choiceEsc);
    PollChoice();
    assert(nativeEsc==choiceEsc+1 && nativeRight==choiceRight && PointerActive() && handoff.OwnsUI());
    activeChoiceMouse->ReleaseRight();
    PollChoice();
    assert(nativeEsc==choiceEsc+1);
    PollHook.ptr=[](){};
    CollectOptions(&nativeManager,nullptr);
    Tick(); PollChoice(); Render();
    assert(frame && frame->interactive);

    // The stock training path is a nested INFO_MGR_MODE_CHOICE list.
    nativeManager.Mode=Manager::INFO_MGR_MODE_CHOICE;
    nativeManager.Info=&options[0];
    CollectSubchoicesHook.ptr=[](Manager*,oCInfo*) {
        View().ListTextLines.clear();
        View().Choices=0;
        zSTRING five("Strength +5. Cost: 10 LP"), one("Strength +1"), agility("Agility"), back("Back");
        AddOption(&View(),five,0);
        AddOption(&View(),one,1);
        AddOption(&View(),agility,2);
        AddOption(&View(),back,3);
        return 1;
    };
    assert(CollectSubchoices(&nativeManager,&options[0])==1);
    Tick(); Render();
    assert(frame && frame->interactive && frame->choices.at(0)=="Strength +5. Cost: 10 LP");
    View().Select(1);
    const int beforeStatsAccepted=nativeHandlers;
    const int beforeStatsBackgrounds=nativeTextures;
    int statsMenu{};
    activeMenu=advertisedStats=&statsMenu;
    ogame->paused=true;
    PollChoice(); Render();
    assert(frame && !frame->interactive && !PointerActive());
    assert(frame->panel.frame.y>=screen->psizey/2 && View().ChoiceSelected==1);
    assert(nativeTextures==beforeStatsBackgrounds && ogame->paused);
    assert(ChoiceEvent(&View(),nullptr,KEY_RETURN)==0 && nativeHandlers==beforeStatsAccepted);
    assert(ChoiceEvent(&View(),nullptr,KEY_ESCAPE)==0 && View().ChoiceSelected==1);
    // Also collect an authoritative list while the status window is already above it.
    assert(CollectSubchoices(&nativeManager,&options[0])==1);
    Render();
    assert(frame && !frame->interactive && !PointerActive() && nativeTextures==beforeStatsBackgrounds);
    activeMenu=advertisedStats=nullptr;
    ogame->paused=false;
    Render(); PollChoice();
    assert(frame && frame->interactive && PointerActive() && View().ChoiceSelected==1);
    assert(nativeHandlers==beforeStatsAccepted && nativeTextures==beforeStatsBackgrounds);
    nativeManager.Mode=Manager::INFO_MGR_MODE_INFO;
    CollectOptions(&nativeManager,nullptr);
    Tick(); Render();

    ogame->paused=true;
    PollChoice();
    assert(!PointerActive());
    ogame->paused=false;
    Render();
    assert(PointerActive());
    const int handlersBeforeRestore = nativeHandlers;
    const int beforeFocusWarps = cursorWarps;
    const auto focusGeneration=choiceGeneration;
    const auto selection=View().ChoiceSelected;
    const auto pointerBefore=ui->mouse.Position();
    for (int i=0;i<2;++i) {
        const auto rowBefore=frame->panel.Row(0);
        InventoryMouse::MouseEvents::active->Inject({rowBefore.x+2,rowBefore.y+2});
        const auto texturesBefore=nativeTextures;
        focus=false;
        PollChoice(); Tick(); Render();
        assert(frame && !frame->interactive && !PointerActive() && input.enabled && nativeCursorCount==-1);
        assert(nativeTextures==texturesBefore+1);
        focus=true;
        Tick(); Render(); PollChoice();
        assert(frame && frame->interactive && handoff.OwnsUI() && PointerActive() && !input.enabled);
        assert(nativeTextures==texturesBefore+1 && nativeHandlers==handlersBeforeRestore);
        assert(choiceGeneration==focusGeneration && View().ChoiceSelected==selection);
        assert(ui->mouse.Position()==pointerBefore && cursorWarps==beforeFocusWarps);
    }

    // Exercise actual option collection and rendering with a long CP1251 answer
    // and enough rows to scroll, using the font which is actually painted.
    std::string longAnswer;
    for (int i=0;i<45;++i) longAnswer+="\xC4\xEB\xE8\xED\xED\xFB\xE9 \xEE\xF2\xE2\xE5\xF2 ";
    const zSTRING oldAnswer=options[0].pd.description;
    options[0].pd.description=zSTRING(longAnswer.c_str());
    CollectOptions(&nativeManager,nullptr);
    for (const auto viewport : {std::array{1920,1080},std::array{640,480}}) {
        screen->psizex=viewport[0];screen->psizey=viewport[1];
        View().Select(0);
        Render();
        assert(frame && frame->font->height==(viewport[1]==1080 ? 41 : 24) && lastChoiceDrawFont==frame->font);
        auto& panel=frame->panel;
        assert(panel.capacity>=2 && panel.MaxOffset()>0 && panel.frame.Right()<=viewport[0]);
        assert(panel.lines.size()>3 && panel.lines[0].choice==0 && panel.lines[1].choice==0);
        frame->scrollDelta=96;
        Render();
        assert(frame->panel.offset==frame->panel.MaxOffset());
        const auto last=frame->panel.Row(frame->panel.capacity-1);
        assert(frame->panel.Hit({last.x,last.y})==2);
    }
    options[0].pd.description=oldAnswer;
    screen->psizex=1920;screen->psizey=1080;
    startNpc();
    assert(frame->interactive && handoff.OwnsUI());
    { const LoadScope load; assert(!PointerActive() && !pointerSession); }
    startNpc();
    NativeExit();

    // Model Archolos 2.0.1's real script-owned choice modes. No queued overlay
    // click can confirm a reply after ownership changes, even in the same list.
    {
        startNpc();
        const auto var = [](const char* name, int value, bool constant = false) {
            parser->symbols[name]={zPAR_TYPE_INT,1,value,constant ? zPAR_FLAG_CONST : 0,{}};
        };
        parser->symbols["ZCVIEWDIALOGCHOICE__HANDLEEVENT_HOOK"]={zPAR_TYPE_FUNC,0,0,zPAR_FLAG_CONST,{}};
        var("DIALOG_ANSWER_NR",1337,true);
        var("INFOMANAGERANSWERPOSSIBLE",0);
        var("INFOMANAGERANSWERMODE",0);
        var("CRAFTINGVIEW_ISOPEN",0,true);
        var("ISINCAMERA",0);
        var("ISINFINALBOARDS",0);
        var("CURRENTLEVEL",0);
        var("ARCHOLOS_VOLFZACKE_ZEN",11,true);
        var("NPC_VOLFZACK_IAMWARRIOR",16,true);
        var("MOBSI_HOUSE_CRAFT",28,true);
        parser->ids["VLK_6284_FIGARO"]=10001;
        parser->ids["DIA_FIGARO_USEBARBER"]=10002;
        parser->ids["VLK_13998_TICKTACKTOEGAME"]=10003;
        parser->ids["VLK_13997_TICKTACKTOEGAME"]=10004;
        assert(HasArcholosDialogueScripts() && frame->interactive);
        const auto click = frame->panel.Row(0);
        auto* queuedMouse=InventoryMouse::MouseEvents::active;
        queuedMouse->Inject({click.x+1,click.y+1});
        const int beforeAnswer=nativeHandlers;
        var("INFOMANAGERANSWERPOSSIBLE",1);
        PollChoice();
        assert(nativeHandlers==beforeAnswer && !frame && !PointerActive() && input.enabled);
        queuedMouse->Release();
        PollChoice();
        const auto checkNative = [&] {
            const int textures=nativeTextures, texts=nativeTexts;
            Render();
            assert(!frame && !PointerActive() && input.enabled);
            assert(nativeTextures==textures+1 && nativeTexts==texts+1);
        };
        checkNative();
        const int beforeLeft=nativeLeft, beforeRight=nativeRight, beforeEsc=nativeEsc;
        DispatchInput(MOUSE_BUTTONLEFT);
        DispatchInput(MOUSE_BUTTONRIGHT);
        DispatchInput(KEY_ESCAPE);
        assert(nativeLeft==beforeLeft+1 && nativeRight==beforeRight && nativeEsc==beforeEsc+2);
        PollChoice(); // Native release.
        // Stock ProcessEvents has an inline callback loop, not a DoEvents call.
        PollGetKeyHook.ptr=[](zCInput_Win32*,void*,int,int) { return static_cast<unsigned short>(MOUSE_BUTTONRIGHT); };
        assert(ReadPollKey(&input,nullptr,1,1)==MOUSE_BUTTONRIGHT); // Unrelated read is untouched.
        PollHook.ptr=[](){
            const auto mapped=ReadPollKey(&input,nullptr,1,1);
            assert(mapped==KEY_ESCAPE);
            assert(ReadPollKey(&input,nullptr,1,1)==MOUSE_BUTTONRIGHT);
            InputHook(mapped); // The real poll's inline native callback dispatch.
        };
        // Exclusive device can report held even when Win32 does not.
        deviceRightDown=true;
        PollChoice();
        assert(nativeEsc==beforeEsc+3 && nativeRight==beforeRight);
        PollHook.ptr=[](){assert(ReadPollKey(&input,nullptr,1,1)==0);}; // Held button cannot replay.
        PollChoice();
        assert(nativeEsc==beforeEsc+3);
        deviceRightDown=false;
        PollHook.ptr=[](){};
        PollChoice();
        PollGetKeyHook.ptr=[](zCInput_Win32*,void*,int,int) { return static_cast<unsigned short>(KEY_ESCAPE); };
        PollHook.ptr=[](){
            const auto physical=ReadPollKey(&input,nullptr,1,1);
            assert(physical==KEY_ESCAPE);
            InputHook(physical);
        };
        PollChoice();
        assert(nativeEsc==beforeEsc+4);
        PollHook.ptr=[](){};
        assert(DispatchInput(KEY_RETURN)==1 && nativeHandlers==beforeAnswer+1);
        View().IsDone=0;
        var("INFOMANAGERANSWERPOSSIBLE",0);
        var("INFOMANAGERANSWERMODE",1);
        checkNative();
        var("INFOMANAGERANSWERMODE",0);
        Render(); PollChoice();
        assert(frame && frame->interactive && PointerActive() && nativeHandlers==beforeAnswer+1);

        var("CRAFTINGVIEW_ISOPEN",1,true);
        checkNative();
        var("CRAFTINGVIEW_ISOPEN",0,true);
        Render();
        assert(frame && frame->interactive);

        // Real Archolos preview lifecycle: recipes/wares can vanish on the
        // Back row without ending that native menu or surrendering its input.
        oCInfo preview;
        var("CRAFTINGVIEW_DIALOGMODE",0);
        const auto installPreviewFunction = [](const char* name) {
            parser->symbols[name]={zPAR_TYPE_FUNC,0,0,zPAR_FLAG_CONST,{}};
        };
        installPreviewFunction("CRAFTINGVIEW_UPDATE");
        installPreviewFunction("CRAFTINGVIEW_RESET");
        var("MOBSI_POTIONALCHEMY",4,true);
        var("MOBSI_COOKING",44,true);
        var("MOBSI_SMITHWEAPON",1,true);
        var("MOBSI_BOWMAKING",20,true);
        var("MOBSI_SCROLL_WRITING",25,true);
        var("COOKINGMEALS_MODE",0);
        for (const char* name : {"POTIONALCHEMY_INSTANCE", "SCROLL_WRITING_INSTANCE", "COOKINGMEALS_INSTANCE",
                "BOWMAKING_INSTANCE", "SMITHWEAPON_INSTANCE"}) var(name,-1,true);
        parser->ids["PC_COOKMEAL"]=10101;
        parser->ids["PC_COOKINGMEAL_BACK"]=10102;
        parser->ids["PC_COOKMEAT"]=10103;
        parser->ids["PC_COOKINGPREFS"]=10104;
        var("MOBSI_GARDENPLANTS_01",52,true);
        var("MOBSI_PRAYSHRINE",5,true);
        parser->ids["DIA_ODGAR_IHAVEWEAPON"]=10005;
        parser->ids["DIA_NOB_SELLMEALS"]=10006;
        parser->ids["DIA_BORIS_TRADE_ANIMALSKIN"]=10007;
        parser->ids["DIA_HERSHLIK_IHAVEPOTION"]=10008;
        nativeManager.Mode=Manager::INFO_MGR_MODE_CHOICE;
        nativeManager.Info=&preview;
        const auto heldChoice = frame->panel.Row(0);
        auto* heldMouse = InventoryMouse::MouseEvents::active;
        heldMouse->Inject({heldChoice.x+1,heldChoice.y+1});
        const int beforePreview=nativeHandlers;
        preview.instance=10005;
        var("CRAFTINGVIEW_DIALOGMODE",1);
        PollChoice();
        assert(nativeHandlers==beforePreview && !PointerActive());
        heldMouse->Release();
        PollChoice();
        checkNative(); // Before the first preview.
        var("CRAFTINGVIEW_ISOPEN",1,true);
        checkNative();
        var("CRAFTINGVIEW_ISOPEN",0,true);
        View().Select(1); // Back row closes preview, but is still inside the native list.
        const int arrowsBeforePreview=nativeArrows;
        assert(DispatchInput(KEY_UP)==0 && nativeArrows==arrowsBeforePreview+1 && View().ChoiceSelected==0);
        checkNative();
        for (const auto& [mode,instance] : {std::pair{2,10006},std::pair{4,10007},std::pair{5,10008}}) {
            var("CRAFTINGVIEW_DIALOGMODE",mode);
            preview.instance=instance;
            checkNative();
        }
        preview.instance=0; // A stale flag does not claim another NPC menu.
        Render();
        assert(frame && frame->interactive && PointerActive());
        var("CRAFTINGVIEW_DIALOGMODE",1);
        preview.instance=10005;
        parser->symbols.erase("CRAFTINGVIEW_RESET");
        Render();
        assert(frame && frame->interactive && PointerActive()); // Incomplete capability.
        installPreviewFunction("CRAFTINGVIEW_RESET");

        nativeManager.Npc=&hero;
        hero.mob=&vein;
        nativeManager.Mode=Manager::INFO_MGR_MODE_INFO;
        nativeManager.Info=nullptr;
        // Standard station roots use the custom UI even before the player's
        // first highlight; examine a snapshot of all native rows, not their words.
        var("CRAFTINGVIEW_DIALOGMODE",0);
        for (const int production : {44,4,1,20,25}) {
            var("PLAYER_MOBSI_PRODUCTION",production);
            CollectOptions(&nativeManager,nullptr);
            Render();
            assert(frame && frame->interactive && PointerActive());
        }
        var("PLAYER_MOBSI_PRODUCTION",44);
        nativeManager.Mode=Manager::INFO_MGR_MODE_CHOICE;
        nativeManager.Info=&preview;
        preview.pd.nr=0;
        for (const int info : {10101,10102,10103,10104}) {
            preview.instance=info;
            Render();
            assert(frame && frame->interactive && PointerActive());
        }
        assert(!GameOwnsDialogue());
        var("COOKINGMEALS_INSTANCE",900,true);
        checkNative(); // Do not take away the selected recipe or amount preview.
        var("COOKINGMEALS_INSTANCE",-1,true);
        var("COOKINGMEALS_MODE",1);
        checkNative(); // Category selection is opening the native recipe list.
        var("COOKINGMEALS_MODE",0);
        preview.instance=123456;
        checkNative(); // Unrecognized choice menu at the station.
        preview.instance=10101;
        preview.pd.nr=10217;
        checkNative(); // Even known IDs must not claim a recipe-info quantity list.
        nativeManager.Mode=Manager::INFO_MGR_MODE_INFO;
        nativeManager.Info=nullptr;

        for (const auto& [production,recipe] : {std::pair{44,10200},std::pair{4,10132},
                std::pair{1,10000},std::pair{20,20199},std::pair{25,10347}}) {
            var("PLAYER_MOBSI_PRODUCTION",production);
            options[1].pd.nr=recipe;
            options[2].pd.nr=1; // Low-numbered Back still belongs to the native recipe list.
            CollectOptions(&nativeManager,nullptr);
            View().Select(2);
            var("CRAFTINGVIEW_ISOPEN",0,true);
            checkNative();
            options[1].pd.nr=0;
            CollectOptions(&nativeManager,nullptr);
            Render(); // Rebuilt plain categories after Back: custom pointer is reacquired.
            assert(frame && frame->interactive && PointerActive());
        }

        // Source-shaped bytecode fixture: zeroes and synthetic FNV suffixes,
        // never the shipped game scripts. After Back, the layout stays scoped
        // to the current native generation and to the actual station.
        const auto previousStack=parser->stack;
        std::vector<unsigned char> recipeCode(11100000);
        const auto fingerprint = [&](const Fingerprint& f,std::array<unsigned char,5> bytes) {
            std::copy(bytes.begin(),bytes.end(),recipeCode.begin()+f.offset+f.length-5);
            parser->symbols[f.symbol]={zPAR_TYPE_FUNC,0,f.offset,zPAR_FLAG_CONST,{}};
        };
        parser->stack={recipeCode.data(),static_cast<int>(recipeCode.size())};
        const auto placeRecipe = [&](const RecipeFingerprint& f, int offset, std::array<unsigned char,5> bytes) {
            auto* start = recipeCode.data()+offset;
            std::fill_n(start,f.length,0);
            std::copy(bytes.begin(),bytes.end(),start+f.length-5);
            if (f.ikarusWhile) {
                const std::array<unsigned char,5> callWhile{61,0xce,0x54,0,0}, pushEnd{65,0xd6,0x29,0,0};
                std::copy(callWhile.begin(),callWhile.end(),start+427);
                std::copy(pushEnd.begin(),pushEnd.end(),start+528);
            }
            parser->symbols[f.symbol]={zPAR_TYPE_FUNC,f.parameters,offset,zPAR_FLAG_CONST,{}};
        };
        const auto originalShow = [&] {placeRecipe(recipeScripts[0],recipeScripts[0].offset,{0,187,114,26,143});};
        const auto checkPreviewLayout = [&] {
            assert(frame);
            if (frame->archolosList==ArcholosList::Recipe && frame->panel.abovePreview) {
                assert(frame->recipeCard);
                assert(frame->panel.frame.x == frame->recipeCard->x && frame->panel.frame.w == frame->recipeCard->w);
                assert(frame->panel.frame.Bottom() <= frame->recipeCard->y-6);
            } else assert(frame->panel.frame.y>=*RecipePanelTop());
        };
        const auto installCore = [&](bool alt) {
            const int shift=alt ? 15 : 0;
            if (alt) placeRecipe(recipeScripts[0],recipeScripts[0].offset+shift,{1,222,142,234,98});
            else originalShow();
            const auto body=recipeCode.begin()+recipeScripts[0].offset+shift;
            std::fill(body+325,body+411,0);
            const auto tail=alt ? std::array<unsigned char,5>{0,221,72,146,179} : std::array<unsigned char,5>{0,13,224,126,234};
            std::copy(tail.begin(),tail.end(),body+406);
            assert(std::string_view(recipeCardGeometryScripts[1].symbol)=="VIEWPTR_CREATECENTERPXL");
            placeRecipe(recipeCardGeometryScripts[1],recipeCardGeometryScripts[1].offset,{0,1,172,158,49});
            assert(std::string_view(recipeCardGeometryScripts[2].symbol)=="VIEWPTR_CREATECENTER");
            placeRecipe(recipeCardGeometryScripts[2],recipeCardGeometryScripts[2].offset,{0,113,154,189,48});
            assert(std::string_view(recipeCardGeometryScripts[3].symbol)=="VIEWPTR_CREATE");
            placeRecipe(recipeCardGeometryScripts[3],recipeCardGeometryScripts[3].offset,{1,166,102,124,9});
            assert(std::string_view(recipeCardGeometryScripts[4].symbol)=="_VIEWPTR_CREATEINTOPTR");
            placeRecipe(recipeCardGeometryScripts[4],recipeCardGeometryScripts[4].offset,{0,118,220,212,150});
            placeRecipe(recipeScripts[1],recipeScripts[1].offset,{0,68,13,18,60});
            placeRecipe(recipeScripts[2],recipeScripts[2].offset+shift,
                        alt ? std::array<unsigned char,5>{2,201,216,54,169} : std::array<unsigned char,5>{6,74,1,238,163});
            placeRecipe(recipeScripts[3],recipeScripts[3].offset+shift,
                        alt ? std::array<unsigned char,5>{0,54,42,18,3} : std::array<unsigned char,5>{1,195,83,83,71});
        };
        const auto updateLoop = [&](int shift, bool pair, bool wrong = false) {
            const int offset=recipeScripts[2].offset+shift;
            const auto vmJump = [&](int pc, unsigned char opcode, int to) {
                recipeCode[offset+pc]=opcode;
                for (int i=0; i<4; ++i) recipeCode[offset+pc+1+i]=static_cast<unsigned char>(to>>(i*8));
            };
            vmJump(427,76,offset+533+(wrong ? 1 : 0));
            if (pair) vmJump(528,75,offset+422);
        };
        installCore(false);
        assert(MatchRecipeScript(recipeScripts[2],recipeEither)==recipeOriginal);
        updateLoop(0,false);
        assert(MatchRecipeScript(recipeScripts[2],recipeEither)==0); // Partial rewrite.
        updateLoop(0,true,true);
        assert(MatchRecipeScript(recipeScripts[2],recipeEither)==0); // Wrong branch destination.
        updateLoop(0,true);
        assert(MatchRecipeScript(recipeScripts[2],recipeEither)==recipeOriginal);
        recipeCode[recipeScripts[2].offset+531]^=1;
        assert(MatchRecipeScript(recipeScripts[2],recipeEither)==0); // Wrong back edge.
        updateLoop(0,true);
        ++recipeCode[recipeScripts[2].offset+800];
        assert(MatchRecipeScript(recipeScripts[2],recipeEither)==0); // Changed instruction outside the pair.
        installCore(false);
        parser->stack.stacksize=recipeScripts[2].offset+recipeScripts[2].length-1;
        assert(MatchRecipeScript(recipeScripts[2],recipeEither)==0);
        parser->stack.stacksize=static_cast<int>(recipeCode.size());
        updateLoop(0,true); // Normalized by native CraftingView before the user enters the list.
        fingerprint(cookingBack[0].action,{0,71,236,85,128});
        fingerprint(scrollBack[0].action,{0,144,109,138,209});
        fingerprint(recipeStations[1].amount,{2,94,74,7,230});
        fingerprint(recipeStations[0].amount,{0,133,163,54,251});
        fingerprint(adanosPrayer,{0,103,88,179,76});
        nativeManager.Mode=Manager::INFO_MGR_MODE_INFO;
        nativeManager.Info=nullptr;
        var("CRAFTINGVIEW_DIALOGMODE",0);
        const auto savedOptions=std::array{options[0],options[1],options[2]};
        for (const int which : {0,1}) {
            const auto& station=recipeStations[which];
            const auto& back=station.back.front();
            var("PLAYER_MOBSI_PRODUCTION",which==0 ? 44 : 25);
            var(station.category,1,which==1); // Actual DAT flags: only SCROLLWRITING_MODE is const.
            parser->ids[back.instance]=10102+which;
            parser->ids[back.action.symbol]=10200+which;
            options[0].instance=10102+which;
            options[0].pd.information=10200+which;
            options[0].pd.nr=back.order;
            options[1].pd.nr=which==0 ? station.first : 10302; // Real Heal Light Wounds row.
            options[2].pd.nr=which==0 ? station.first+1 : 10303;
            var("CRAFTINGVIEW_ISOPEN",0,true); // Back row still reserves the same space.
            CollectOptions(&nativeManager,nullptr);
            View().Select(0);
            Render();
            assert(frame && frame->interactive && frame->archolosList==ArcholosList::Recipe);
            checkPreviewLayout();
            assert(frame->panel.abovePreview);
            var(station.category,1,which!=1);
            checkNative(); // Foreign category flags must not be accepted.
            if (which==1) {
                var(station.category,2,true);
                checkNative(); // No other scroll category is supported.
            }
            var(station.category,1,which==1);
            Render();
            assert(frame && frame->interactive && frame->archolosList==ArcholosList::Recipe);
            const int count=nativeHandlers;
            const auto recipe=frame->panel.Row(1);
            cursor={recipe.x+5,recipe.y+2};
            PollChoice();
            assert(View().ChoiceSelected==1 && nativeHandlers==count);
            var("CRAFTINGVIEW_ISOPEN",1,true); // Native card must not reclaim the list when it becomes visible.
            Render();
            assert(frame && frame->interactive);
            assert(DispatchInput(KEY_UP)==FALSE && View().ChoiceSelected==0);
            PollChoice(); // Stationary mouse does not override native keyboard selection.
            assert(View().ChoiceSelected==0 && nativeHandlers==count);
            ClickAt(recipe);
            assert(View().ChoiceSelected==1 && nativeHandlers==count+1 && View().confirmedKey==MOUSE_BUTTONLEFT);
            ResetHandoff();
            View().IsDone=0;
            var("CRAFTINGVIEW_ISOPEN",0,true);
            if (which==1) {
                // Incomplete C_INFO capture is still verified by the native
                // Heal Light Wounds card and SCROLLRECIPEINSTANCE[2].
                const auto* name="RECIPE_ITSC_LIGHTHEAL";
                parser->ids[name]=67778;
                parser->ids["C_RECIPE"]=57990;
                parser->symbols[name]={zPAR_TYPE_INSTANCE,0,0,zPAR_FLAG_CONST,{}, {},57990};
                parser->symbols["SCROLLRECIPEINSTANCE"]={zPAR_TYPE_INT,48,0,0,{},std::vector<int>(48)};
                parser->symbols["SCROLLRECIPEINSTANCE"].ints[2]=67778;
                CollectOptions(&nativeManager,nullptr);
                View().Select(1);
                bindings.clear();
                var("CRAFTINGVIEW_ISOPEN",1,true);
                var("CRAFTINGVIEW_DLG",0x456789,true);
                var("CRAFTINGVIEWLASTCHOICE",1,true);
                var("CV_CURRENTMODE",1,true);
                var("CV_CURRENTITEM",67778,true);
                Render();
                assert(frame && frame->interactive && recipeProof && frame->archolosList==ArcholosList::Recipe);
                // The native recipe's amount screen uses the selected typed
                // C_INFO and the original table's recipe identity.
                nativeManager.Mode=Manager::INFO_MGR_MODE_CHOICE;
                nativeManager.Info=&preview;
                preview.instance=79601; preview.pd.nr=10302;
                var("SCROLL_WRITING_INFO",79601,true);
                var("SCROLL_WRITING_INSTANCE",67778,true);
                Render();
                assert(frame && frame->archolosList==ArcholosList::Recipe);
                var("SCROLL_WRITING_INFO",79602,true);
                checkNative(); // Wrong quantity owner remains native.
                nativeManager.Mode=Manager::INFO_MGR_MODE_INFO;
                nativeManager.Info=nullptr;
                var("SCROLL_WRITING_INFO",-1,true);
                var("SCROLL_WRITING_INSTANCE",-1,true);
                var("CRAFTINGVIEW_ISOPEN",0,true);
                var("CRAFTINGVIEW_DLG",0,true);
            }
            var(station.category,0,which==1);
            assert(ArcholosListOverlay()==ArcholosList::None);
        }

        // Actual route: PC_COOKMEAL_INFO ('Prepare a meal') offers PC_COOKMEAL_ALL;
        // it sets category 1 and refreshes the manufactured counts before INFO rows.
        fingerprint({"PC_COOKMEAL_ALL",2900707,42,0x854e93e2u},{0,9,70,191,181});
        parser->ids["PC_COOKMEAL_ALL"]=81247;
        parser->ids["RECIPE_SCAVENGERSHASHLIK"]=63809;
        parser->ids["C_RECIPE"]=57990;
        parser->symbols["RECIPE_SCAVENGERSHASHLIK"]={zPAR_TYPE_INSTANCE,0,0,zPAR_FLAG_CONST,{}, {},57990};
        parser->symbols["MEALRECIPEINSTANCE"]={zPAR_TYPE_INT,63,0,0,{},std::vector<int>(63)};
        parser->symbols["MEALRECIPEINSTANCE"].ints[5]=63809;
        var("PLAYER_MOBSI_PRODUCTION",44);
        var("CRAFTINGVIEW_DIALOGMODE",0);
        var("COOKINGMEALS_MODE",0);
        var("COOKINGMEALS_INSTANCE",-1,true);
        nativeManager.Mode=Manager::INFO_MGR_MODE_CHOICE;
        nativeManager.Info=&preview;
        preview.instance=10101; // PC_COOKMEAL, category selection itself is ordinary custom.
        preview.pd.nr=0;
        Render();
        assert(frame && frame->interactive && frame->archolosList==ArcholosList::None);
        const auto sourceOptions=std::array{options[0],options[1],options[2]};
        nativeManager.Mode=Manager::INFO_MGR_MODE_INFO;
        nativeManager.Info=nullptr;
        var("COOKINGMEALS_MODE",1);
        options[0].instance=parser->ids[cookingBack[0].instance];
        options[0].pd.information=parser->ids[cookingBack[0].action.symbol];
        options[0].pd.nr=1;
        options[0].pd.description=zSTRING("BACK");
        options[1].pd.nr=10205;
        options[1].pd.description=zSTRING("Scavenger and pumpkin shashlik. (Produced: 0)");
        options[2].pd.nr=10208;
        options[2].pd.description=zSTRING("Mushroom cutlet. (Produced: 0)");
        const int baseFontHeight=font.height;
        font.height=17;
        CollectOptions(&nativeManager,nullptr);
        View().Select(0);
        bindings.clear(); // No current complete collection; user just selected 'All dishes'.
        var("CRAFTINGVIEW_ISOPEN",0,true);
        var("CRAFTINGVIEW_DLG",0,true);
        var("CRAFTINGVIEWLASTCHOICE",-1,true); // Native StartSelection/reset, never forced by our adapter.
        var("CV_CURRENTMODE",1,true);
        var("CV_CURRENTITEM",63809,true);
        checkNative();
        View().Select(1); // Native down-arrow opens the card on the shashlik.
        var("CRAFTINGVIEW_ISOPEN",1,true);
        var("CRAFTINGVIEW_DLG",0x456789,true);
        var("CRAFTINGVIEWLASTCHOICE",0,true);
        checkNative(); // Stale thumbnail for a different native row.
        var("CRAFTINGVIEWLASTCHOICE",1,true);
        var("CV_CURRENTMODE",0,true);
        checkNative(); // A weapons card does not prove a cooking list.
        var("CV_CURRENTMODE",1,true);
        parser->symbols["RECIPE_SCAVENGERSHASHLIK"].base=1;
        checkNative(); // Wrong Daedalus class.
        parser->symbols["RECIPE_SCAVENGERSHASHLIK"].base=57990;
        parser->symbols["MEALRECIPEINSTANCE"].ints[5]=0;
        checkNative(); // Recipe absent from this station's actual table.
        parser->symbols["MEALRECIPEINSTANCE"].ints[5]=63809;
        const int baseW=screen->psizex,baseH=screen->psizey;
        for (const auto& [w,h] : {std::pair{1481,948},std::pair{1663,996}}) {
            screen->psizex=w;
            screen->psizey=h;
            Render();
            assert(recipeProof && frame && frame->interactive);
            checkPreviewLayout();
        }
        // Native Back hides the card. The same list remains styled, and
        // hovering changes native selection without committing the recipe.
        screen->psizex=baseW;
        screen->psizey=baseH;
        Render(); // Mock Win32 input uses a 1920x1080 client rectangle.
        const auto backRect=frame->panel.Row(0);
        const int preBack=nativeHandlers;
        cursor={backRect.x+3,backRect.y+1};
        PollChoice();
        assert(View().ChoiceSelected==0 && nativeHandlers==preBack);
        var("CRAFTINGVIEW_ISOPEN",0,true);
        var("CRAFTINGVIEW_DLG",0,true);
        var("CRAFTINGVIEWLASTCHOICE",0,true);
        Render();
        assert(frame && frame->interactive && recipeProof);
        auto* originalView=nativeManager.DlgChoice;
        nativeManager.DlgChoice=&views[1];
        views[1].Choices=originalView->Choices;
        views[1].ListTextLines=originalView->ListTextLines;
        views[1].HasOpened=1;
        views[1].HasClosed=0;
        views[1].IsDone=0;
        checkNative(); // Identical displayed rows on another native view.
        nativeManager.DlgChoice=originalView;
        var("CRAFTINGVIEW_ISOPEN",1,true);
        var("CRAFTINGVIEW_DLG",0x456789,true);
        View().Select(1);
        var("CRAFTINGVIEWLASTCHOICE",1,true);
        Render();
        assert(recipeProof && frame);
        // Same live cooking route in the audited relocated Russian profile.
        // Partial/mixed profiles must not yield to our UI, even with a real card.
        installCore(true);
        assert(MatchRecipeScript(recipeScripts[2],recipeEither)==recipeAlternate);
        updateLoop(15,true);
        assert(MatchRecipeScript(recipeScripts[2],recipeEither)==recipeAlternate);
        originalShow();
        checkNative();
        installCore(true);
        updateLoop(15,true);
        Render();
        assert(recipeProof && frame && frame->interactive && frame->archolosList==ArcholosList::Recipe);
        installCore(false);
        updateLoop(0,true);
        ++choiceGeneration;
        var("CRAFTINGVIEW_ISOPEN",0,true);
        checkNative(); // Same pointer, different generation still requires new proof.

        // A reliable conflicting row takes priority over an open thumbnail,
        // even if the remaining C_INFO capture is incomplete.
        View().Select(1);
        var("CRAFTINGVIEW_ISOPEN",1,true);
        var("CRAFTINGVIEW_DLG",0x456789,true);
        CollectOptions(&nativeManager,nullptr);
        bindings.pop_back();
        bindings[0].action=9042;
        checkNative();
        bindings.clear();
        collector=&nativeManager;
        assert(ArcholosListOverlay()==ArcholosList::None);
        collector=nullptr;
        screen->psizex=baseW;
        screen->psizey=baseH;
        font.height=baseFontHeight;
        var("CRAFTINGVIEW_ISOPEN",0,true);
        var("CRAFTINGVIEW_DLG",0,true);

        // Separate stock recipe visibility preferences: native LMB selects
        // the toggle action for its actual row, never crafts an item.
        fingerprint(cookingPrefsEntry,{0,2,218,100,175});
        fingerprint(cookingPrefsBack[0].action,{2,52,96,230,100});
        parser->ids[cookingPrefsBack[0].instance]=80872;
        parser->ids[cookingPrefsBack[0].action.symbol]=80935;
        options[0].instance=80872;
        options[0].pd.information=80935;
        options[0].pd.nr=199;
        options[1].pd.description=zSTRING("Scavenger and pumpkin shashlik | YES");
        var("CRAFTINGVIEW_DIALOGMODE",3);
        var("COOKINGMEALS_MODE",8);
        CollectOptions(&nativeManager,nullptr);
        View().Select(0);
        Render();
        assert(frame && frame->interactive && frame->archolosList==ArcholosList::Recipe);
        const int preToggle=nativeHandlers;
        ClickAt(frame->panel.Row(1));
        assert(View().ChoiceSelected==1 && View().confirmedKey==MOUSE_BUTTONLEFT && nativeHandlers==preToggle+1);
        ResetHandoff();
        View().IsDone=0;
        var("CRAFTINGVIEW_DIALOGMODE",0);
        std::copy(sourceOptions.begin(),sourceOptions.end(),options);
        // Amount dialog remains backed by the same native card and commands.
        var("PLAYER_MOBSI_PRODUCTION",44);
        var("COOKINGMEALS_MODE",1);
        var("COOKINGMEALS_INFO",701,true);
        var("COOKINGMEALS_INSTANCE",702,true);
        nativeManager.Mode=Manager::INFO_MGR_MODE_CHOICE;
        nativeManager.Info=&preview;
        preview.instance=701;
        preview.pd.nr=10207;
        installCore(true);
        updateLoop(15,true);
        checkNative(); // An original-only amount handler cannot serve the alternate suite.
        const auto& amount=recipeStations[0].amount;
        placeRecipe(amount,amount.offset+15,{2,63,137,76,8});
        Render();
        assert(frame && frame->archolosList==ArcholosList::Recipe);
        installCore(false);
        updateLoop(0,true);
        placeRecipe(amount,amount.offset,{0,133,163,54,251});
        Render();
        assert(frame && frame->archolosList==ArcholosList::Recipe);
        const auto expectedTop=RecipePanelTop();
        const int beforeW=screen->psizex,beforeH=screen->psizey;
        for (const auto& [width,height] : {std::pair{1476,983},std::pair{1280,720},std::pair{2560,1440}}) {
            screen->psizex=width;
            screen->psizey=height;
            Render();
            checkPreviewLayout();
        }
        screen->psizex=640; screen->psizey=360;
        Render(); // No safe vertical fit under an oversized stock card.
        assert(!frame && !PointerActive());
        screen->psizex=beforeW; screen->psizey=beforeH;
        Render();

        assert(frame && frame->previewTop==expectedTop && frame->panel.abovePreview && frame->recipeCard);
        const auto box=*frame->recipeCard;
        const std::vector<std::string> longRecipeList{
            "Back","Scavenger skewer with pumpkin","Boiled eggs","Forest berry juice",
            "Beef in cider","Stew with mushrooms","Mutton with herbs","Smoked fish",
            "Baked bread","Mushroom soup","Bread with cheese","Porridge with honey"
        };
        const auto measureMock=[](std::string_view text){return static_cast<int>(text.size())*9;};
        auto tall=BuildPanel(1920,1080,17,longRecipeList,-1,measureMock,0,0,*expectedTop,box);
        assert(tall && tall->abovePreview && tall->capacity>=10 && tall->frame.Bottom()<=box.y-6);
        assert(tall->Hit({tall->Row(8).x+3,tall->Row(8).y+1})==8);
        assert(!BuildPanel(1920,1080,17,longRecipeList,-1,measureMock,box.y,0,*expectedTop,box));
        assert(!NativePreviewCardBounds(640,360,1000)); // Small viewport preserves the old fallback.
        assert(!NativePreviewCardBounds(1920,1080,8192)); // Oversized stock card.

        // The script's int is compared with the real live view; no conversion
        // is used to dereference it. Draw-time tint is completely restored.
        zCView card;
        card.backTex=&card;
        card.pposx=box.x; card.pposy=box.y; card.psizex=box.w; card.psizey=box.h;
        card.color=Ink(0xffccbbaau); card.alpha=173; card.alphafunc=4;
        const auto cardSkinHandle=static_cast<int>(static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(&card)));
        var("CRAFTINGVIEW_DLG",cardSkinHandle,true);
        var("CRAFTINGVIEW_RENDERDLG",1,true);
        var("CRAFTINGVIEW_ISOPEN",1,true);
        var("CRAFTINGVIEWLASTCHOICE",0,true);
        View().Select(1);
        Render();
        assert(frame && frame->selected==1 && RecipeDisplayedSelection(*frame)==0);
        const bool previousRendering=rendering;
        rendering=true;
        const auto* oldColorTexture=ui->visuals->color.backTex;
        assert(VerifiedRecipeCardView(&card));
        PaintSpeechFrame(&card,nullptr);
        assert(lastNativeViewTexture==oldColorTexture && card.backTex==&card);
        assert(card.color.dword==0xffccbbaau && card.alpha==173 && card.alphafunc==4);
        assert(card.pposx==box.x && card.pposy==box.y && card.psizex==box.w && card.psizey==box.h);
        card.pposx+=7;
        assert(!VerifiedRecipeCardView(&card));
        PaintSpeechFrame(&card,nullptr);
        assert(lastNativeViewTexture==&card);
        card.pposx-=7;
        var("CRAFTINGVIEW_DLG",1,true);
        assert(!VerifiedRecipeCardView(&card));
        rendering=previousRendering;
        var("CRAFTINGVIEW_ISOPEN",0,true);
        var("CRAFTINGVIEW_DLG",0,true);
        var("CRAFTINGVIEW_RENDERDLG",0,true);
        assert(RecipeDisplayedSelection(*frame)==1);

        // A modified renderer factory downgrades to the verified old list.
        recipeCode[recipeCardGeometryScripts[1].offset]^=1;
        Render();
        assert(frame && !frame->panel.abovePreview && frame->panel.frame.y>=*expectedTop);
        recipeCode[recipeCardGeometryScripts[1].offset]^=1;
        Render();
        assert(frame && frame->panel.abovePreview);

        // Synthetic exact literal and fingerprint pair exercise the real lease,
        // never any stock game bytecode beyond the 13-byte cache reset shape.
        const auto installLayoutOperand=[&](bool alt) {
            installCore(alt);
            auto* show=recipeCode.data()+recipeScripts[0].offset+(alt?15:0);
            show[recipeDivisorOpcode]=64;
            std::copy(std::begin(oldRecipeDivisor),std::end(oldRecipeDivisor),show+recipeDivisorOperand);
            const auto tail=alt?std::array<unsigned char,5>{3,14,5,11,56}
                : std::array<unsigned char,5>{0,206,150,71,59};
            std::copy(tail.begin(),tail.end(),show+320);
            const std::array<unsigned char,13> resetCode{0x40,1,0,0,0,0x1f,0x41,0xde,0x4c,2,0,9,0x3c};
            const int resetOffset=recipeCardReset.offset+(alt?15:0);
            std::copy(resetCode.begin(),resetCode.end(),recipeCode.begin()+resetOffset);
            parser->symbols[recipeCardReset.symbol]={zPAR_TYPE_FUNC,0,resetOffset,zPAR_FLAG_CONST,{}};
            return show;
        };
        auto* body=installLayoutOperand(false);
        var("CRAFTINGVIEWLASTCHOICE",1,true);
        const auto beforeSelected=View().ChoiceSelected;
        recipeTestVmIdle=false;
        SyncRecipeLayout();
        assert(!recipeLayoutLease && body[recipeDivisorOperand]==4);
        recipeTestVmIdle=true;
        SyncRecipeLayout(); Render();
        assert(recipeLayoutLease && body[recipeDivisorOperand]==254);
        assert(frame && frame->panel.belowPreview && frame->recipeCard);
        assert(frame->panel.frame.y>=frame->recipeCard->Bottom()+6);
        for (const auto& [w,h] : {std::pair{1090,662},std::pair{1456,936},std::pair{1920,1080},std::pair{2560,1440}}) {
            screen->psizex=w; screen->psizey=h; Render();
            assert(recipeLayoutLease && frame && frame->panel.belowPreview && frame->recipeCard);
            assert(frame->panel.frame.y>=frame->recipeCard->Bottom()+6 && frame->panel.frame.Bottom()<=h);
            const auto moved=NativePreviewCardBounds(w,h,ogame->hpBar->vsizex,true);
            assert(moved && *moved==*frame->recipeCard);
            auto many=BuildPanel(w,h,17,longRecipeList,-1,measureMock,0,0,0,moved,true);
            assert(many && many->capacity>=6 && many->frame.y==moved->Bottom()+6);
            const auto row=many->Row(4);
            assert(many->Hit({row.x+3,row.y+1})==4);
        }
        screen->psizex=beforeW; screen->psizey=beforeH; Render();
        const auto moved=*frame->recipeCard;
        card.pposx=moved.x;card.pposy=moved.y;card.psizex=moved.w;card.psizey=moved.h;
        var("CRAFTINGVIEW_DLG",cardSkinHandle,true);
        var("CRAFTINGVIEW_ISOPEN",1,true);
        var("CRAFTINGVIEW_RENDERDLG",1,true);
        var("CRAFTINGVIEWLASTCHOICE",beforeSelected,true);
        rendering=true;ObserveRelocatedRecipeCard(&card);rendering=false;
        Render();
        assert(recipeLayoutLease->observed && frame && frame->panel.belowPreview);
        const auto escCount=nativeEsc;
        auto* recipeMouse=InventoryMouse::MouseEvents::active;
        recipeMouse->InjectRight(cursor);
        PollGetKeyHook.ptr=[](zCInput_Win32*,void*,int,int){return static_cast<unsigned short>(0);};
        PollHook.ptr=[](){const auto key=ReadPollKey(&input,nullptr,1,1);if(key)InputHook(key);};
        PollChoice();recipeMouse->ReleaseRight(); PollChoice();Render();
        assert(nativeEsc==escCount+1 && frame && frame->interactive && handoff.OwnsUI() && frame->panel.belowPreview);
        PollHook.ptr=[](){};
        focus=false; PollChoice();Tick();Render();
        assert(recipeLayoutLease && !PointerActive() && handoff.OwnsUI());
        focus=true;Tick();Render();PollChoice();
        assert(recipeLayoutLease && frame && frame->interactive && PointerActive() && View().ChoiceSelected==beforeSelected);
        ReleaseRecipeLayout(true);
        assert(!recipeLayoutLease && body[recipeDivisorOperand]==4 && ScriptInt("CRAFTINGVIEWLASTCHOICE",true)==-1);
        var("CRAFTINGVIEW_ISOPEN",0,true);var("CRAFTINGVIEW_DLG",0,true);var("CRAFTINGVIEW_RENDERDLG",0,true);
        installCore(false); Render();

        // An unknown recipe card script must leave the entire screen native.
        recipeCode[recipeScripts[0].offset]^=1;
        checkNative();
        recipeCode[recipeScripts[0].offset]^=1;
        var("COOKINGMEALS_MODE",0);
        var("COOKINGMEALS_INSTANCE",-1,true);
        var("MOBSI_PRAY_ADANOS",43,true);
        var("PLAYER_MOBSI_PRODUCTION",43);
        var("CRAFTINGVIEW_DIALOGMODE",6);
        parser->ids["PC_PRAY_ADANOS_PRAY"]=703;
        parser->ids[adanosPrayer.symbol]=704;
        preview.instance=703;
        preview.pd.information=704;
        preview.pd.nr=0;
        checkNative(); // The old unverified shortcut must never grab a native prayer.
        preview.instance=705;
        checkNative(); // Unknown nested/robe/quest route stays native.

        // Actual Archolos 2.0.1 altar routes: all four ordinary Innos
        // rows in the reported screenshot, its hardcore variant, and the
        // verified ordinary Beliar/Adanos root, prayer and Vision routes.
        struct PrayerFixture { const char* symbol; std::array<unsigned char,5> stock, alternate; };
        constexpr PrayerFixture prayerFixtures[]{
            {"PC_PRAY_SUMMONSTATS_CHECK_INFO", {1,253,168,247,191}, {1,108,39,4,92}},
            {"PC_PRAYSHRINE_PRAY_INFO", {3,76,215,247,122}, {0,182,138,37,39}},
            {"PC_PRAYSHRINE_SPELLSCOSTHEALTH_LEARN_INFO", {0,72,225,242,152}, {2,68,205,132,164}},
            {"PC_PRAYSHRINE_SPELLSCOSTHEALTH_ON_INFO", {3,80,159,200,147}, {3,80,159,200,147}},
            {"PC_PRAYSHRINE_SPELLSCOSTHEALTH_OFF_INFO", {2,75,172,97,228}, {2,75,172,97,228}},
            {"PC_PRAYSHRINE_END_INFO", {3,90,172,149,162}, {3,90,172,149,162}},
            {"PC_PRAYIDOL_PRAYIDOL_INFO", {1,105,93,104,157}, {2,140,232,211,102}},
            {"PC_PRAYIDOL_MINIMALDAMAGE_INFO", {0,163,112,159,6}, {0,6,60,102,7}},
            {"PC_PRAYIDOL_END_INFO", {2,156,200,42,88}, {2,156,200,42,88}},
            {"PC_PRAY_ADANOS_END_INFO", {3,7,148,129,154}, {3,7,148,129,154}},
            {"PRAYSHRINE_S1", {2,13,35,130,113}, {2,239,236,7,5}},
            {"PRAYIDOL_S1", {0,158,194,41,165}, {0,13,246,88,197}},
            {"PRAY_ADANOS_S1", {0,208,83,118,152}, {2,16,247,9,204}},
            {"PC_PRAY_ADANOS_PRAY_INFO", {0,103,88,179,76}, {2,1,182,65,144}},
            {"PC_PRAY_ADANOS_CHANGEARMOR_ADANOS_ONETIME_INFO", {0,141,3,2,61}, {2,119,82,146,104}},
            {"PC_PRAY_ADANOS_CHANGEARMOR_ADANOS_INFO", {3,12,51,5,37}, {2,137,208,57,116}},
            {"PC_PRAY_ADANOS_CHANGEARMOR_NORMAL_INFO", {2,4,187,49,133}, {3,43,60,135,0}},
            {"PC_PRAY_ADANOS_MANAPERLEVEL_INFO", {3,122,224,41,207}, {2,18,3,24,139}},
            {"PC_PRAY_ADANOS_PEACEKEEPER_INFO", {1,47,15,52,35}, {0,143,93,227,37}},
            {"PC_PRAY_ADANOS_MG102_SECRET_INFO", {0,232,14,41,151}, {0,232,14,41,151}},
            {"PC_PRAY_ADANOS_MG104_VOW_INFO", {3,5,136,38,30}, {0,102,189,65,156}},
            {"PC_PRAY_ADANOS_PRAY_BACK", {2,41,169,210,137}, {2,41,169,210,137}},
            {"PC_PRAY_ADANOS_PRAY_NOPAY", {1,9,30,98,221}, {1,175,124,56,110}},
            {"PC_PRAY_SUMMONSTATS_CHECK_BACK", {2,87,101,208,122}, {2,87,101,208,122}},
            {"PC_PRAY_SUMMONSTATS_CHECK_WOLF", {1,15,95,193,187}, {1,248,85,11,211}},
        };
        const auto installPrayer = [&](const PrayerScript& script, bool alternate) {
            const auto it=std::find_if(std::begin(prayerFixtures),std::end(prayerFixtures),[&](const PrayerFixture& f) {
                return std::string_view(f.symbol)==script.original.symbol;
            });
            assert(it!=std::end(prayerFixtures));
            auto original=script.original;
            if (alternate) original.offset+=15;
            std::fill_n(recipeCode.begin()+original.offset,original.length,0);
            fingerprint(original,alternate ? it->alternate : it->stock);
        };
        const auto row = [&](int i, const PrayerEntry& entry, const char* label) {
            auto& info=options[i];
            info.instance=12000+i;
            info.pd.information=13000+i;
            info.pd.nr=entry.order;
            info.pd.description=zSTRING(label);
            parser->ids[entry.instance]=info.instance;
            parser->ids[entry.action.original.symbol]=info.pd.information;
        };
        for (const bool alternate : {false,true}) for (int deity=0;deity<3;++deity) {
            const auto& station=prayerStations[deity];
            if (deity==2) {
                installCore(alternate);
                placeRecipe(adanosCardLookup,adanosCardLookup.offset+(alternate?15:0),
                    alternate?std::array<unsigned char,5>{2,213,43,82,105}:std::array<unsigned char,5>{0,55,243,228,251});
            }
            const int production=deity==0 ? 5 : deity==1 ? 7 : 43;
            var(station.production,production,true);
            var("PLAYER_MOBSI_PRODUCTION",production);
            var("CRAFTINGVIEW_ISOPEN",0,true);
            installPrayer(station.start,alternate);
            for (const auto& entry : station.entries) installPrayer(entry.action,alternate);
            optionCount=4;
            nativeManager.Mode=Manager::INFO_MGR_MODE_INFO;
            nativeManager.Info=nullptr;
            row(0,station.entries.front(),"Pray.");
            if (optionCount==4) row(1,station.entries[alternate && deity==0 ? 2 : 1],
                                   alternate ? "Gift: hardcore" : "Gift");
            row(optionCount-2,prayerVision,"Pray for a vision to be sent down.");
            row(optionCount-1,station.entries.back(),"END");
            const auto oldBye=nativeManager.IndexBye;
            nativeManager.IndexBye=optionCount-1;
            CollectOptions(&nativeManager,nullptr);
            View().Select(0);
            Render();
            assert(frame && frame->interactive && frame->archolosList==(deity==2?ArcholosList::PrayerPreview:ArcholosList::Prayer));
            if (deity==0 && !alternate) {
                const int before=nativeHandlers;
                ClickAt(frame->panel.Row(1));
                assert(nativeHandlers==before+1 && View().confirmedKey==MOUSE_BUTTONLEFT);
                View().IsDone=0;
                ResetHandoff();
            }

            // A real Adanos robe/buff card stays native but its verified root
            // uses the expanded list. Only native row selection changes on hover.
            if (deity==2) {
                const auto& robe=station.entries[3]; // one-time blessing, exact stock action
                assert(robe.order==500);
                row(1,robe,"Bless robe");
                CollectOptions(&nativeManager,nullptr);View().Select(1);Render();
                assert(frame && frame->interactive && frame->archolosList==ArcholosList::PrayerPreview);
                parser->ids["C_ITEM"]=150001;parser->ids["ITAR_MAGE_ADANOS"]=63050;
                auto& item=parser->symbols["ITAR_MAGE_ADANOS"];item.type=zPAR_TYPE_INSTANCE;item.base=150001;
                var("CV_CURRENTMODE",2,true);var("CV_CURRENTITEM",63050,true);
                var("CRAFTINGVIEW_DLG",cardSkinHandle,true);var("CRAFTINGVIEW_ISOPEN",1,true);
                var("CRAFTINGVIEWLASTCHOICE",1,true);
                cursor={0,0};Render();
                assert(frame && frame->interactive && frame->archolosList==ArcholosList::PrayerPreview);
                const int before=nativeHandlers;
                const auto target=frame->panel.Row(0);
                cursor={target.x+2,target.y+2};PollChoice();
                assert(View().ChoiceSelected==0 && nativeHandlers==before);
                var("CV_CURRENTITEM",111111,true);checkNative(); // foreign card
                var("CV_CURRENTITEM",63050,true);Render();assert(frame && frame->interactive);
                var("CV_CURRENTMODE",1,true);checkNative(); // foreign mode
                var("CRAFTINGVIEW_ISOPEN",0,true);var("CRAFTINGVIEW_DLG",0,true);
                row(1,station.entries[1],"Gift");CollectOptions(&nativeManager,nullptr);Render();
                assert(frame && frame->interactive && frame->archolosList==ArcholosList::PrayerPreview);
            }
            // Contradictory/foreign preview must remain native.
            var("CRAFTINGVIEW_ISOPEN",1,true);
            checkNative();
            var("CRAFTINGVIEW_ISOPEN",0,true);
            ++options[0].pd.information;
            CollectOptions(&nativeManager,nullptr);
            checkNative();
            --options[0].pd.information;
            CollectOptions(&nativeManager,nullptr);
            ++choiceGeneration;
            checkNative();
            CollectOptions(&nativeManager,nullptr);
            ++options[0].instance; // Unknown/mage/armor entry.
            CollectOptions(&nativeManager,nullptr);
            checkNative();
            --options[0].instance;

            // Recollect a valid root after the contradictory fixture.
            CollectOptions(&nativeManager,nullptr);Render();
            assert(frame && frame->interactive);
            for (auto* sub : {&options[0],&options[optionCount-2]}) {
                nativeManager.Mode=Manager::INFO_MGR_MODE_CHOICE;
                nativeManager.Info=sub;
                std::array<oCInfoChoice,2> pc{};
                std::array<NativeChoiceNode,2> pn{};
                std::array<NativeLine,2> pr{};
                if (deity==2) {
                    const auto choices=sub==&options[0]?std::span<const PrayerScript>(adanosPrayerChoices):std::span<const PrayerScript>(adanosVisionChoices);
                    View().ListTextLines.clear(); View().Choices=2;View().ChoiceSelected=0;
                    for (int i=0;i<2;++i) {
                        installPrayer(choices[i],alternate);
                        const int id=149000+i;
                        parser->ids[choices[i].original.symbol]=id;
                        pc[i]={zSTRING(i?"Pray or vision":"Back"),id};
                        pn[i]={&pc[i],i==0?&pn[1]:nullptr};
                        pr[i].Text=pc[i].Text; View().ListTextLines.push_back(&pr[i]);
                    }
                    sub->listChoices.next=&pn[0];
                    ++choiceGeneration;
                }
                Render();
                assert(frame && frame->interactive && frame->archolosList==ArcholosList::Prayer);
                if (deity==2) {
                    const auto previousHandlers=nativeHandlers;
                    nativeManager.IsWaitingForScript=1;
                    checkNative(); // Executing/transitioning prayer owns native input.
                    assert(!CurrentDialogueEscapeTarget() && nativeHandlers==previousHandlers);
                    nativeManager.IsWaitingForScript=0;
                    Render();assert(frame && frame->interactive && PointerActive());
                    // One real keyboard-style confirmation of the already selected row.
                    ClickAt(frame->panel.Row(1));
                    assert(nativeHandlers==previousHandlers+1 && View().confirmedKey==KEY_RETURN);
                    View().IsDone=0;ResetHandoff();
                    ++pc[1].Function;checkNative(); // contradictory callback, same text
                    --pc[1].Function;
                    Render();assert(frame && frame->interactive);
                }
                var("POTIONALCHEMY_INSTANCE",1,true);
                checkNative();
                var("POTIONALCHEMY_INSTANCE",-1,true);
                if (deity==2) {
                    sub->listChoices.next=nullptr;
                    nativeManager.Mode=Manager::INFO_MGR_MODE_INFO;nativeManager.Info=nullptr;
                    CollectOptions(&nativeManager,nullptr);Render();
                }
            }
            nativeManager.IndexBye=oldBye;
        }
        // Native rune creation and upgrade: separate categories, direct
        // exact one-item callback; no artificial amount selection.
        var("MOBSI_BUFFRUNE",10,true);var("PLAYER_MOBSI_PRODUCTION",10);
        var("CRAFTINGVIEW_DIALOGMODE",0);var("MAKERUNE_INSTANCE",-1,true);
        var("MAKERUNE_INFO",-1,true);
        parser->ids["MAKERUNE_INSTANCE"]=79767;
        parser->ids["C_RECIPE"]=151000;parser->ids["C_INFO"]=151001;
        for (const bool alt:{false,true}) for (int tier=1;tier<=2;++tier) {
            installCore(alt);
            const int shift=alt?15:0;
            const auto& station=recipeStations[4+tier];
            placeRecipe(runeMakerStart,runeMakerStart.offset+shift,alt?std::array<unsigned char,5>{1,75,6,90,35}:std::array<unsigned char,5>{0,227,193,30,66});
            placeRecipe(runeMakerAmount,runeMakerAmount.offset+shift,alt?std::array<unsigned char,5>{1,48,224,57,214}:std::array<unsigned char,5>{1,104,202,52,195});
            const auto& back=station.back.front();
            placeRecipe(back.action,back.action.offset+shift,{2,2,19,23,39});
            var("MAKERUNE_MODE",tier,true);
            const int item=67161+tier-1;
            parser->ids["TEST_RUNE_RECIPE"]=item;
            auto& recipe=parser->symbols["TEST_RUNE_RECIPE"];
            recipe.type=zPAR_TYPE_INSTANCE;recipe.base=151000;
            auto& table=parser->symbols[station.table];table={zPAR_TYPE_INT,station.tableSize,0,0,{}};
            table.ints.assign(station.tableSize,0);table.ints[0]=item;
            const int callback=151002,info=151003;
            parser->ids["TEST_RUNE_CALLBACK"]=callback;parser->ids["TEST_RUNE_INFO"]=info;
            const int addr=2794516+shift;
            parser->symbols["TEST_RUNE_CALLBACK"]={zPAR_TYPE_FUNC,0,addr,zPAR_FLAG_CONST,{}};
            auto& infoSymbol=parser->symbols["TEST_RUNE_INFO"];infoSymbol.type=zPAR_TYPE_INSTANCE;infoSymbol.base=151001;
            auto* p=recipeCode.data()+addr;
            const auto word=[p](int at,std::uint32_t x){for (int i=0;i<4;++i)p[at+i]=static_cast<unsigned char>(x>>(8*i));};
            p[0]=64;word(1,item);p[5]=65;word(6,79767);p[10]=9;p[11]=61;word(12,runeMakerAmount.offset+shift);p[16]=60;
            options[0].instance=info;options[0].pd.information=callback;options[0].pd.nr=station.first;options[0].pd.description=zSTRING("Rune");
            options[1].instance=151004;options[1].pd.information=151005;options[1].pd.nr=back.order;options[1].pd.description=zSTRING("Back");
            parser->ids[back.instance]=151004;parser->ids[back.action.symbol]=151005;
            optionCount=2;nativeManager.Mode=Manager::INFO_MGR_MODE_INFO;nativeManager.Info=nullptr;
            CollectOptions(&nativeManager,nullptr);View().Select(0);Render();
            assert(frame && frame->interactive && frame->archolosList==ArcholosList::Recipe);
            p[1]^=1;checkNative();p[1]^=1;
            Render();assert(frame && frame->interactive);
            ++choiceGeneration;checkNative(); // Missing capture must not inherit proof.
            CollectOptions(&nativeManager,nullptr);Render();assert(frame && frame->interactive);
            nativeManager.Mode=Manager::INFO_MGR_MODE_CHOICE;nativeManager.Info=&options[0];checkNative();
            nativeManager.Mode=Manager::INFO_MGR_MODE_INFO;nativeManager.Info=nullptr;
            CollectOptions(&nativeManager,nullptr);Render();assert(frame && frame->interactive);
            var("MAKERUNE_INSTANCE",item,true);checkNative();var("MAKERUNE_INSTANCE",-1,true);
            var("MAKERUNE_MODE",0,true);options[0].pd.nr=0;options[1].pd.nr=0;
            CollectOptions(&nativeManager,nullptr);Render();assert(frame && frame->interactive && frame->archolosList==ArcholosList::None);
        }
        var("MAKERUNE_INSTANCE",-1,true);

        // Alchemy has eight actual recipe categories, distinct Back rows,
        // two category-only levels, and a nested poison route under Other.
        struct AlchemyFixture { const char* symbol; std::array<unsigned char,5> stock,alternate; };
        constexpr AlchemyFixture alchemyFixtures[]{
            {"PC_HEALTH_STOP_INFO", {0,123,230,62,233}, {0,123,230,62,233}},
            {"PC_MANA_STOP_INFO", {0,123,230,62,233}, {0,123,230,62,233}},
            {"PC_SPECIAL_STOP_INFO", {3,85,226,3,37}, {3,85,226,3,37}},
            {"PC_POTIONALCHEMY_TIMED_STOP_INFO", {3,85,226,3,37}, {3,85,226,3,37}},
            {"PC_HEALTH_SEED_STOP_INFO", {2,244,89,139,97}, {2,244,89,139,97}},
            {"PC_MANA_SEED_STOP_INFO", {2,244,89,139,97}, {2,244,89,139,97}},
            {"PC_POTIONALCHEMY_OTHER_STOP_INFO", {3,85,226,3,37}, {3,85,226,3,37}},
            {"PC_POISON_START_INFO", {0,173,85,23,20}, {0,173,85,23,20}},
            {"PC_POISON_STOP_INFO", {2,8,132,9,113}, {2,8,132,9,113}},
            {"POTIONALCHEMY_S1", {0,181,127,22,69}, {0,179,171,15,208}},
            {"PC_POTIONALCHEMY_CHECKAMOUNTCHOICES", {0,131,59,11,84}, {1,142,93,13,146}},
            {"PC_POTIONALCHEMY_AMOUNTCHOICES", {0,162,114,45,81}, {0,206,235,38,142}},
            {"PC_POTIONALCHEMY_AMOUNTBACK", {0,250,223,88,46}, {0,250,223,88,46}},
            {"PC_POTIONALCHEMY_AMOUNTALL", {2,13,167,32,185}, {0,36,249,55,24}},
            {"PC_POTIONALCHEMY_AMOUNT1", {3,83,123,83,42}, {0,0,235,115,98}},
            {"PC_POTIONALCHEMY_AMOUNT5", {0,117,18,64,172}, {3,135,96,136,228}},
            {"PC_POTIONALCHEMY_AMOUNT10", {0,204,194,152,238}, {0,14,113,153,246}},
            {"PC_Q307POTION_START_INFO", {3,102,211,31,170}, {3,169,2,41,82}},
            {"PC_TABAKVERYSTRONG_START_INFO", {2,154,114,228,165}, {2,135,8,42,125}},
            {"PC_SQ423_POTION_STR_START_INFO", {0,185,52,213,102}, {1,187,202,164,155}},
            {"PC_SQ423_POTION_DEX_START_INFO", {0,138,168,201,75}, {2,76,51,129,99}},
            {"PC_SQ423_POTION_DEF_START_INFO", {1,253,224,233,22}, {1,138,8,69,160}},
        };
        const auto installAlchemy=[&](const RecipeFingerprint& fp,bool alt) {
            const auto it=std::find_if(std::begin(alchemyFixtures),std::end(alchemyFixtures),[&](const auto& fixture){
                return std::string_view(fixture.symbol)==fp.symbol;
            });
            assert(it!=std::end(alchemyFixtures));
            placeRecipe(fp,fp.offset+(alt?15:0),alt?it->alternate:it->stock);
        };
        var("PLAYER_MOBSI_PRODUCTION",4);var("CRAFTINGVIEW_DIALOGMODE",0);
        var("POTIONALCHEMY_INSTANCE",-1,true);var("POTIONALCHEMY_INFO",-1,true);
        parser->ids["POTIONALCHEMY_INSTANCE"]=79270;parser->ids["POTIONALCHEMY_INFO"]=79269;
        const auto& alchemy=recipeStations[2];
        for (const bool alt:{false,true}) for (const int category:{2,3,4,5,7,8,9,10}) {
            installCore(alt); installAlchemy(alchemyStart,alt);installAlchemy(alchemyCheckAmount,alt);
            installAlchemy(alchemy.amount,alt);
            for (const auto& qty:alchemyAmounts) installAlchemy(qty,alt);
            const auto back=std::find_if(alchemy.back.begin(),alchemy.back.end(),[&](const RecipeBack& b){return b.category==category && b.order==1;});
            assert(back!=alchemy.back.end());installAlchemy(back->action,alt);
            const int order=category==10?10145:10100+static_cast<int>(std::find(std::begin(alchemyCategories),std::end(alchemyCategories),category)-std::begin(alchemyCategories));
            const int item=61800+order-10100,callback=151100,info=151101,addr=2766780+(alt?15:0);
            parser->ids["TEST_POTION_RECIPE"]=item;parser->ids["TEST_POTION_CALLBACK"]=callback;
            parser->ids["TEST_POTION_INFO"]=info;
            auto& recipe=parser->symbols["TEST_POTION_RECIPE"];recipe.type=zPAR_TYPE_INSTANCE;recipe.base=151000;
            auto& table=parser->symbols[alchemy.table];table={zPAR_TYPE_INT,alchemy.tableSize,0,0,{}};
            table.ints.assign(alchemy.tableSize,0);table.ints[order-alchemy.first]=item;
            parser->symbols["TEST_POTION_CALLBACK"]={zPAR_TYPE_FUNC,0,addr,zPAR_FLAG_CONST,{}};
            auto& infoSymbol=parser->symbols["TEST_POTION_INFO"];infoSymbol.type=zPAR_TYPE_INSTANCE;infoSymbol.base=151001;
            auto* p=recipeCode.data()+addr;
            const auto word=[p](int at,std::uint32_t x){for (int i=0;i<4;++i)p[at+i]=static_cast<unsigned char>(x>>(8*i));};
            p[0]=64;word(1,item);p[5]=65;word(6,79270);p[10]=9;
            p[11]=64;word(12,info);p[16]=65;word(17,79269);p[21]=9;
            p[22]=61;word(23,alchemyCheckAmount.offset+(alt?15:0));p[27]=60;
            options[0].instance=info;options[0].pd.information=callback;options[0].pd.nr=order;options[0].pd.description=zSTRING("Brew potion");
            options[1].instance=151102;options[1].pd.information=151103;options[1].pd.nr=1;options[1].pd.description=zSTRING("Back");
            parser->ids[back->instance]=151102;parser->ids[back->action.symbol]=151103;
            optionCount=2;
            if (category==9) {
                const auto nav=std::find_if(alchemy.back.begin(),alchemy.back.end(),[](const RecipeBack& b){return b.category==9 && b.order==2;});
                assert(nav!=alchemy.back.end()); installAlchemy(nav->action,alt);
                options[2].instance=151104;options[2].pd.information=151105;options[2].pd.nr=2;options[2].pd.description=zSTRING("Poison");
                parser->ids[nav->instance]=151104;parser->ids[nav->action.symbol]=151105;optionCount=3;
            }
            var("POTIONALCHEMYMODE",category);nativeManager.Mode=Manager::INFO_MGR_MODE_INFO;nativeManager.Info=nullptr;
            CollectOptions(&nativeManager,nullptr);View().Select(0);Render();
            assert(frame && frame->interactive && frame->archolosList==ArcholosList::Recipe);
            p[1]^=1;checkNative();p[1]^=1;Render();assert(frame && frame->interactive);
            var("POTIONALCHEMYMODE",11);checkNative();var("POTIONALCHEMYMODE",category);
            Render();assert(frame && frame->interactive);
            if (category==9) {
                ++options[2].instance;CollectOptions(&nativeManager,nullptr);checkNative();
                --options[2].instance;CollectOptions(&nativeManager,nullptr);Render();assert(frame && frame->interactive);
            }
            // Native quantity choices are dynamically rebuilt: match every
            // callback and label, without evaluating recipes or changing max.
            nativeManager.Mode=Manager::INFO_MGR_MODE_CHOICE;nativeManager.Info=&options[0];
            var("POTIONALCHEMY_INSTANCE",item,true);var("POTIONALCHEMY_INFO",info,true);
            std::array<oCInfoChoice,5> pc{};std::array<NativeChoiceNode,5> pn{};std::array<NativeLine,5> pr{};
            View().ListTextLines.clear();View().Choices=5;View().ChoiceSelected=0;
            const std::array labels{"Back","All (12)","1","5","10"};
            for (int i=0;i<5;++i) {
                const int id=151110+i;
                parser->ids[alchemyAmounts[i].symbol]=id;
                pc[i]={zSTRING(labels[i]),id};pn[i]={&pc[i],i<4?&pn[i+1]:nullptr};
                pr[i].Text=pc[i].Text;View().ListTextLines.push_back(&pr[i]);
            }
            options[0].listChoices.next=&pn[0];++choiceGeneration;
            Render();assert(frame && frame->interactive && frame->archolosList==ArcholosList::Recipe);
            ++pc[1].Function;checkNative();--pc[1].Function;Render();assert(frame && frame->interactive);
            const int before=nativeHandlers;ClickAt(frame->panel.Row(2));
            assert(nativeHandlers==before+1 && View().confirmedKey==MOUSE_BUTTONLEFT);
            View().IsDone=0;ResetHandoff();
            var("POTIONALCHEMY_INFO",info+1,true);checkNative();var("POTIONALCHEMY_INFO",info,true);
            options[0].listChoices.next=nullptr;
            nativeManager.Mode=Manager::INFO_MGR_MODE_INFO;nativeManager.Info=nullptr;
            var("POTIONALCHEMY_INSTANCE",-1,true);CollectOptions(&nativeManager,nullptr);Render();
            assert(frame && frame->interactive);
            // A capture lost in native enumeration may recover from a current
            // stock recipe card, but not a foreign category's recipe.
            if (category==2) {
                bindings.clear();View().Select(0);
                var("CRAFTINGVIEW_ISOPEN",1,true);var("CRAFTINGVIEW_DLG",1,true);
                var("CRAFTINGVIEWLASTCHOICE",0,true);var("CV_CURRENTMODE",1,true);var("CV_CURRENTITEM",item,true);
                Render();assert(frame && frame->interactive && recipeProof);
                var("POTIONALCHEMYMODE",3);checkNative();
                var("POTIONALCHEMYMODE",2);var("CRAFTINGVIEW_ISOPEN",0,true);var("CRAFTINGVIEW_DLG",0,true);
            }
        }
        // Five direct quest recipe wrappers may be shown, but never passed
        // through a made-up batch quantity interface.
        installCore(false);installAlchemy(alchemyStart,false);installAlchemy(alchemyCheckAmount,false);
        for (const auto& direct:alchemyDirectRecipes) {
            installAlchemy(direct.action,false);
            var("POTIONALCHEMYMODE",direct.category);
            const int item=61950+direct.order-10100;
            parser->ids["TEST_POTION_RECIPE"]=item;
            parser->symbols["TEST_POTION_RECIPE"].type=zPAR_TYPE_INSTANCE;
            parser->symbols["TEST_POTION_RECIPE"].base=151000;
            parser->symbols[alchemy.table].ints.assign(alchemy.tableSize,0);
            parser->symbols[alchemy.table].ints[direct.order-alchemy.first]=item;
            options[0].instance=151101;options[0].pd.information=151100;options[0].pd.nr=direct.order;options[0].pd.description=zSTRING("Quest recipe");
            parser->ids[direct.instance]=151101;parser->ids[direct.action.symbol]=151100;
            const auto b=std::find_if(alchemy.back.begin(),alchemy.back.end(),[&](const RecipeBack& row){return row.category==direct.category&&row.order==1;});
            installAlchemy(b->action,false);parser->ids[b->instance]=151102;parser->ids[b->action.symbol]=151103;
            options[1].instance=151102;options[1].pd.information=151103;options[1].pd.nr=1;options[1].pd.description=zSTRING("Back");
            optionCount=2;nativeManager.Mode=Manager::INFO_MGR_MODE_INFO;nativeManager.Info=nullptr;
            CollectOptions(&nativeManager,nullptr);Render();assert(frame && frame->interactive);
            nativeManager.Mode=Manager::INFO_MGR_MODE_CHOICE;nativeManager.Info=&options[0];
            var("POTIONALCHEMY_INFO",151101,true);var("POTIONALCHEMY_INSTANCE",item,true);
            checkNative();var("POTIONALCHEMY_INSTANCE",-1,true);
        }
        nativeManager.Mode=Manager::INFO_MGR_MODE_INFO;nativeManager.Info=nullptr;
        var("POTIONALCHEMYMODE",0);var("POTIONALCHEMY_INFO",-1,true);
        optionCount=3;

        // Teacher robe upgrades are real NPC INFO rows, not MOBSI rows.
        // Validate every school/circle's exact table index and native callback.
        {
            auto* oldNpc=nativeManager.Npc;auto* oldMob=hero.mob;int oldId=npc.instance;
            nativeManager.Npc=&npc;hero.mob=nullptr;
            npc.instance=92782;parser->ids["KDW_210_WULSTAN"]=92782;
            nativeManager.Info=nullptr;nativeManager.Mode=Manager::INFO_MGR_MODE_INFO;
            var("WULSTAN_UPGRADEMODE",1);var("ARMORUPGRADE_WULSTAN_INSTANCE",0,true);
            var("CRAFTINGVIEW_ISOPEN",0,true);var("CRAFTINGVIEW_DIALOGMODE",0);
            parser->ids["ARMORUPGRADE_WULSTAN_INSTANCE"]=124913;
            parser->ids["DIA_WULSTAN_UPGRADE_END"]=124919;
            parser->ids[mageRobeBack.symbol]=124921;
            installCore(false);
            fingerprint(mageRobeAmount,{5,110,161,86,166});
            fingerprint(mageRobeBack,{2,252,196,135,243});
            auto& table=parser->symbols["ARMORUPGRADE"];table={zPAR_TYPE_INT,124,0,0,{}};
            table.ints.assign(124,0);
            for (int i=0;i<12;++i) {
                const std::string info=mageRobeInfos[i],recipe="RECIPE_"+info.substr(3),callback=info+"_INFO";
                const int item=63298+i,ci=124922+3*i,act=ci+2,addr=8188375+177*i;
                parser->ids[recipe]=item;parser->symbols[recipe].type=zPAR_TYPE_INSTANCE;
                parser->symbols[recipe].base=151000;
                parser->ids[info]=ci;parser->symbols[info].type=zPAR_TYPE_INSTANCE;
                parser->symbols[info].base=151001;
                parser->ids[callback]=act;parser->symbols[callback]={zPAR_TYPE_FUNC,0,addr,zPAR_FLAG_CONST,{}};
                table.ints[112+i]=item;
                auto* b=recipeCode.data()+addr;
                const auto word=[b](int at,std::uint32_t x){for (int j=0;j<4;++j)b[at+j]=static_cast<unsigned char>(x>>(8*j));};
                b[0]=64;word(1,item);b[5]=65;word(6,124913);b[10]=9;b[11]=61;word(12,mageRobeAmount.offset);b[16]=60;
                options[0].instance=ci;options[0].pd.information=act;options[0].pd.nr=10612+i;
                options[0].pd.description=zSTRING("Upgrade robe");
                options[1].instance=124919;options[1].pd.information=124921;options[1].pd.nr=1999;
                options[1].pd.description=zSTRING("Back");optionCount=2;
                CollectOptions(&nativeManager,nullptr);
                assert(MageRobeContext() && MatchesMageRobeRecipes() && ArcholosListOverlay()==ArcholosList::Recipe);
                assert(!GameOwnsDialogue());
                table.ints[112+i]=0;assert(!MatchesMageRobeRecipes() && GameOwnsDialogue());table.ints[112+i]=item;
                b[1]^=1;assert(!MatchesMageRobeRecipes() && GameOwnsDialogue());b[1]^=1;
                ++choiceGeneration;assert(!MatchesMageRobeRecipes() && GameOwnsDialogue());
                CollectOptions(&nativeManager,nullptr);
                var("ARMORUPGRADE_WULSTAN_INSTANCE",-1,true);assert(MatchesMageRobeRecipes());
                var("ARMORUPGRADE_WULSTAN_INSTANCE",item,true);assert(!MatchesMageRobeRecipes());
                var("ARMORUPGRADE_WULSTAN_INSTANCE",0,true);
                npc.instance=92783;assert(!MageRobeContext() && ArcholosListOverlay()==ArcholosList::None);
                npc.instance=92782;
                if (i==0) {
                    const auto oldCollect=CollectHook.ptr;
                    // Engine first enumerates the infos, then builds the rows.
                    // Neither the last pending pointer nor translated text alone
                    // is a reliable identity. Recover from the collected infos.
                    CollectHook.ptr=[](Manager* m,void*) {
                        View().ListTextLines.clear();View().Choices=0;
                        for(int j=0;j<optionCount;++j) ReadOption(&infoManager,nullptr,m->Npc,m->Player,j);
                        for(int j=0;j<optionCount;++j) AddOption(&View(),options[j].pd.description,j);
                    };
                    CollectOptions(&nativeManager,nullptr);
                    assert(HasVerifiedInfoBindings(&View()) && MatchesMageRobeRecipes());
                    // Alternate native path fetches the actual C_INFO texts but
                    // does not go through GetInfoUnimportant for each row.
                    CollectHook.ptr=[](Manager*,void*) {
                        View().ListTextLines.clear();View().Choices=0;
                        for(int j=0;j<optionCount;++j) AddOption(&View(),ReadOptionText(&options[j],nullptr),j);
                    };
                    CollectOptions(&nativeManager,nullptr);
                    assert(HasVerifiedInfoBindings(&View()) && MatchesMageRobeRecipes());
                    // Reject ambiguity and unfamiliar records.
                    options[1].pd.description=zSTRING("Upgrade robe");
                    CollectOptions(&nativeManager,nullptr);
                    assert(!MatchesMageRobeRecipes() && GameOwnsDialogue());
                    options[1].pd.description=zSTRING("Back");
                    CollectOptions(&nativeManager,nullptr);
                    assert(MatchesMageRobeRecipes());
                    CollectHook.ptr=oldCollect;
                    cursor={0,0};View().Select(1);Render();
                    assert(frame && frame->interactive && frame->archolosList==ArcholosList::Recipe);
                    const int prior=nativeHandlers;const auto hover=frame->panel.Row(0);
                    cursor={hover.x+3,hover.y+1};PollChoice();
                    assert(View().ChoiceSelected==0 && nativeHandlers==prior);
                    Render();ClickAt(frame->panel.Row(0));
                    assert(nativeHandlers==prior+1 && View().confirmedKey==MOUSE_BUTTONLEFT);
                    View().IsDone=0;ResetHandoff();
                }
            }
            var("WULSTAN_UPGRADEMODE",0);var("ARMORUPGRADE_WULSTAN_INSTANCE",-1,true);
            assert(!MageRobeContext());
            nativeManager.Npc=oldNpc;hero.mob=oldMob;npc.instance=oldId;optionCount=3;
            ResetHandoff();
        }
        // Markus's native five visible trophy choices and his separate
        // quantity screen (the renderer must never execute a transaction).
        struct TrophyFixture { const char* symbol; std::array<unsigned char,5> stock, alternate; };
        constexpr TrophyFixture trophyFixtures[]{
            {"DIA_MARKUS_SELLTROPHY_CHOICES", {0,133,61,105,211}, {0,31,132,98,225}},
            {"DIA_MARKUS_SELLTROPHY_EVERYTHING", {3,181,3,140,109}, {3,12,48,117,69}},
            {"DIA_MARKUS_SELLTROPHY_BACK", {0,53,53,116,81}, {0,53,235,136,220}},
            {"DIA_MARKUS_SELLTROPHY_INFO", {0,100,128,23,191}, {0,206,136,242,187}},
            {"DIA_MARKUS_SELLTROPHY_AMMOUNT", {0,46,55,244,109}, {0,46,55,244,109}},
            {"DIA_MARKUS_SELLTROPHY_CLAWS", {1,40,224,111,5}, {2,194,83,149,244}},
            {"DIA_MARKUS_SELLTROPHY_CLAWSLURKER", {1,5,241,229,5}, {1,123,61,228,65}},
            {"DIA_MARKUS_SELLTROPHY_CLAWSSEALURKER", {3,20,1,5,101}, {3,2,197,16,253}},
            {"DIA_MARKUS_SELLTROPHY_BOARTEETH", {0,130,1,233,126}, {0,161,141,249,194}},
            {"DIA_MARKUS_SELLTROPHY_SWAMPSHARKTEETH", {0,80,124,47,109}, {0,94,128,242,169}},
            {"DIA_MARKUS_SELLTROPHY_SEASHARKTEETH", {3,46,3,156,172}, {1,212,208,249,125}},
            {"DIA_MARKUS_SELLTROPHY_TROLLTEETH", {1,129,71,54,167}, {0,23,2,239,39}},
            {"DIA_MARKUS_SELLTROPHY_TEETH", {0,76,90,24,227}, {0,6,187,13,150}},
            {"DIA_MARKUS_SELLTROPHY_ALL", {1,8,114,63,10}, {1,23,241,218,116}},
            {"DIA_MARKUS_SELLTROPHY_25", {0,202,124,205,81}, {0,0,189,204,180}},
            {"DIA_MARKUS_SELLTROPHY_10", {0,39,0,114,192}, {2,91,196,203,180}},
            {"DIA_MARKUS_SELLTROPHY_5", {0,142,135,248,45}, {2,174,190,172,131}},
            {"DIA_MARKUS_SELLTROPHY_1", {0,86,101,205,15}, {0,64,103,181,89}},
            {"CRAFTINGVIEW_CHECKSELLTROPHY", {0,26,23,28,79}, {2,19,205,188,217}},
        };
        const auto installTrophy = [&](const RecipeFingerprint& f, bool alternate) {
            const auto it=std::find_if(std::begin(trophyFixtures),std::end(trophyFixtures),[&](const TrophyFixture& s) {
                return std::string_view(s.symbol)==f.symbol;
            });
            assert(it!=std::end(trophyFixtures));
            const int offset=f.offset+(alternate ? 15 : 0);
            placeRecipe(f,offset,alternate ? it->alternate : it->stock);
        };
        const auto oldNpc=nativeManager.Npc;
        const int oldNpcInstance=npc.instance;
        auto* const oldMob=hero.mob;
        for (const bool alternate : {false,true}) {
            installCore(alternate);
            updateLoop(alternate ? 15 : 0,true);
            installTrophy(markusOfferEntry,alternate);
            installTrophy(trophyCardLookup,alternate);
            installTrophy(markusTrophyAmount,alternate);
            for (const auto& entry : markusTrophyChoices) installTrophy(entry.callback,alternate);
            for (const auto& callback : markusTrophyAmounts) installTrophy(callback,alternate);
            nativeManager.Npc=&npc;
            npc.instance=95059;
            parser->ids["NONE_11037_MARKUS"]=95059;
            hero.mob=nullptr;
            var("CRAFTINGVIEW_DIALOGMODE",4);
            var("CRAFTINGVIEW_ISOPEN",0,true); // Back row initially hides the original card.
            var("MARKUS_TROHPYINSTANCE",-1);
            nativeManager.Mode=Manager::INFO_MGR_MODE_CHOICE;
            oCInfo sale;
            sale.instance=139155;
            sale.pd.information=139184;
            sale.pd.nr=500;
            nativeManager.Info=&sale;
            parser->ids["DIA_MARKUS_SELLTROPHY"]=sale.instance;
            parser->ids[markusOfferEntry.symbol]=sale.pd.information;
            const int clawId=60153;
            parser->ids[markusTrophyChoices[0].item]=clawId;
            std::array<oCInfoChoice,6> choices{};
            std::array<NativeChoiceNode,6> nodes{};
            std::array<NativeLine,6> localRows{};
            const auto fill = [&](const auto& callbacks, const auto& labels) {
                const auto count=callbacks.size();
                View().ListTextLines.clear();
                View().Choices=static_cast<int>(count);
                View().ChoiceSelected=0;
                for (std::size_t i=0;i<count;++i) {
                    const auto* cb=callbacks[i];
                    const int callback=139250+static_cast<int>(i);
                    parser->ids[cb->symbol]=callback;
                    choices[i]={zSTRING(labels[i]),callback};
                    nodes[i]={&choices[i],i+1<count ? &nodes[i+1] : nullptr};
                    localRows[i].Text=zSTRING(labels[i]);
                    View().ListTextLines.push_back(&localRows[i]);
                }
                sale.listChoices.next=&nodes[0];
                ++choiceGeneration;
            };
            const std::array trophyCallbacks{&markusTrophyChoices[9].callback,&markusTrophyChoices[8].callback,
                &markusTrophyChoices[7].callback,&markusTrophyChoices[1].callback,&markusTrophyChoices[0].callback};
            fill(trophyCallbacks,std::array{"BACK","All. (20)","Fangs. (10)","Lurker claws. (5)","Claws. (5)"});
            cursor={0,0};
            Render();
            assert(frame && frame->interactive && frame->archolosList==ArcholosList::TrophyOffer);
            assert(frame->panel.frame.y>=*RecipePanelTop());
            const auto hover=frame->panel.Row(1);
            const int prior=nativeHandlers;
            cursor={hover.x+3,hover.y+1};
            PollChoice();
            assert(View().ChoiceSelected==1 && nativeHandlers==prior);
            var("CRAFTINGVIEW_ISOPEN",1,true); // Native card can show: keep it above the rows.
            Render();
            assert(frame && frame->archolosList==ArcholosList::TrophyOffer
                && frame->panel.frame.y>=*RecipePanelTop());
            // Wrong callback, row mismatch, foreign vendor and recipe amount
            // state all hand control back to the native screen.
            const int exact=choices[2].Function;
            choices[2].Function=160000;
            checkNative();
            choices[2].Function=choices[1].Function;
            checkNative(); // Duplicate 'Sell everything' callback.
            choices[2].Function=exact;
            localRows[2].Text=zSTRING("Stale visible row");
            checkNative();
            localRows[2].Text=choices[2].Text;
            npc.instance=95060;
            checkNative();
            npc.instance=95059;
            var("COOKINGMEALS_INSTANCE",67778,true);
            checkNative();
            var("COOKINGMEALS_INSTANCE",-1,true);
            Render();
            assert(frame && frame->archolosList==ArcholosList::TrophyOffer);
            View().Select(4);
            Render();
            ClickAt(frame->panel.Row(4-frame->panel.offset));
            assert(nativeHandlers==prior+1 && View().confirmedKey==MOUSE_BUTTONLEFT);
            View().IsDone=0;
            ResetHandoff();

            // Native view replaces the rows after the physical trophy click.
            var("MARKUS_TROHPYINSTANCE",clawId);
            const std::array amountCallbacks{&markusTrophyAmounts[0],&markusTrophyAmounts[5],
                &markusTrophyAmounts[4],&markusTrophyAmounts[3],&markusTrophyAmounts[2],&markusTrophyAmounts[1]};
            fill(amountCallbacks,std::array{"BACK","1.","5.","10.","25.","All. (5)"});
            Render();
            assert(frame && frame->interactive && frame->archolosList==ArcholosList::TrophyOffer);
            var("MARKUS_TROHPYINSTANCE",60154); // Anything except the actual eight selectable trophies.
            checkNative();
            var("MARKUS_TROHPYINSTANCE",clawId);
            installTrophy(markusTrophyAmounts[1],!alternate);
            checkNative(); // Mixed callback profile does not own the amount rows.
            for (const auto& callback : markusTrophyAmounts) installTrophy(callback,alternate);
            Render();
            assert(frame && frame->archolosList==ArcholosList::TrophyOffer);
            View().Select(5);
            Render();
            ClickAt(frame->panel.Row(5-frame->panel.offset));
            assert(nativeHandlers==prior+2 && View().confirmedKey==MOUSE_BUTTONLEFT);
            View().IsDone=0;
            ResetHandoff();
            nativeManager.Info=nullptr;
            View().ListTextLines.clear();
            View().Choices=0;
            InvalidateChoice();
        }
        nativeManager.Npc=oldNpc;
        npc.instance=oldNpcInstance;
        hero.mob=oldMob;
        var("CRAFTINGVIEW_ISOPEN",0,true);
        nativeManager.Mode=Manager::INFO_MGR_MODE_INFO;
        nativeManager.Info=nullptr;
        std::copy(savedOptions.begin(),savedOptions.end(),options);
        parser->stack=previousStack;
        var("CRAFTINGVIEW_DIALOGMODE",0);
        var("PLAYER_MOBSI_PRODUCTION",44);
        CollectOptions(&nativeManager,nullptr);
        Render();
        var("PLAYER_MOBSI_PRODUCTION",44);
        bindings.pop_back();
        checkNative(); // Unpaired row: leave control with native.
        CollectOptions(&nativeManager,nullptr);
        ++choiceGeneration;
        checkNative(); // Old snapshot after a mode change cannot prove plain choices.
        options[2].pd.nr=0;
        nativeManager.Info=nullptr;
        for (const auto& [mode,production] : {std::pair{0,4},std::pair{0,44},std::pair{3,44},
                 std::pair{5,52},std::pair{6,5}}) {
            var("CRAFTINGVIEW_DIALOGMODE",mode);
            var("PLAYER_MOBSI_PRODUCTION",production);
            checkNative();
        }
        hero.mob=nullptr;
        Render();
        assert(frame && frame->interactive && PointerActive()); // Lost the actual station.
        hero.mob=&vein;
        checkNative();
        LoadSave(ogame,nullptr,1,1);
        assert(!frame && !PointerActive());
        OpenMine();
        nativeManager.IsDone=1;
        StartInfoSession(&nativeManager,&npc);
        nativeManager.IsDone=0;
        nativeManager.Mode=Manager::INFO_MGR_MODE_INFO;
        nativeManager.Info=nullptr;
        hero.mob=nullptr;
        CollectOptions(&nativeManager,nullptr);
        Render();
        assert(frame && frame->interactive && PointerActive()); // Stale shrine mode after load.
        var("CRAFTINGVIEW_DIALOGMODE",0);
        var("PLAYER_MOBSI_PRODUCTION",0);

        nativeManager.Mode=Manager::INFO_MGR_MODE_CHOICE;
        nativeManager.Info=&preview;
        npc.instance=10001;
        preview.instance=10002;
        checkNative();
        preview.instance=0;
        Render();
        assert(frame && frame->interactive); // Other Figaro dialogue stays supported.
        for (const int minigameNpc : {10003,10004}) {
            npc.instance=minigameNpc;
            checkNative();
        }
        npc.instance=-1;
        var("CURRENTLEVEL",11);
        npc.aiscriptvars[74]=16;
        checkNative();
        npc.aiscriptvars[74]=0;
        nativeManager.Npc=&hero;
        var("PLAYER_MOBSI_PRODUCTION",28);
        checkNative();
        var("PLAYER_MOBSI_PRODUCTION",0);
        nativeManager.Npc=&npc;
        nativeManager.Mode=Manager::INFO_MGR_MODE_INFO;
        nativeManager.Info=nullptr;
        Render();
        assert(frame && frame->interactive);

        zCView conversation;
        conversation.owner=screen;
        conversation.backTex=&conversation;
        zCFont russian{18};
        constexpr std::array<unsigned char,8> sample{0xA8,0xB8,0xC0,0xC6,0xD8,0xE0,0xE6,0xFF};
        constexpr std::array akella{11,10,14,15,14,10,15,9};
        for (std::size_t i=0;i<sample.size();++i) russian.widths[sample[i]]=akella[i];
        conversation.font=&russian;
        ogame->array_view[oCGame::GAME_VIEW_CONVERSATION]=&conversation;
        const zSTRING cyrillic("\xCA\xEE\xED\xE5\xF6");
        zCOLOR nativeInk{0xCCAABBCC};
        codePage=1252;
        assert(SupportsDialogueText(russian,cyrillic.ToChar()));
        PrepareSpeech(&conversation,nullptr,cyrillic,cyrillic,8.0f,nativeInk);
        assert(nativeSpeechFont->height==47 && conversation.px1>50 && nativeSpeechInk!=nativeInk.dword);

        // Source-shaped ship trialogs: presentation only, including the
        // actual speaking view reached by Archolos' own noise redirection.
        parser->stack={recipeCode.data(),static_cast<int>(recipeCode.size())};
        fingerprint({"TRIA_CAPTAIN_Q101_JORNTRIALOG_INFO",6079596,241,0x3d79bc74u},{2,51,46,37,255});
        fingerprint({"TRIA_CAPTAIN_Q101_TIMOTRIALOG_INFO",6080497,656,0x06e3be39u},{0,160,216,186,94});
        fingerprint({"ZCVIEW__DIALOGMESSAGECXY_HOOK",189213,278,0x2ebfb1c1u},{0,20,146,59,43});
        parser->ids["PIR_2_CAPTAIN"]=601;
        parser->ids["TRIA_CAPTAIN_Q101_JORNTRIALOG"]=602;
        parser->ids["TRIA_CAPTAIN_Q101_TIMOTRIALOG"]=603;
        parser->ids["TRIA_CAPTAIN_Q101_JORNTRIALOG_INFO"]=604;
        parser->ids["TRIA_CAPTAIN_Q101_TIMOTRIALOG_INFO"]=605;
        var("ISINCAMERA",1);
        var("ISINFINALBOARDS",0);
        var("Q306_FUNERAL_HACKCAMERASYSTEM",0);
        var("CURRENTTRIGGEREDCAMERAPTR",0x456789); // identity only; must not dereference.
        var("ARCHOLOS_ZEN",5,true);
        var("CURRENTLEVEL",5);
        var("CRAFTINGVIEW_ISOPEN",0,true);
        var("INFOMANAGERANSWERPOSSIBLE",0);
        var("INFOMANAGERANSWERMODE",0);
        zCCSCamera::playing=1;
        nativeManager.Mode=Manager::INFO_MGR_MODE_CHOICE;
        nativeManager.Info=&preview;
        npc.instance=601;
        for (const int which : {0,1}) {
            var("Q101_CAPTAIN_CUTSCENEENABLE",2+which*2);
            preview.instance=602+which;
            preview.pd.information=604+which;
            View().Select(1);
            const auto timeOpen=View().TimeOpen, timeClose=View().TimeClose;
            const int cmdBefore=nativeHandlers, arrowsBefore=nativeArrows;
            Render();
            assert(VerifiedShipTrialog() && !frame && !PointerActive() && input.enabled);
            assert(!drawnBoxes.empty() && std::find(drawnLabels.begin(),drawnLabels.end(),lines[0].Text.text)
                != drawnLabels.end());
            assert(View().ChoiceSelected==1 && View().TimeOpen==timeOpen && View().TimeClose==timeClose);
            DispatchInput(KEY_UP);
            assert(nativeArrows==arrowsBefore+1 && View().ChoiceSelected==0 && !PointerActive());
            DispatchInput(KEY_RETURN);
            assert(nativeHandlers==cmdBefore+1 && View().confirmedKey==KEY_RETURN);
            View().IsDone=0;
            PrepareSpeech(&conversation,nullptr,cyrillic,cyrillic,8.0f,nativeInk);
            assert(nativeSpeechFont==&russian && nativeSpeechInk==nativeInk.dword && conversation.vsizex==8192);
            PaintSpeechFrame(&conversation,nullptr);
            assert(nativeSpeechTexture==speechSkinLoaded && conversation.backTex==&conversation);
        }
        var("ISINFINALBOARDS",1);
        checkNative();
        PaintSpeechFrame(&conversation,nullptr);
        assert(nativeSpeechTexture==&conversation);
        var("ISINFINALBOARDS",0);
        var("Q306_FUNERAL_HACKCAMERASYSTEM",1);
        checkNative();
        var("Q306_FUNERAL_HACKCAMERASYSTEM",0);
        preview.instance=999;
        checkNative();
        preview.instance=603;
        zCCSCamera::playing=0; // A stale tracked pointer and flags are not running playback.
        checkNative();
        zCCSCamera::playing=1;
        var("INFOMANAGERANSWERPOSSIBLE",1);
        checkNative();
        var("INFOMANAGERANSWERPOSSIBLE",0);
        recipeCode[6080497]^=1;
        checkNative();
        recipeCode[6080497]^=1;
        parser->stack=previousStack;
        zCCSCamera::playing=0;
        var("CURRENTTRIGGEREDCAMERAPTR",0);
        npc.instance=-1;
        nativeManager.Mode=Manager::INFO_MGR_MODE_INFO;
        nativeManager.Info=nullptr;
        var("ISINCAMERA",1);
        checkNative();
        PrepareSpeech(&conversation,nullptr,cyrillic,cyrillic,8.0f,nativeInk);
        assert(nativeSpeechFont==&russian && nativeSpeechInk==nativeInk.dword && conversation.vsizex==8192);
        assert(conversation.px1==50 && conversation.py1==50 && conversation.px2==8142 && conversation.py2==8142);
        PaintSpeechFrame(&conversation,nullptr);
        assert(nativeSpeechTexture==&conversation);
        var("ISINCAMERA",0);
        var("ISINFINALBOARDS",1);
        checkNative();
        PaintSpeechFrame(&conversation,nullptr);
        assert(nativeSpeechTexture==&conversation);
        var("ISINFINALBOARDS",0);

        constexpr auto specialPhase = "Q306_FUNERAL_HACKCAMERASYSTEM";
        constexpr auto trackedCamera = "CURRENTTRIGGEREDCAMERAPTR";
        constexpr int fakeCamera = 0x12345678; // The guard must never dereference this.
        var(specialPhase,2);
        var(trackedCamera,0);
        zCCSCamera::playing=0;
        Render();
        assert(frame && frame->interactive && PointerActive()); // A pending fade alone is not a camera.
        var(trackedCamera,fakeCamera);
        zCCSCamera::playing=1;
        checkNative();
        var(specialPhase,1);
        checkNative();
        PrepareSpeech(&conversation,nullptr,cyrillic,cyrillic,8.0f,nativeInk);
        assert(nativeSpeechFont==&russian && nativeSpeechInk==nativeInk.dword);
        PaintSpeechFrame(&conversation,nullptr);
        assert(nativeSpeechTexture==&conversation);

        zCCSCamera::playing=0; // EV_Stop wins even if both script values remain stale.
        Render();
        assert(frame && frame->interactive && PointerActive());
        PrepareSpeech(&conversation,nullptr,cyrillic,cyrillic,8.0f,nativeInk);
        assert(nativeSpeechFont->height==47 && nativeSpeechInk!=nativeInk.dword);
        zCCSCamera::playing=1;
        var(trackedCamera,0); // OnUntrigger may arrive before the engine stop.
        Render();
        assert(frame && frame->interactive && PointerActive());

        var(trackedCamera,fakeCamera);
        var(specialPhase,0);
        Render();
        assert(frame && frame->interactive && PointerActive());
        var(specialPhase,3);
        assert(!GameOwnsDialogue()); // Not a phase proven in this build.
        var(specialPhase,1,true);
        assert(!GameOwnsDialogue()); // Flag must remain a mutable scalar, not a constant.
        var(specialPhase,1);
        auto node=parser->symbols.extract("ZCVIEWDIALOGCHOICE__HANDLEEVENT_HOOK");
        assert(!GameOwnsDialogue()); // Same numeric values in an unknown game.
        parser->symbols.insert(std::move(node));
        checkNative();
        {
            const LoadScope load;
            assert(!frame && !PointerActive() && !GameOwnsDialogue());
        }
        zCCSCamera::playing=0; // Engine ended playback. Leave script values untouched.
        nativeManager.Npc=&npc;
        nativeManager.Player=&hero;
        Tick();
        Render();
        assert(frame && frame->interactive && PointerActive());
        var(specialPhase,0);
        var(trackedCamera,0);

        codePage=1251;
        zCFont unknown{18};
        assert(!SupportsDialogueText(unknown,cyrillic.ToChar()));
        assert(SupportsDialogueText(unknown,"Plain ASCII"));
        ogame->array_view[oCGame::GAME_VIEW_CONVERSATION]=nullptr;
        Render();
        assert(frame && frame->interactive);
        parser->symbols.erase("ZCVIEWDIALOGCHOICE__HANDLEEVENT_HOOK");
        NativeExit();
    }

    // Distinct counters cover the first site and the reef end of each script table.
    const auto stockMineRow=options[1];
    const auto stockSpecial=options[0];
    for (const int kind : {1,2}) {
        const auto& mine=mines[kind];
        const auto* labels=kind==1 ? "\xc4\xee\xe1\xfb\xe2\xe0\xf2\xfc\x20\xea\xf0\xe0\xf1\xed\xf3\xfe\x20\xf0\xf3\xe4\xf3\x2e" : "\xc4\xee\xe1\xfb\xe2\xe0\xf2\xfc\x20\xf0\xf3\xe1\xe8\xed\xfb\x2e";
        const auto* special=kind==1 ? "\xc4\xee\xe1\xfb\xe2\xe0\xf2\xfc\x20\xea\xf0\xe0\xf1\xed\xf3\xfe\x20\xf0\xf3\xe4\xf3\x20\x28\xef\xf0\xe8\xec\xe5\xed\xe8\xf2\xfc\x20\xee\xf1\xea\xee\xeb\xee\xf7\xed\xfb\xe9\x20\xf3\xe4\xe0\xf0\x29\x2e" : "\xc4\xee\xe1\xfb\xe2\xe0\xf2\xfc\x20\xf0\xf3\xe1\xe8\xed\xfb\x20\x28\xef\xf0\xe8\xec\xe5\xed\xe8\xf2\xfc\x20\xee\xf1\xea\xee\xeb\xee\xf7\xed\xfb\xe9\x20\xf3\xe4\xe0\xf0\x29\x2e";
        for (const auto site : {std::size_t{1},mine.counters}) {
            OpenMine();
            char counter[24]{};
            std::snprintf(counter,sizeof(counter),"%s_%02u_AMOUNT",mine.counterPrefix,static_cast<unsigned>(site));
            simulatedCounter=counter;
            vein.onStateFuncName=zSTRING(mine.mobState);
            parser->symbols["PLAYER_MOBSI_PRODUCTION"].value=113-kind;
            options[0].pd.description=zSTRING(special);
            options[1].pd.description=zSTRING(labels);
            options[1].instance=100+kind;
            options[1].pd.information=110+kind;
            CollectOptions(&nativeManager,nullptr);
            Tick(); Render();
            assert(frame->interactive && frame->panel.miningTab.w>0 && CurrentMining(View())->profile==&mine);
            const int before=digs;
            View().Select(1);
            simulatedReserve=1;
            assert(DispatchInput(KEY_RETURN)==1);
            complete();
            assert(!miningRun && digs==before+1);
            simulatedReserve=2;
            Render();
            ClickAt(frame->panel.miningTab);
            assert(miningRun && miningRun->profile==&mine);
            for (int step=0;step<3;++step) {
                assert(View().IsDone && View().ChoiceSelected==1);
                AcceptInfo(&nativeManager,&options[1]);
                View().IsDone=0;
                CollectOptions(&nativeManager,nullptr);
                Tick();
            }
            assert(!miningRun && digs==before+3 && parser->symbols[simulatedCounter].value==3);
            assert(parser->symbols["PLAYER_MOBSI_PRODUCTION"].value==0);
            EndInfoSession(&nativeManager,nullptr);
            options[0]=stockSpecial; options[1]=stockMineRow;
            vein.onStateFuncName=zSTRING("GOLDHACKEN");
            simulatedCounter="GOLDMOB_01_AMOUNT";
        }
    }
    OpenMine();
    vein.onStateFuncName=zSTRING("SALZHACKEN");
    parser->symbols["MOBSI_SALZHACKEN"]={zPAR_TYPE_INT,1,105,zPAR_FLAG_CONST,{}};
    parser->symbols["PLAYER_MOBSI_PRODUCTION"].value=105;
    CollectOptions(&nativeManager,nullptr);
    Render();
    assert(frame->interactive && frame->panel.miningTab.w==0);
    const int saltBefore=digs;
    simulatedReserve=1;
    simulatedCounter="SALZMOB_01_AMOUNT";
    ClickAt(frame->panel.Row(1));
    complete();
    assert(!miningRun && digs==saltBefore+1 && parser->symbols[simulatedCounter].value==1);
    Render();
    NativeExit();
    simulatedCounter="GOLDMOB_01_AMOUNT";
    vein.onStateFuncName=zSTRING("GOLDHACKEN");

    OpenMine();
    ClickAt(frame->panel.miningTab);
    const auto normalMiningHandler=AcceptInfoHook.ptr;
    AcceptInfoHook.ptr=[](Manager*,oCInfo*){};
    AcceptInfo(&nativeManager,&options[1]);
    assert(!miningRun && handoff.State()==ChoiceHandoff::Phase::NativeOnly);
    nativeManager.IsWaitingForOpen=1;
    View().HasOpened=0;
    View().TimeOpen=0.050f;
    const int noProgressTextures = nativeTextures;
    Render();
    assert(!View().HasOpened && nativeTextures == noProgressTextures + 1);
    NativeExit();
    AcceptInfoHook.ptr=normalMiningHandler;


    // Exercise the same click, native callback and new-list entry points as
    // Odyssee; site consumption need not yield an item in Archolos.
    {
        const auto nativeHour=AcceptInfoHook.ptr;
        auto& pickaxe=parser->symbols["GOLDCOUNTER_PICKAXEBROKE"].value;
        auto& fatigue=parser->symbols["GOLDCOUNTER_NEEDTOTAKEBREAK"].value;
        auto& needRest=parser->symbols["SQ119_NEEDTOREST"].value;
        auto openArch = [&](int kind, std::size_t site) {
            OpenMine();
            const auto& mine=mines[kind];
            parser->symbols[archolosEnd.symbol].value=archolosEnd.offset;
            simulatedCounter=MiningCounterName(mine,site);
            parser->symbols[simulatedCounter].value=0;
            vein.onStateFuncName=zSTRING(mine.mobState);
            parser->symbols["PLAYER_MOBSI_PRODUCTION"].value=archProduction[kind-3];
            options[1].instance=100+kind;
            options[1].pd.information=110+kind;
            options[1].pd.description=zSTRING("Strike with the pickaxe.");
            CollectOptions(&nativeManager,nullptr);
            Tick(); Render();
            assert(frame && frame->panel.miningTab.w>0 && CurrentMining(View())->profile==&mine);
        };
        auto closeArch = [&] {
            EndInfoSession(&nativeManager,nullptr);
            AcceptInfoHook.ptr=nativeHour;
            parser->symbols[endProduction.symbol].value=endProduction.offset;
            vein.onStateFuncName=zSTRING("GOLDHACKEN");
            options[1]=stockMineRow;
            simulatedCounter="GOLDMOB_01_AMOUNT";
            pickaxe=fatigue=needRest=0;
        };
        auto acceptArch = [&] {
            assert(View().IsDone && View().ChoiceSelected==1);
            AcceptInfo(&nativeManager,&options[1]);
            View().IsDone=0;
        };
        auto recollectArch = [&] {
            CollectOptions(&nativeManager,nullptr);
            Tick();
        };

        for (int kind : {3,4,5,6,7}) {
            const auto& mine=mines[kind];
            // Side-quest iron, last silver/ore/cave sites, and the named Araxos site.
            const auto last=mine.counters+mine.extraCounters+(mine.namedCounter ? 1 : 0)-1;
            openArch(kind,last);
            simulatedReserve=2;
            const int yieldBefore=digs;
            AcceptInfoHook.ptr=[](Manager*,oCInfo* info) {
                assert(info==&options[1]);
                if (simulatedReserve-- == 0) {
                    parser->symbols["PLAYER_MOBSI_PRODUCTION"].value=0;
                    return;
                }
                // Simulate two misses with no inventory or extraction-proficiency change.
                ++parser->symbols[simulatedCounter].value;
                if (miningRun->before.gold) {
                    ++parser->symbols["GOLDCOUNTER_PICKAXEBROKE"].value;
                    ++parser->symbols["GOLDCOUNTER_NEEDTOTAKEBREAK"].value;
                }
            };
            ClickAt(frame->panel.miningTab);
            assert(miningRun && !IsAutoChoiceView(&View()));
            View().TimeClose=0.05f;
            AdvanceChoiceFX(&View(),nullptr);
            assert(View().TimeClose==0.05f && View().DurationClose==0.25f && !View().HasClosed);
            View().TimeClose=0;
            acceptArch();
            Tick(); // No fresh native choice generation yet.
            assert(!View().IsDone && miningRun && miningRun->site==last);
            recollectArch();
            acceptArch();
            recollectArch();
            acceptArch();
            assert(!miningRun && parser->symbols[simulatedCounter].value==2 && digs==yieldBefore);
            closeArch();
        }

        // A familiar symbol in an altered build, invalid counters or a nonnative menu row
        // does not start automation.
        openArch(3,0);
        const auto check=static_cast<std::size_t>(mines[3].extraScript[0].offset);
        data[check]^=1;
        assert(!CurrentMining(View()));
        recollectArch();
        Render();
        assert(frame && !frame->panel.miningTab.w);
        data[check]^=1;
        recollectArch();
        Render();
        auto& amount=parser->symbols[simulatedCounter].value;
        amount=-1;
        ClickAt(frame->panel.miningTab);
        assert(!miningRun && !View().IsDone);
        amount=0;
        options[1].pd.information=999;
        recollectArch();
        Render();
        assert(!frame->panel.miningTab.w);
        closeArch();

        // Even a legitimate progress callback cannot arm another row after another
        // site changed. Consecutive callbacks must refer to the same site, too.
        openArch(4,0);
        simulatedReserve=2;
        ClickAt(frame->panel.miningTab);
        acceptArch();
        ++parser->symbols[MiningCounterName(mines[4],1)].value;
        recollectArch();
        assert(!miningRun && !View().IsDone);
        closeArch();

        openArch(5,0);
        simulatedReserve=2;
        ClickAt(frame->panel.miningTab);
        acceptArch();
        recollectArch();
        simulatedCounter=MiningCounterName(mines[5],1);
        acceptArch();
        assert(!miningRun && handoff.State()==ChoiceHandoff::Phase::NativeOnly);
        closeArch();

        // Native terminal gold callbacks can still spend a site unit. Never
        // repeat after the break (cave) or the rest path (Araxos).
        for (const int kind : {6,7}) {
            openArch(kind,0);
            pickaxe=24;
            fatigue=49;
            int calls=0;
            AcceptInfoHook.ptr=+[](Manager*,oCInfo* info) {
                assert(info==&options[1]);
                ++parser->symbols[simulatedCounter].value;
                if (miningRun->before.gold->fatigue==49) {
                    ++parser->symbols["GOLDCOUNTER_PICKAXEBROKE"].value;
                    ++parser->symbols["GOLDCOUNTER_NEEDTOTAKEBREAK"].value;
                } else if (miningRun->profile->native==MiningNative::ArcholosAraxos) {
                    parser->symbols["SQ119_NEEDTOREST"].value=1;
                }
            };
            ClickAt(frame->panel.miningTab);
            acceptArch(); ++calls;
            assert(miningRun && pickaxe==25 && fatigue==50);
            recollectArch();
            acceptArch(); ++calls;
            recollectArch();
            assert(!miningRun && !View().IsDone && calls==2 && parser->symbols[simulatedCounter].value==2);
            if (kind==7) assert(needRest==1);
            closeArch();
        }

        // A real cancel after a callback must prevent another automatic submit.
        openArch(3,0);
        simulatedReserve=5;
        ClickAt(frame->panel.miningTab);
        acceptArch();
        assert(DispatchInput(MOUSE_BUTTONRIGHT)==TRUE && !miningRun);
        recollectArch();
        assert(!View().IsDone);
        closeArch();

        openArch(5,0);
        simulatedReserve=5;
        ClickAt(frame->panel.miningTab);
        acceptArch();
        auto* oldMob=hero.mob;
        hero.mob=nullptr;
        recollectArch();
        assert(!miningRun && !View().IsDone);
        hero.mob=oldMob;
        closeArch();
    }

    // Ordinary dialogue exit and session replacement complete while the engine is still live.
    OpenMine();
    assert(liveViews==4 && liveMouseOwners==1 && PointerActive());
    ExitInfoSession(&nativeManager,nullptr);
    EndInfoSession(&nativeManager,nullptr);
    assert(!finalShutdown && !PointerActive() && liveViews==4);
    const int beforeSwitches=viewCreations;
    LoadSave(ogame,nullptr,1,1);
    OpenMine();
    NewGame(ogame,nullptr,0,zSTRING("New"));
    OpenMine();
    ChangeLevel(ogame,nullptr,zSTRING("Next"),zSTRING("Start"));
    OpenMine();
    GameDone(ogame,nullptr);
    assert(!finalShutdown && !liveViews);
    OpenMine();
    assert(viewCreations==beforeSwitches+16 && PointerActive());

    // Quit while the overlay is live, with no opportunity for a final plugin frame.
    const int beforeQuit=viewCreations;
    const auto quitRow=frame->panel.Row(0);
    InventoryMouse::MouseEvents::active->Inject({quitRow.x + 1, quitRow.y + 1}); // A held press is still owned.
    ManagerDone(&gameManager,nullptr);
    assert(!engineAlive && !ui && viewCreations==beforeQuit);
    // Even callbacks unexpectedly made by the native teardown cannot rearm the UI.
    Render();
    PollChoice();
    DispatchInput(MOUSE_BUTTONLEFT);
    Tick();
    StartInfoSession(&nativeManager,&hero);
    CollectOptions(&nativeManager,nullptr);
    GameDone(ogame,nullptr);
    ManagerDone(&gameManager,nullptr);
    assert(finalShutdown && !ui && !liveViews && !liveMouseOwners && viewCreations==beforeQuit);
    assert(input.enabled && nativeCursorCount==-1 && cursorWarps==0);

}
