#include "choice_panel.hpp"
#include "choice_handoff.hpp"
#include "mouse_win32.hpp"

#include <cstdio>
#include <memory>
#include <utility>

namespace GOTHIC_NAMESPACE {
namespace {

using namespace G2Interactions;
using Manager = oCInformationManager;
constexpr unsigned long Background = 0xFF171A12;
constexpr unsigned long Border = 0xFF987A51;
constexpr unsigned long Selected = 0xFF343526;
constexpr unsigned long Hover = 0xFF272B1D;
constexpr unsigned long Paper = 0xFFE7D3AB;
constexpr unsigned long Bright = 0xFFFFE6B9;

#include "choice_mouse.hpp"
#include "choice_trace.hpp"

zCOLOR Ink(unsigned long value) {
    zCOLOR color;
    color.dword = value;
    return color;
}

struct Visuals {
    zCView color{0, 0, 8192, 8192};
    zCView text{0, 0, 8192, 8192};
    zCView pointer{0, 0, 8192, 8192};

    Visuals() {
        color.InsertBack(zSTRING("G2NRIAX_SOLID.TGA"));
        color.SetAlphaBlendFunc(zRND_ALPHA_FUNC_BLEND);
        color.SetTransparency(255);
        pointer.InsertBack(zSTRING("G2NRI_CURSOR.TGA"));
        pointer.SetAlphaBlendFunc(zRND_ALPHA_FUNC_BLEND);
        pointer.SetTransparency(255);
    }

    void Fill(Box box, unsigned long ink) {
        if (box.w <= 0 || box.h <= 0) return;
        color.pposx = box.x;
        color.pposy = box.y;
        color.psizex = box.w;
        color.psizey = box.h;
        color.SetColor(Ink(ink));
        color.Blit();
    }

