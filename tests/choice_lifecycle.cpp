#include <array>
#include <cassert>
#include <cstring>
#include <map>
#include <string>
#include <vector>
#include <cstdint>
#define __fastcall
#define __cdecl
#define SIGNATURE_OF(...) nullptr
#define GOTHIC_NAMESPACE mock
namespace Union {
enum class HookType {Hook_Detours};
template<class T> struct Hook {
    T ptr{};
    template<class... A> decltype(auto) operator()(A... args) {return ptr(args...);}
};
template<class T> auto CreateHook(void*, T, HookType) {return Hook<T>{};}
}
namespace mock {
constexpr int FALSE=0,TRUE=1,GA_ROOT=1,VK_LBUTTON=2,CURSOR_SHOWING=1;
constexpr int KEY_ESCAPE=1,KEY_RETURN=28,KEY_NUMPADENTER=156,
    MOUSE_BUTTONLEFT=522,MOUSE_WHEELUP=518,MOUSE_WHEELDOWN=519;
constexpr int zPAR_TYPE_INT=2,zPAR_TYPE_STRING=3,zPAR_TYPE_FUNC=5,zPAR_FLAG_CONST=1,zPAR_FLAG_CLASSVAR=4;
constexpr int zRND_ALPHA_FUNC_BLEND=1,zRND_ALPHA_SOURCE_MATERIAL=2;
using HWND=void*;
using zBOOL=int;
struct POINT{int x,y;};
struct RECT{int left,top,right,bottom;};
struct CURSORINFO{unsigned cbSize,flags;void* hCursor;};
bool focus=true, down=false;
POINT cursor{};
HWND hWndApp=reinterpret_cast<HWND>(1);
HWND GetForegroundWindow(){return focus?hWndApp:nullptr;}
HWND GetAncestor(HWND wnd,int){return wnd;}
bool GetCursorPos(POINT* p){*p=cursor;return true;}
bool ScreenToClient(HWND,POINT*){return true;}
bool GetClientRect(HWND,RECT* p){*p={0,0,1920,1080};return true;}
bool PtInRect(const RECT* r,POINT p){return p.x>=0&&p.x<r->right&&p.y>=0&&p.y<r->bottom;}
int MulDiv(int a,int b,int c){return a*b/c;}
int GetAsyncKeyState(int){return down?0x8000:0;}
bool GetCursorInfo(CURSORINFO*){return true;}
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
    int GetFontX(const zSTRING& value){return value.Length()*9;}
    int GetFontY(){return 16;}
} font;
struct zCView{
    zCView* owner{};
    void* backTex{};
    int pposx{},pposy{},psizex{1920},psizey{1080};
    struct List {
        List* GetNextInList(){return nullptr;}
        struct Line {int posy;};
        Line* GetData(){return nullptr;}
    } textLines;
    zCView()=default;
    zCView(int,int,int,int){}
    void InsertBack(const zSTRING&){backTex=this;}
    void SetAlphaBlendFunc(int){}
    void SetTransparency(int){}
    void SetColor(zCOLOR){}
    void Blit(){}
    void CreateText(int,int,const zSTRING&,float,zCOLOR&,int,int){}
    void SetFont(zCFont*){}
    void ClrPrintwin(){}
    void DrawItems(){}
    int anx(int value){return value;}
    int any(int value){return value;}
    int nay(int value){return value;}
} screenStorage;
zCView* screen=&screenStorage;
struct Renderer{int GetAlphaBlendSource(){return 0;} void SetAlphaBlendSource(int){} } renderer;
Renderer* zrenderer=&renderer;
struct zCViewDraw {};
struct zCViewPrint : zCViewDraw {void Blit(){}};
struct NativeLine {zSTRING Text;};
struct zCViewDialogChoice : zCViewPrint {
    void* ViewParent{this};
    int HasOpened=1, HasClosed=0, IsDone=0, Choices=0, ChoiceSelected=0;
    struct {zCFont* Font=&font;} ViewFont;
    struct Array:std::vector<NativeLine*>{int GetNumInList() const {return static_cast<int>(size());}} ListTextLines;
    int IsActive(){return !IsDone;}
    int HasFinished(){return IsDone;}
    int GetEnableHandleEvent(){return !IsDone;}
    void Select(int index){assert(index>=0&&index<Choices);ChoiceSelected=index;}
    int HandleEvent(int key){if(key==KEY_RETURN){IsDone=1;return 1;}return 0;}
    void AddChoice(zSTRING&,int){}
};
struct zCMenu { static void* GetActive(){return nullptr;} };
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
struct oCNpc{
    oCMobInter* mob{};
    auto* GetInteractMob(){return mob;}
    struct {bool open=false; bool IsOpen(){return open;}} inventory2;
} hero,npc;
oCNpc* player=&hero;
struct oCInfo {
    struct {zSTRING description; int information=0;} pd;
    int instance=0;
    zSTRING& GetText(){return pd.description;}
    void Info(){}
};
struct oCInfoManager{
    oCInfo* GetInfoUnimportant(oCNpc*,oCNpc*,int){return nullptr;}
};
struct oCInformationManager {
    enum zTInfoMgrMode{INFO_MGR_MODE_IMPORTANT,INFO_MGR_MODE_INFO,INFO_MGR_MODE_CHOICE,INFO_MGR_MODE_TRADE};
    zCViewDialogChoice* DlgChoice{};
    oCNpc* Player=&hero;
    oCNpc* Npc=&npc;
    oCInfo* Info{};
    int IsDone=0,IsWaitingForSelection=1,IsWaitingForEnd=0,IsWaitingForScript=0,IsWaitingForOpen=0,IsWaitingForClose=0,IndexBye=2;
    zTInfoMgrMode Mode=INFO_MGR_MODE_INFO;
    void CollectInfos(){}
    void Update(){}
    void OnTermination(){}
    void OnInfo(oCInfo*){}
} nativeManager;
struct oCGame{
    enum{GAME_VIEW_CONVERSATION,GAME_VIEW_AMBIENT,GAME_VIEW_CINEMA};
    zCView* array_view[3]{};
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
    bool HasFlag(int flag){return (flags&flag)!=0;}
    void GetValue(int& out,int){out=value;}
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
    int GetIndex(const zSTRING& name){return ids.contains(name.text)?ids[name.text]:-1;}
} parserStorage;
Parser* parser=&parserStorage;
}
namespace InventoryMouse {
bool HasFocus(void*) { return mock::focus; }
}
#include "Plugin.ipp"

