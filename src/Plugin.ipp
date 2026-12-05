#include "choice_panel.hpp"
#include "mining.hpp"
#include "mouse_win32.hpp"

#include <cstdint>
#include <iterator>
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
    int miningRow = -1;
    unsigned long bindingGeneration{};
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
MiningRun mining;
std::optional<MiningSite> runningSite;

struct Binding {
    int row, instance, action;
    std::string text;
};
std::vector<Binding> bindings;
const zCViewDialogChoice* boundView = nullptr;
Manager* collector = nullptr;
const oCInfo* pendingInfo = nullptr;
unsigned long bindingGeneration = 0;

void StopMining() {
    mining.Stop();
    runningSite.reset();
}

void ReleaseView() {
    frame.reset();
    visuals.reset();
    mouse.Leave();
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
    if (loadDepth || !manager || !choice || choice != manager->DlgChoice || !ogame || !player || !screen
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

struct Fingerprint {
    const char* symbol;
    int offset, length;
    std::uint32_t hash;
};

struct OreScript {
    const char* state;
    Fingerprint open, action, vein;
};

// Russian 2.7.5.2. An unknown or changed script keeps its manual choices.
constexpr OreScript ores[]{
    {"ERZHACKEN", {"ERZHACKEN_S1", 2141988, 81, 0x389f2372u},
     {"PC_ERZHACKEN_ADDON_HOUR_INFO", 2142266, 555, 0x08c0f61cu},
     {"B_ERZMOB_BESTIMMUNG", 2131102, 10886, 0x2e7cf587u}},
    {"GOLDHACKEN", {"GOLDHACKEN_S1", 2170143, 81, 0xe127c00au},
     {"PC_GOLDHACKEN_ADDON_HOUR_INFO", 2170421, 555, 0x803cea10u},
     {"B_GOLDMOB_BESTIMMUNG", 2166601, 3542, 0x7757a94cu}},
    {"EISENERZHACKEN", {"EISENERZHACKEN_S1", 2128789, 81, 0xc261b5a3u},
     {"PC_EISENERZHACKEN_ADDON_HOUR_INFO", 2129067, 555, 0x76df7b66u},
     {"B_EISENERZMOB_BESTIMMUNG", 2125476, 3313, 0x31435611u}},
    {"ROTESERZHACKEN", {"ROTESERZHACKEN_S1", 2333950, 81, 0x896bc501u},
     {"PC_ROTESERZHACKEN_ADDON_HOUR_INFO", 2334228, 555, 0x1e8d0d67u},
     {"B_REDOREMOB_BESTIMMUNG", 2331765, 2185, 0x9dd65213u}},
    {"SCHWARZESERZHACKEN", {"SCHWARZESERZHACKEN_S1", 2398431, 81, 0x1b193037u},
     {"PC_SCHWARZESERZHACKEN_ADDON_HOUR_INFO", 2398709, 555, 0xed9bbd07u},
     {"B_BLACKOREMOB_BESTIMMUNG", 2395009, 3422, 0x4c063890u}}
};

bool MatchesScript(const Fingerprint& function) {
    auto* symbol = parser->GetSymbol(zSTRING(function.symbol));
    if (!symbol || symbol->type != zPAR_TYPE_FUNC || !symbol->HasFlag(zPAR_FLAG_CONST)) return false;
    int offset = -1;
    symbol->GetStackPos(offset, 0);
    const auto& bytecode = parser->stack;
    if (offset != function.offset || !bytecode.stack || bytecode.stacksize < offset + function.length) return false;
    std::uint32_t hash = 2166136261u;
    for (int i = 0; i < function.length; ++i) {
        hash = (hash ^ static_cast<unsigned char>(bytecode.stack[offset + i])) * 16777619u;
    }
    return hash == function.hash;
}

struct MineAction { MiningSite site; int row; };

std::optional<MineAction> CurrentMine(const zCViewDialogChoice& view, const std::vector<std::string>& choices) {
    if (!parser || manager->Npc != player || manager->Mode != Manager::INFO_MGR_MODE_INFO || boundView != &view)
        return std::nullopt;
    auto* mob = player->GetInteractMob();
    if (!mob) return std::nullopt;
    const auto name = MiningScript(*player);
    const auto production = ScriptInt("PLAYER_MOBSI_PRODUCTION", false);
    if (name.empty() || !production) return std::nullopt;
    const auto* ore = std::find_if(std::begin(ores), std::end(ores), [&](const auto& entry) {
        return name == entry.state;
    });
    if (ore == std::end(ores)) return std::nullopt;
    const int action = parser->GetIndex(zSTRING(ore->action.symbol));
    const int instance = parser->GetIndex(zSTRING(("PC_" + name + "_ADDON_HOUR").c_str()));
    if (instance < 0 || action < 0) return std::nullopt;
    std::optional<int> row;
    for (const auto& binding : bindings) {
        if (binding.instance != instance || binding.action != action) continue;
        if (row || binding.row < 0 || binding.row >= static_cast<int>(choices.size())
            || binding.text != choices[binding.row]) return std::nullopt;
        row = binding.row;
    }
    if (!row || !MatchesScript(ore->open) || !MatchesScript(ore->action) || !MatchesScript(ore->vein)
        || !MatchesScript({"B_ENDPRODUCTIONDIALOG", 1710213, 49, 0x95711dbau})) return std::nullopt;
    return MineAction{{ogame->GetGameWorld(), player, mob, *production, instance, action}, *row};
}

bool SameVein() {
    if (!runningSite || !ogame || !player || runningSite->world != ogame->GetGameWorld()
        || runningSite->player != player || ScriptInt("PLAYER_MOBSI_PRODUCTION", false) != runningSite->production)
        return false;
    const auto* mob = player->GetInteractMob();
    return runningSite->mob == mob || (!mob && mining.ObservedAction());
}

std::string MiningLabel(bool active) {
    const wchar_t* label = active ? L"Остановить" : L"Добыть всю руду";
    char text[64]{};
    return WideCharToMultiByte(1251, 0, label, -1, text, sizeof(text), nullptr, nullptr) > 0
        ? std::string(text) : std::string{};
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
    const bool overTab = point && panel.miningTab.Contains(*point);
    const auto hovered = point && !panel.close.Contains(*point) ? panel.Hit(*point) : std::nullopt;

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
        if (!overTab && line.choice == current.selected) view.Fill(row, Selected);
        else if (hovered == line.choice) view.Fill(row, Hover);
        view.Text(row, line.text, (!overTab && line.choice == current.selected) || hovered == line.choice ? Bright : Paper);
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
        const auto ink = point && panel.close.Contains(*point) ? Bright : Border;
        for (int i = 0; i <= size - stroke; ++i) {
            view.Fill({x + i, y + i, stroke, stroke}, ink);
            view.Fill({x + size - stroke - i, y + i, stroke, stroke}, ink);
        }
    }
    if (panel.miningTab.w) {
        const auto tab = panel.miningTab;
        const bool over = point && tab.Contains(*point);
        for (int y = 0; y < tab.h; ++y) {
            const int chamfer = (std::max)(0, 5 - y);
            view.Fill({tab.x + chamfer, tab.y + y, tab.w - 2 * chamfer, 1}, over ? Hover : Background);
            view.Fill({tab.x + chamfer, tab.y + y, 1, 1}, Border);
            view.Fill({tab.Right() - chamfer - 1, tab.y + y, 1, 1}, Border);
        }
        view.Fill({tab.x + 5, tab.y, tab.w - 10, 1}, Border);
        view.Text({tab.x + 7, tab.y + 2, tab.w - 14, tab.h - 2},
                  MiningLabel(mining.Active()), over ? Bright : Paper);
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
        || frame->bindingGeneration != bindingGeneration || frame->subtitleCeiling != ceiling) {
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
        const auto mine = CurrentMine(view, choices);
        const int tabWidth = mine ? (std::max)(measure(MiningLabel(false)), measure(MiningLabel(true))) : 0;
        auto panel = BuildPanel(screen->psizex, screen->psizey, font->GetFontY(), choices, exit, measure, tabWidth, ceiling);
        if (!panel && tabWidth)
            panel = BuildPanel(screen->psizex, screen->psizey, font->GetFontY(), choices, exit, measure, 0, ceiling);
        if (!panel) return false;
        panel->Follow(view.ChoiceSelected);
        frame.emplace(Frame{&view, manager->Npc, manager->Info, ogame->GetGameWorld(), font, manager->Mode,
                            screen->psizex, screen->psizey, view.ChoiceSelected, 0, ceiling,
                            mine && panel->miningTab.w ? mine->row : -1, bindingGeneration,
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

// Capture the actual information entry as the native choice list is built.
void __fastcall CollectOptions(Manager*, void*);
auto CollectHook = Union::CreateHook(SIGNATURE_OF(&Manager::CollectInfos), &CollectOptions, Union::HookType::Hook_Detours);
void __fastcall CollectOptions(Manager* self, void* edx) {
    if (collector) {
        CollectHook(self, edx);
        return;
    }
    manager = self;
    collector = self;
    pendingInfo = nullptr;
    bindings.clear();
    ++bindingGeneration;
    CollectHook(self, edx);
    boundView = self->DlgChoice;
    pendingInfo = nullptr;
    collector = nullptr;
}

oCInfo* __fastcall ReadOption(oCInfoManager*, void*, oCNpc*, oCNpc*, int);
auto ReadOptionHook = Union::CreateHook(SIGNATURE_OF(&oCInfoManager::GetInfoUnimportant),
                                       &ReadOption, Union::HookType::Hook_Detours);
oCInfo* __fastcall ReadOption(oCInfoManager* self, void* edx, oCNpc* npc, oCNpc* hero, int index) {
    auto* info = ReadOptionHook(self, edx, npc, hero, index);
    if (collector && npc == collector->Npc && hero == collector->Player) pendingInfo = info;
    return info;
}

zSTRING& __fastcall ReadOptionText(oCInfo*, void*);
auto OptionTextHook = Union::CreateHook(SIGNATURE_OF(&oCInfo::GetText), &ReadOptionText, Union::HookType::Hook_Detours);
zSTRING& __fastcall ReadOptionText(oCInfo* info, void* edx) {
    auto& text = OptionTextHook(info, edx);
    if (collector && collector->Npc == collector->Player) pendingInfo = info;
    return text;
}

void __fastcall AddOption(zCViewDialogChoice*, zSTRING&, int);
auto AddOptionHook = Union::CreateHook(SIGNATURE_OF(&zCViewDialogChoice::AddChoice), &AddOption, Union::HookType::Hook_Detours);
void __fastcall AddOption(zCViewDialogChoice* view, zSTRING& text, int value) {
    const auto* info = collector && collector->DlgChoice == view ? std::exchange(pendingInfo, nullptr) : nullptr;
    const int row = view->Choices;
    // Text equality is an identity check on the native pair, independent of language.
    const bool match = info && std::string_view(info->pd.description.ToChar()) == text.ToChar();
    AddOptionHook(view, text, value);
    if (match && view->Choices == row + 1 && view->ListTextLines.GetNumInList() == view->Choices) {
        if (const auto* line = view->ListTextLines[row])
            bindings.push_back({row, info->instance, info->pd.information, line->Text.ToChar()});
    }
}

void __fastcall AcceptInfo(Manager*, oCInfo*);
auto AcceptInfoHook = Union::CreateHook(
    SIGNATURE_OF(static_cast<void(__fastcall Manager::*)(oCInfo*)>(&Manager::OnInfo)),
    &AcceptInfo, Union::HookType::Hook_Detours);
void __fastcall AcceptInfo(Manager* self, oCInfo* info) {
    const bool dispatched = info && mining.BeginAction(info->instance, info->pd.information);
    if (!mining.Active()) runningSite.reset();
    AcceptInfoHook(self, info);
    if (dispatched) {
        mining.CompleteAction(SameVein());
        if (!mining.Active()) runningSite.reset();
    }
}

void QueueNativeSelection(zCViewDialogChoice& view, int row) {
    view.Select(row);
    // Mark the choice as accepted. The next manager update dispatches the native row.
    view.IsDone = TRUE;
    ReleaseView();
}

bool CurrentFrame(zCViewDialogChoice* choice) {
    return frame && CanPaint(choice) && SameSession(*frame, choice) && SameChoices(*frame, *choice)
        && frame->bindingGeneration == bindingGeneration;
}

void __fastcall TrackManager(Manager*, void*);
auto UpdateHook = Union::CreateHook(SIGNATURE_OF(&Manager::Update), &TrackManager, Union::HookType::Hook_Detours);
void __fastcall TrackManager(Manager* self, void* edx) {
    manager = self;
    UpdateHook(self, edx);
    auto* choice = self->DlgChoice;
    if (frame && !CurrentFrame(choice)) ReleaseView();
    if (mining.Active() && (!HasFocus() || !SameVein())) StopMining();
}

void __fastcall EndInfoSession(Manager*, void*);
auto EndInfoHook = Union::CreateHook(SIGNATURE_OF(&Manager::OnTermination), &EndInfoSession, Union::HookType::Hook_Detours);
void __fastcall EndInfoSession(Manager* self, void* edx) {
    const auto generation = bindingGeneration;
    EndInfoHook(self, edx);
    const bool stillWorking = SameVein();
    if (!stillWorking) StopMining();
    ReleaseView();
    if (!stillWorking) mouse.Leave(true);
    if (generation == bindingGeneration) {
        bindings.clear();
        boundView = nullptr;
    }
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
    if (code == KEY_ESCAPE || code == KEY_RETURN || code == KEY_NUMPADENTER) StopMining();
    if (code == MOUSE_BUTTONLEFT || code == MOUSE_WHEELUP || code == MOUSE_WHEELDOWN) {
        auto* choice = manager ? manager->DlgChoice : nullptr;
        if (mouse.BlocksNative() || CurrentFrame(choice)) return TRUE;
    }
    return InputHook(key);
}

void ClickChoice(zCViewDialogChoice& choice, Point point) {
    if (frame->panel.miningTab.Contains(point)) {
        if (mining.Active()) {
            StopMining();
            return;
        }
        const auto mine = CurrentMine(choice, frame->choices);
        if (mine && mine->row == frame->miningRow && player->GetInteractMob()->IsInState(player, 1)
            && mining.Start(mine->site)) {
            runningSite = mine->site;
            QueueNativeSelection(choice, mine->row);
        }
        return;
    }
    const auto selected = frame->panel.Hit(point);
    if (!selected) return;
    if (frame->panel.close.Contains(point)
        && ExitIndex(frame->choices, manager->IndexBye, ExitDescriptor()) != *selected) return;
    StopMining();
    choice.Select(*selected);
    ReleaseView();
    choice.HandleEvent(KEY_RETURN);
}

void __cdecl PollChoice();
auto PollHook = Union::CreateHook(reinterpret_cast<void*>(0x007A55C0), &PollChoice, Union::HookType::Hook_Detours);
void __cdecl PollChoice() {
    auto* choice = manager ? manager->DlgChoice : nullptr;
    const bool lostFocus = mouse.TakeFocusLoss();
    if (!CurrentFrame(choice) || lostFocus) {
        if (lostFocus || !HasFocus()) StopMining();
        mouse.Leave();
    } else {
        mouse.Prepare();
    }
    PollHook();
    mouse.AfterNativePoll();

    choice = manager ? manager->DlgChoice : nullptr;
    if (mouse.TakeFocusLoss()) {
        StopMining();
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

    if (!mining.Active()) return;
    if (!SameVein()) {
        StopMining();
        return;
    }
    // A replacement view can have a different index. Only select a freshly bound action.
    const auto mine = CurrentMine(*choice, frame->choices);
    if (!mine || mine->row != frame->miningRow || !player->GetInteractMob()->IsInState(player, 1)
        || !mining.Next(mine->site)) {
        StopMining();
        return;
    }
    QueueNativeSelection(*choice, mine->row);
}

struct LoadScope {
    LoadScope() {
        ++loadDepth;
        StopMining();
        ReleaseView();
        mouse.Leave(true);
        bindings.clear();
        boundView = nullptr;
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