    void Text(Box row, const std::string& value, unsigned long ink) {
        auto color = Ink(ink);
        text.CreateText(text.anx(row.x + 5), text.any(row.y + 2), zSTRING(value.c_str()), 0, color, FALSE, TRUE);
    }
};

struct Frame {
    const zCViewDialogChoice* view{};
    const oCNpc* npc{};
    const oCInfo* info{};
    const oCWorld* world{};
    const zCFont* font{};
    Manager::zTInfoMgrMode mode{};
    int width{}, height{}, selected{};
    int scrollDelta{}, subtitleCeiling{};
    unsigned long generation{};
    std::vector<std::string> choices;
    Panel panel;
};

std::optional<Frame> frame;
std::unique_ptr<Visuals> visuals;
ChoiceMouse mouse;
Manager* manager = nullptr;
int loadDepth = 0;
bool rendering = false;
bool drewChoice = false;
ChoiceHandoff handoff;
unsigned long choiceGeneration = 0;
const zCViewDialogChoice* submittedView = nullptr;
unsigned long submittedGeneration = 0;
const oCWorld* nativeWorld = nullptr;
const oCNpc* nativeNpc = nullptr;
const oCNpc* nativePlayer = nullptr;
const oCMobInter* nativeMob = nullptr;
std::optional<Point> lastPointer;
bool keyboardHighlight = true;

void ResetHandoff() {
    handoff.Reset();
    submittedView = nullptr;
    nativeWorld = nullptr;
    nativeNpc = nativePlayer = nullptr;
    nativeMob = nullptr;
}

void RememberNativeContext() {
    nativeWorld = ogame ? ogame->GetGameWorld() : nullptr;
    nativeNpc = manager ? manager->Npc : nullptr;
    nativePlayer = player;
    nativeMob = player ? player->GetInteractMob() : nullptr;
}

void ReleaseView() {
    frame.reset();
    visuals.reset();
    mouse.Leave();
    lastPointer.reset();
    keyboardHighlight = true;
}

void UseNativeUI(const char* reason) {
    if (handoff.OwnsUI()) RememberNativeContext();
    handoff.Cancel();
    TraceChoice(reason, manager);
    ReleaseView();
}

bool HasFocus() { return InventoryMouse::HasFocus(hWndApp); }

int SubtitleCeiling() {
    int ceiling = 0;
    for (const auto layer : {oCGame::GAME_VIEW_CONVERSATION, oCGame::GAME_VIEW_AMBIENT, oCGame::GAME_VIEW_CINEMA}) {
        auto* view = ogame->array_view[layer];
        if (!view || !view->owner) continue;
        for (auto* node = view->textLines.GetNextInList(); node; node = node->GetNextInList()) {
            const auto* line = node->GetData();
            if (!line) continue;
            const int top = (std::max)(1, view->pposy + view->nay(line->posy) - 8);
            ceiling = ceiling ? (std::min)(ceiling, top) : top;
        }
    }
    return ceiling;
}

bool InventoryOwnsMouse() {
    if (player->inventory2.IsOpen() || zCMenu::GetActive()) return true;
    for (auto* node = oCItemContainer::contList.GetNextInList(); node; node = node->GetNextInList()) {
        auto* container = node->GetData();
        if (container && container->IsOpen()) return true;
    }
    return false;
}

std::optional<int> ScriptInt(const std::string& name, bool constant) {
    auto* symbol = parser ? parser->GetSymbol(zSTRING(name.c_str())) : nullptr;
    if (!symbol || symbol->type != zPAR_TYPE_INT || symbol->ele != 1
        || symbol->HasFlag(zPAR_FLAG_CLASSVAR) || bool(symbol->HasFlag(zPAR_FLAG_CONST)) != constant)
        return std::nullopt;
    int value = 0;
    symbol->GetValue(value, 0);
    return value;
}

std::string MiningScript(oCNpc& hero) {
    auto* mob = hero.GetInteractMob();
    if (!mob) return {};
    const auto name = std::string_view(mob->onStateFuncName.ToChar());
    if (!IsMiningScript(name)) return {};
    std::string result(name);
    for (auto& ch : result) if (ch >= 'a' && ch <= 'z') ch -= 'a' - 'A';
    const auto production = ScriptInt("PLAYER_MOBSI_PRODUCTION", false);
    if (!production || ScriptInt("MOBSI_" + result, true) != production) return {};
    return result;
}

bool CanPaint(zCViewDialogChoice* choice) {
    if (!handoff.OwnsUI() || loadDepth || !manager || !choice || choice != manager->DlgChoice || !ogame || !player || !screen
        || !zrenderer || !HasFocus() || ogame->IsOnPause() || InventoryOwnsMouse()) return false;
    if (manager->Player != player || !manager->Npc) return false;
    if (manager->Mode != Manager::INFO_MGR_MODE_INFO && manager->Mode != Manager::INFO_MGR_MODE_CHOICE) return false;
    const bool ownProduction = manager->Npc == player;
    if (ownProduction && MiningScript(*player).empty()) return false;
    if (!ownProduction && (manager->IsDone || manager->IsWaitingForEnd || manager->IsWaitingForScript)) return false;
    return choice->ViewParent && choice->ViewFont.Font && choice->Choices > 0 && choice->Choices <= 96
        && choice->ListTextLines.GetNumInList() == choice->Choices;
}

bool ReadyToChoose(zCViewDialogChoice& choice) {
    return !manager->IsDone && manager->IsWaitingForSelection
        && !manager->IsWaitingForEnd && !manager->IsWaitingForScript && !manager->IsWaitingForOpen
        && !manager->IsWaitingForClose && choice.HasOpened && !choice.HasClosed && choice.IsActive()
        && !choice.HasFinished() && choice.GetEnableHandleEvent();
}

std::string ExitDescriptor() {
    auto* symbol = parser ? parser->GetSymbol(zSTRING("DIALOG_ENDE")) : nullptr;
    if (!symbol || symbol->type != zPAR_TYPE_STRING || symbol->ele != 1
        || !symbol->HasFlag(zPAR_FLAG_CONST) || symbol->HasFlag(zPAR_FLAG_CLASSVAR)) return {};
    zSTRING text;
    symbol->GetValue(text, 0);
    return text.ToChar();
}

bool SameSession(const Frame& previous, const zCViewDialogChoice* choice) {
    return previous.view == choice && previous.npc == manager->Npc && previous.info == manager->Info
        && previous.font == choice->ViewFont.Font && previous.mode == manager->Mode
        && previous.world == ogame->GetGameWorld() && previous.width == screen->psizex
        && previous.height == screen->psizey;
}

bool SameChoices(const Frame& snapshot, zCViewDialogChoice& choice) {
    if (static_cast<int>(snapshot.choices.size()) != choice.Choices) return false;
    for (int i = 0; i < choice.Choices; ++i) {
        const auto* row = choice.ListTextLines[i];
        if (!row || snapshot.choices[i] != row->Text.ToChar()) return false;
    }
    return true;
}

void PaintCursor(Point point) {
    auto& sprite = visuals->pointer;
    if (!sprite.backTex) return;
    CURSORINFO cursor{};
    cursor.cbSize = sizeof(cursor);
    if (GetCursorInfo(&cursor) && (cursor.flags & CURSOR_SHOWING) && cursor.hCursor) return;
    const int size = std::clamp(screen->psizey / 42, 16, 48);
    sprite.pposx = point.x;
    sprite.pposy = point.y;
    sprite.psizex = sprite.psizey = size;
    sprite.Blit();
}

void PaintChoice(const Frame& current, zCFont* font) {
    auto& view = *visuals;
    const auto& panel = current.panel;
    const auto box = panel.frame;
    const auto point = mouse.Position();
    if (point != lastPointer) {
        lastPointer = point;
        keyboardHighlight = !point;
    }
    const auto highlight = panel.Highlight(point, keyboardHighlight, current.selected);

    const auto alpha = zrenderer->GetAlphaBlendSource();
    zrenderer->SetAlphaBlendSource(zRND_ALPHA_SOURCE_MATERIAL);
    view.Fill(box, Background);
    view.Fill({box.x, box.y, box.w, 1}, Border);
    view.Fill({box.x, box.Bottom() - 1, box.w, 1}, Border);
    view.Fill({box.x, box.y + 1, 1, box.h - 2}, Border);
    view.Fill({box.Right() - 1, box.y + 1, 1, box.h - 2}, Border);

    view.text.SetFont(font);
    view.text.pposx = view.text.pposy = 0;
    view.text.psizex = current.width;
    view.text.psizey = current.height;
    view.text.ClrPrintwin();
    for (int i = 0; i < panel.capacity && i + panel.offset < static_cast<int>(panel.lines.size()); ++i) {
        const auto& line = panel.lines[i + panel.offset];
        const auto row = panel.Row(i);
        const bool highlighted = highlight.row == line.choice;
        if (highlighted) view.Fill(row, keyboardHighlight ? Selected : Hover);
        view.Text(row, line.text, highlighted ? Bright : Paper);
    }
    if (const int max = panel.MaxOffset()) {
        const int height = box.h - 2 * panel.padding;
        const int thumb = (std::max)(8, height * panel.capacity / static_cast<int>(panel.lines.size()));
        const int x = box.Right() - panel.padding - 2;
        view.Fill({x, box.y + panel.padding, 2, height}, Selected);
        view.Fill({x, box.y + panel.padding + (height - thumb) * panel.offset / max, 2, thumb}, Border);
    }
    if (panel.exit >= 0) {
        const int size = std::clamp(panel.close.h * 2 / 3, 8, 20);
        const int stroke = size >= 11 ? 2 : 1;
        const int x = panel.close.x + (panel.close.w - size) / 2;
        const int y = panel.close.y + (panel.close.h - size) / 2;
        const auto ink = highlight.control == HighlightControl::Close ? Bright : Border;
        for (int i = 0; i <= size - stroke; ++i) {
            view.Fill({x + i, y + i, stroke, stroke}, ink);
            view.Fill({x + size - stroke - i, y + i, stroke, stroke}, ink);
        }
    }
    zrenderer->SetAlphaBlendSource(alpha);
    view.text.DrawItems();
    if (point) {
        zrenderer->SetAlphaBlendSource(zRND_ALPHA_SOURCE_MATERIAL);
        PaintCursor(*point);
        zrenderer->SetAlphaBlendSource(alpha);
    }
}

bool PrepareChoice(zCViewDialogChoice& view) {
    auto* font = view.ViewFont.Font;
    const int ceiling = SubtitleCeiling();
    if (!frame || !SameSession(*frame, &view) || !SameChoices(*frame, view)
        || frame->generation != choiceGeneration || frame->subtitleCeiling != ceiling) {
        frame.reset();
        std::vector<std::string> choices;
        choices.reserve(view.Choices);
        for (int i = 0; i < view.Choices; ++i) {
            auto* row = view.ListTextLines[i];
            if (!row || row->Text.Length() > 1024) return false;
            choices.emplace_back(row->Text.ToChar());
        }
        const int exit = manager->Mode == Manager::INFO_MGR_MODE_INFO
            ? ExitIndex(choices, manager->IndexBye, ExitDescriptor()) : -1;
        const auto measure = [font](std::string_view word) {
            return font->GetFontX(zSTRING(std::string(word).c_str()));
        };
        auto panel = BuildPanel(screen->psizex, screen->psizey, font->GetFontY(), choices, exit, measure, ceiling);
        if (!panel) return false;
        panel->Follow(view.ChoiceSelected);
        frame.emplace(Frame{&view, manager->Npc, manager->Info, ogame->GetGameWorld(), font, manager->Mode,
                            screen->psizex, screen->psizey, view.ChoiceSelected, 0, ceiling,
                            choiceGeneration,
                            std::move(choices), std::move(*panel)});
    }
    if (frame->selected != view.ChoiceSelected) {
        frame->selected = view.ChoiceSelected;
        frame->panel.Follow(frame->selected);
        frame->scrollDelta = 0;
    }
    auto& panel = frame->panel;
    panel.offset = std::clamp(panel.offset + std::exchange(frame->scrollDelta, 0), 0, panel.MaxOffset());
    if (!visuals) visuals = std::make_unique<Visuals>();
    return visuals->color.backTex != nullptr;
}

// Invalidate painted rows when the native manager repopulates either list.
void __fastcall CollectOptions(Manager*, void*);
auto CollectHook = Union::CreateHook(SIGNATURE_OF(&Manager::CollectInfos), &CollectOptions, Union::HookType::Hook_Detours);
void __fastcall CollectOptions(Manager* self, void* edx) {
    manager = self;
    ++choiceGeneration;
    if (!handoff.OwnsUI()) TraceChoice("collect-infos", self);
    CollectHook(self, edx);
}

int __fastcall CollectSubchoices(Manager*, oCInfo*);
auto CollectSubchoicesHook = Union::CreateHook(SIGNATURE_OF(&Manager::CollectChoices),
    &CollectSubchoices, Union::HookType::Hook_Detours);
int __fastcall CollectSubchoices(Manager* self, oCInfo* info) {
    manager = self;
    ++choiceGeneration;
    if (!handoff.OwnsUI()) TraceChoice("collect-choices", self);
    return CollectSubchoicesHook(self, info);
}

void __fastcall AcceptInfo(Manager*, oCInfo*);
auto AcceptInfoHook = Union::CreateHook(
    SIGNATURE_OF(static_cast<void(__fastcall Manager::*)(oCInfo*)>(&Manager::OnInfo)),
    &AcceptInfo, Union::HookType::Hook_Detours);
void __fastcall AcceptInfo(Manager* self, oCInfo* info) {
    if (self == manager && info && self->Mode == Manager::INFO_MGR_MODE_INFO) handoff.Confirm();
    TraceChoice("native-info", self);
    AcceptInfoHook(self, info);
}

void __fastcall AcceptSubchoice(Manager*, oCInfoChoice*);
auto AcceptSubchoiceHook = Union::CreateHook(
    SIGNATURE_OF(static_cast<void(__fastcall Manager::*)(oCInfoChoice*)>(&Manager::OnChoice)),
    &AcceptSubchoice, Union::HookType::Hook_Detours);
void __fastcall AcceptSubchoice(Manager* self, oCInfoChoice* choice) {
    if (self == manager && choice && self->Mode == Manager::INFO_MGR_MODE_CHOICE) handoff.Confirm();
    TraceChoice("native-choice", self);
    AcceptSubchoiceHook(self, choice);
}

bool CurrentFrame(zCViewDialogChoice* choice) {
    return frame && CanPaint(choice) && SameSession(*frame, choice) && SameChoices(*frame, *choice)
        && frame->generation == choiceGeneration;
}

void __fastcall TrackManager(Manager*, void*);
auto UpdateHook = Union::CreateHook(SIGNATURE_OF(&Manager::Update), &TrackManager, Union::HookType::Hook_Detours);
void __fastcall TrackManager(Manager* self, void* edx) {
    manager = self;
    UpdateHook(self, edx);
    auto* choice = self->DlgChoice;
    if (frame && !CurrentFrame(choice)) ReleaseView();
    if (handoff.OwnsUI()) return;
    if (!ogame || ogame->GetGameWorld() != nativeWorld || player != nativePlayer
        || (self->Npc && self->Npc != nativeNpc)
        || (nativeMob && player->GetInteractMob() && player->GetInteractMob() != nativeMob)) {
        ResetHandoff();
        return;
    }
    const bool rebuilt = submittedView != choice || submittedGeneration != choiceGeneration;
    const auto outcome = handoff.Observe(GetTickCount64(), rebuilt, choice && ReadyToChoose(*choice));
    switch (outcome) {
    case ChoiceHandoff::Outcome::Complete:
        TraceChoice("native-ready", self);
        ResetHandoff();
        break;
    case ChoiceHandoff::Outcome::MissingCallback:
        UseNativeUI("no-native-callback");
        break;
    case ChoiceHandoff::Outcome::Replaced:
        UseNativeUI("view-replaced-before-callback");
        break;
    case ChoiceHandoff::Outcome::Stalled:
        UseNativeUI("native-not-ready");
        break;
    case ChoiceHandoff::Outcome::Unchanged:
        break;
    }
}

void __fastcall EndInfoSession(Manager*, void*);
auto EndInfoHook = Union::CreateHook(SIGNATURE_OF(&Manager::OnTermination), &EndInfoSession, Union::HookType::Hook_Detours);
void __fastcall EndInfoSession(Manager* self, void* edx) {
    TraceChoice("native-termination", self);
    if (handoff.State() == ChoiceHandoff::Phase::Pending) UseNativeUI("termination-without-callback");
    else if (handoff.State() == ChoiceHandoff::Phase::Confirmed) ResetHandoff();
    ReleaseView();
    mouse.Leave(true);
    EndInfoHook(self, edx);
}

// Keep the native draw traversal and its opening/closing bookkeeping.
zCViewDialogChoice* suppressedChoice = nullptr;

void __fastcall PaintNativeTexture(zCViewDraw*, void*);
auto NativeTextureHook = Union::CreateHook(SIGNATURE_OF(&zCViewDraw::BlitTexture),
    &PaintNativeTexture, Union::HookType::Hook_Detours);
void __fastcall PaintNativeTexture(zCViewDraw* self, void* edx) {
    if (self != suppressedChoice) NativeTextureHook(self, edx);
}

void __fastcall PaintNativeText(zCViewDialogChoice*, void*);
auto NativeTextHook = Union::CreateHook(SIGNATURE_OF(&zCViewDialogChoice::BlitText),
    &PaintNativeText, Union::HookType::Hook_Detours);
void __fastcall PaintNativeText(zCViewDialogChoice* self, void* edx) {
    if (self != suppressedChoice) NativeTextHook(self, edx);
}

template<class DrawNative>
void DrawChoicePass(zCViewDraw* self, DrawNative native) {
    auto* choice = manager ? manager->DlgChoice : nullptr;
    if (!choice || self != choice || suppressedChoice == choice || !CanPaint(choice) || !PrepareChoice(*choice)) {
        native();
        return;
    }
    const auto previous = std::exchange(suppressedChoice, choice);
    native();
    suppressedChoice = previous;
    if (!frame) return;
    mouse.Prepare();
    PaintChoice(*frame, choice->ViewFont.Font);
    drewChoice = true;
}

void __fastcall DrawChoice(zCViewDraw*, void*);
auto DrawHook = Union::CreateHook(SIGNATURE_OF(&zCViewDraw::Draw), &DrawChoice, Union::HookType::Hook_Detours);
void __fastcall DrawChoice(zCViewDraw* self, void* edx) {
    DrawChoicePass(self, [&] { DrawHook(self, edx); });
}

void __fastcall BlitChoice(zCViewPrint*, void*);
auto BlitHook = Union::CreateHook(SIGNATURE_OF(&zCViewPrint::Blit), &BlitChoice, Union::HookType::Hook_Detours);
void __fastcall BlitChoice(zCViewPrint* self, void* edx) {
    DrawChoicePass(self, [&] { BlitHook(self, edx); });
}

void __fastcall GameRender(oCGame*, void*);
auto RenderHook = Union::CreateHook(SIGNATURE_OF(&oCGame::Render), &GameRender, Union::HookType::Hook_Detours);
void __fastcall GameRender(oCGame* game, void* edx) {
    const bool outer = !rendering && game == ogame;
    if (outer) {
        rendering = true;
        drewChoice = false;
    }
    RenderHook(game, edx);
    if (outer) {
        rendering = false;
        if (!drewChoice) ReleaseView();
    }
}

int __cdecl DispatchInput(int);
auto InputHook = Union::CreateHook(reinterpret_cast<void*>(0x007A5590), &DispatchInput, Union::HookType::Hook_Detours);
int __cdecl DispatchInput(int key) {
    const int code = key & 0x7fff;
    if (key == KEY_ESCAPE && (frame || !handoff.OwnsUI())) UseNativeUI("escape");
    if ((key == KEY_RETURN || key == KEY_NUMPADENTER) && (frame || !handoff.OwnsUI()))
        TraceChoice("native-enter", manager);
    if (code == KEY_UP || code == KEY_DOWN || code == KEY_LEFT || code == KEY_RIGHT) {
        lastPointer = mouse.Position();
        keyboardHighlight = true;
    }
    if (code == MOUSE_BUTTONLEFT || code == MOUSE_WHEELUP || code == MOUSE_WHEELDOWN) {
        auto* choice = manager ? manager->DlgChoice : nullptr;
        if (mouse.BlocksNative() || CurrentFrame(choice)) return TRUE;
    }
    return InputHook(key);
}

void ClickChoice(zCViewDialogChoice& choice, Point point) {
    const auto selected = frame->panel.Hit(point);
    if (!selected) return;
    if (frame->panel.close.Contains(point)
        && ExitIndex(frame->choices, manager->IndexBye, ExitDescriptor()) != *selected) return;
    choice.Select(*selected);
    if (choice.ChoiceSelected != *selected) {
        UseNativeUI("selection-refused");
        return;
    }
    RememberNativeContext();
    submittedView = &choice;
    submittedGeneration = choiceGeneration;
    handoff.Begin(GetTickCount64());
    TraceChoice("manual-submit", manager, *selected);
    ReleaseView();
    const int handled = choice.HandleEvent(KEY_RETURN);
    TraceChoice("manual-return", manager, handled);
    if (!handled && handoff.State() == ChoiceHandoff::Phase::Pending) UseNativeUI("native-rejected");

}

void __cdecl PollChoice();
auto PollHook = Union::CreateHook(reinterpret_cast<void*>(0x007A55C0), &PollChoice, Union::HookType::Hook_Detours);
void __cdecl PollChoice() {
    auto* choice = manager ? manager->DlgChoice : nullptr;
    const bool lostFocus = mouse.TakeFocusLoss();
    if (!CurrentFrame(choice) || lostFocus) {
        if (lostFocus && (frame || !handoff.OwnsUI())) UseNativeUI("focus-loss");
        mouse.Leave();
    } else {
        mouse.Prepare();
    }
    PollHook();
    mouse.AfterNativePoll();

    choice = manager ? manager->DlgChoice : nullptr;
    if (mouse.TakeFocusLoss()) {
        if (frame || !handoff.OwnsUI()) UseNativeUI("focus-loss");
        mouse.Leave();
        return;
    }
    if (!CurrentFrame(choice)) return;
    const auto actions = mouse.Take();
    if (!ReadyToChoose(*choice)) return;
    // Resolve the click against the last painted frame, before applying wheel movement.
    if (actions.click) {
        ClickChoice(*choice, *actions.click);
        return;
    }
    if (actions.wheelAt && frame->panel.frame.Contains(*actions.wheelAt))
        frame->scrollDelta = std::clamp(frame->scrollDelta - 3 * actions.wheel, -96, 96);

}

struct LoadScope {
    LoadScope() {
        ++loadDepth;
        ResetHandoff();
        ReleaseView();
        mouse.Leave(true);
    }
    ~LoadScope() { manager = nullptr; --loadDepth; }
};

void __fastcall NewGame(oCGame*, void*, int, const zSTRING&);
auto NewGameHook = Union::CreateHook(SIGNATURE_OF(&oCGame::LoadGame), &NewGame, Union::HookType::Hook_Detours);
void __fastcall NewGame(oCGame* game, void* edx, int slot, const zSTRING& level) {
    const LoadScope loading;
    NewGameHook(game, edx, slot, level);
}

void __fastcall LoadSave(oCGame*, void*, int, zBOOL);
auto LoadSaveHook = Union::CreateHook(SIGNATURE_OF(&oCGame::LoadSavegame), &LoadSave, Union::HookType::Hook_Detours);
void __fastcall LoadSave(oCGame* game, void* edx, int slot, zBOOL globals) {
    const LoadScope loading;
    LoadSaveHook(game, edx, slot, globals);
}

void __fastcall ChangeLevel(oCGame*, void*, const zSTRING&, const zSTRING&);
auto ChangeLevelHook = Union::CreateHook(SIGNATURE_OF(&oCGame::ChangeLevel), &ChangeLevel, Union::HookType::Hook_Detours);
void __fastcall ChangeLevel(oCGame* game, void* edx, const zSTRING& level, const zSTRING& start) {
    const LoadScope loading;
    ChangeLevelHook(game, edx, level, start);
}

void __fastcall GameDone(oCGame*, void*);
auto DoneHook = Union::CreateHook(SIGNATURE_OF(&oCGame::Done), &GameDone, Union::HookType::Hook_Detours);
void __fastcall GameDone(oCGame* game, void* edx) {
    const LoadScope loading;
    DoneHook(game, edx);
}

} // namespace
} // namespace GOTHIC_NAMESPACE