using namespace mock;
int nativeTextures=0, nativeTexts=0, originalKeys=0, digs=0, exhausted=0, skill=0, exits=0;
int reserve=2;
bool drawVisible=true;
zCViewDialogChoice views[2];
NativeLine lines[3];
oCInfo options[3];
oCInfoManager rawManager;
std::array<int,3> rows{0,1,2};
int activeView=0;

void Render() { GameRender(ogame, nullptr); }
void Tick() { TrackManager(&nativeManager, nullptr); }
auto& View() { return *nativeManager.DlgChoice; }
void MovePointer(G2Interactions::Box box) {
    cursor={box.x+1,box.y+1};
}
void ClickAt(G2Interactions::Box box) {
    MovePointer(box);
    mouse.Inject({cursor.x,cursor.y});
    PollChoice();
    assert(DispatchInput(MOUSE_BUTTONLEFT | 0x8000) == TRUE);
    mouse.Release();
}
void OpenMine() {
    nativeManager.Npc = &hero;
    nativeManager.IsDone = 0;
    nativeManager.IsWaitingForSelection = 0;
    nativeManager.IsWaitingForClose = 0;
    nativeManager.IsWaitingForOpen = 1;
    hero.mob = &vein;
    parser->symbols["PLAYER_MOBSI_PRODUCTION"].value = 17;
    View().HasOpened = 0;
    CollectOptions(&nativeManager,nullptr);
}
void Ready() {
    nativeManager.IsWaitingForSelection = 1;
    nativeManager.IsWaitingForOpen = 0;
    View().HasOpened = 1;
    Render();
    assert(frame);
}

int main() {
    // Synthetic bytecode, just sufficient to exercise the production fingerprint gate.
    std::vector<unsigned char> data(2400000);
    const auto set = [&](const Fingerprint& f, std::array<unsigned char,5> tail) {
        std::copy(tail.begin(),tail.end(),data.begin()+f.offset+f.length-5);
        parser->symbols[f.symbol]={zPAR_TYPE_FUNC,1,f.offset,zPAR_FLAG_CONST,{}};
    };
    const auto& gold = ores[1];
    set(gold.open,{117,45,0,216,153});
    set(gold.action,{66,194,1,68,0});
    set(gold.vein,{244,93,0,94,210});
    set({"B_ENDPRODUCTIONDIALOG",1710213,49,0x95711dbau},{145,250,1,82,207});
    parser->stack={data.data(),static_cast<int>(data.size())};
    parser->symbols["DIALOG_ENDE"]={zPAR_TYPE_STRING,1,0,zPAR_FLAG_CONST,zSTRING("Leave")};
    parser->symbols["PLAYER_MOBSI_PRODUCTION"]={zPAR_TYPE_INT,1,0,0,{}};
    parser->symbols["MOBSI_GOLDHACKEN"]={zPAR_TYPE_INT,1,17,zPAR_FLAG_CONST,{}};
    parser->ids["PC_GOLDHACKEN_ADDON_HOUR"]=1;
    parser->ids["PC_GOLDHACKEN_ADDON_HOUR_INFO"]=111;
    nativeManager.DlgChoice=&views[0];
    options[0].pd.description=zSTRING("Chance");
    options[1].pd.description=zSTRING("Dig");
    options[1].instance=1;
    options[1].pd.information=111;
    options[2].pd.description=zSTRING("Leave");
    NativeTextureHook.ptr=[](zCViewDraw*,void*){++nativeTextures;};
    NativeTextHook.ptr=[](zCViewDialogChoice*,void*){++nativeTexts;};
    BlitHook.ptr=[](zCViewPrint*,void*){
        PaintNativeTexture(&View(),nullptr);
        PaintNativeText(&View(),nullptr);
    };
    DrawHook.ptr=[](zCViewDraw*,void*){ BlitChoice(&View(),nullptr); };
    InputHook.ptr=[](int){++originalKeys;return 0;};
    PollHook.ptr=[](){assert(DispatchInput(MOUSE_BUTTONLEFT)==TRUE);};
    RenderHook.ptr=[](oCGame*,void*){if(drawVisible) DrawChoice(&View(),nullptr);};
    ReadOptionHook.ptr=[](oCInfoManager*,void*,oCNpc*,oCNpc*,int i){return &options[rows[i]];};
    AddOptionHook.ptr=[](zCViewDialogChoice* view,zSTRING& text,int){
        auto& line=lines[view->Choices++];
        line.Text=text;
        view->ListTextLines.push_back(&line);
    };
    CollectHook.ptr=[](Manager* m,void*){
        View().ListTextLines.clear();
        View().Choices=0;
        for(int i=0;i<3;i++){
            auto* info=ReadOption(&rawManager,nullptr,m->Npc,m->Player,i);
            AddOption(&View(),info->pd.description,0);
        }
    };
    AcceptInfoHook.ptr=[](Manager*,oCInfo* info){
        if(info==&options[0]) ++skill;
        else if(info==&options[2]) ++exits;
        else if(reserve>0) {--reserve;++digs;}
        else {
            ++exhausted;
            parser->symbols["PLAYER_MOBSI_PRODUCTION"].value=0;
            nativeManager.IsDone=1;
        }
    };
    EndInfoHook.ptr=[](Manager*,void*){};
    UpdateHook.ptr=[](Manager* m,void*){
        if(View().IsDone) {
            AcceptInfo(m,&options[rows[View().ChoiceSelected]]);
            View().IsDone=0;
            m->IsWaitingForSelection=0;
            m->IsWaitingForClose=1;
            m->IsDone=1; // Transient manager reset.
        }
    };
    auto rebuild = [] {
        drawVisible=false;
        EndInfoSession(&nativeManager,nullptr);
        Render();
        assert(!frame);
        activeView=1-activeView;
        nativeManager.DlgChoice=&views[activeView];
        View().IsDone=0;
        nativeManager.IsDone=0;
        nativeManager.IsWaitingForClose=0;
        nativeManager.Npc=&hero;
        rows={1,0,2}; // Native order can change with the new view.
        drawVisible=true;
        nativeManager.IsWaitingForOpen=1;
        View().HasOpened=0;
        CollectOptions(&nativeManager,nullptr);
        Render();
        assert(frame);
        Ready();
    };

    Tick();
    CollectOptions(&nativeManager,nullptr);
    Render();
    assert(frame && !frame->panel.miningTab.w);
    View().Select(1);
    ClickAt(frame->panel.Row(2)); // NPC: hit row, not keyboard-selected row.
    Tick();
    assert(exits==1 && digs==0);
    OpenMine();
    Render();
    assert(frame && nativeTextures==0 && nativeTexts==0);
    ClickAt(frame->panel.Row(1)); // Intro never dispatches action.
    assert(!View().IsDone);
    Ready();

    View().Select(1);
    ClickAt(frame->panel.Row(2)); // Leave with Dig still selected.
    Tick();
    assert(exits==2 && digs==0);
    nativeManager.IsWaitingForClose=0;
    nativeManager.IsDone=0;
    Ready();
    View().Select(1);
    ClickAt(frame->panel.Row(0)); // Check skill with Dig still selected.
    Tick();
    assert(skill==1 && digs==0);
    rebuild();

    View().Select(1); // The rebuilt row 1 is Check skill.
    MovePointer(frame->panel.miningTab);
    Render();
    assert(skill==1 && !mining.Active());
    ClickAt(frame->panel.miningTab);
    assert(mining.Active() && View().IsDone && View().ChoiceSelected==0);
    assert(DispatchInput(MOUSE_BUTTONLEFT | 0x8000)==1 && skill==1);
    Tick();
    assert(digs==1);
    rebuild();
    assert(mining.Active() && nativeTextures==0 && nativeTexts==0);
    PollChoice();
    Tick();
    assert(digs==2 && skill==1);
    rebuild();
    PollChoice(); Tick();
    assert(digs==2 && exhausted==1 && !mining.Active());
    Render();
    assert(!frame && nativeTextures==1 && nativeTexts==1);

    reserve=2;
    OpenMine(); Ready(); ClickAt(frame->panel.miningTab);
    Tick(); rebuild();
    ClickAt(frame->panel.miningTab); // Stop instead of another mine action.
    assert(!mining.Active() && !View().IsDone);
    ClickAt(frame->panel.Row(0)); Tick();
    assert(!mining.Active() && digs==4);
    rebuild();
    const auto edge=frame->panel.frame;
    ClickAt({edge.x, edge.Bottom()-2, 1, 1});
    assert(!View().IsDone);
    assert(DispatchInput(KEY_RETURN)==0 && originalKeys==1);
    { const LoadScope load; assert(!frame && !mining.Active()); }
}
