#include "choice_panel.hpp"
#include "choice_handoff.hpp"
#include "mouse_win32.hpp"
#include "mouse_direct_input.hpp"

#include <array>
#include <cstdio>
#include <cstring>
#if defined(_MSC_VER) && !defined(G2NRI_LIFECYCLE_TEST)
#include <intrin.h>
#endif
#include <span>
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
constexpr unsigned long DialoguePaper = 0xFFF6EEDF;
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
    zCView speech{0, 0, 8192, 8192};
    ChoiceZoom zoom;

    Visuals() {
        color.InsertBack(zSTRING("G2NRIAX_SOLID.TGA"));
        color.SetAlphaBlendFunc(zRND_ALPHA_FUNC_BLEND);
        color.SetTransparency(255);
        pointer.InsertBack(zSTRING("G2NRI_CURSOR.TGA"));
        pointer.SetAlphaBlendFunc(zRND_ALPHA_FUNC_BLEND);
        pointer.SetTransparency(255);
        speech.InsertBack(zSTRING("G2NRI_SPEECH.TGA"));
    }

    void Fill(Box box, unsigned long ink) {
        if (box.w <= 0 || box.h <= 0) return;
        const bool horizontal = box.h == 1;
        const bool vertical = box.w == 1;
        box = zoom.Apply(box);
        if (horizontal) box.h = 1;
        if (vertical) box.w = 1;
        if (box.w <= 0 || box.h <= 0) return;
        color.pposx = box.x;
        color.pposy = box.y;
        color.psizex = box.w;
        color.psizey = box.h;
        color.SetColor(Ink(ink));
        color.Blit();
    }

    void Text(Box row, const std::string& value, unsigned long ink, zCFont& font) {
        row = zoom.Apply(row);
        if (zoom.scale < 1.0f && (row.w < font.GetFontX(zSTRING(value.c_str())) + 10 || row.h < font.GetFontY() + 4))
            return;
        auto color = Ink(ink);
        text.CreateText(text.anx(row.x + 5), text.any(row.y + 2), zSTRING(value.c_str()), 0, color, FALSE, TRUE);
    }
};

enum class ArcholosList { None, Recipe, Prayer, TrophyOffer, PrayerPreview };

bool HasStackedPreview(ArcholosList list) {
    return list == ArcholosList::Recipe || list == ArcholosList::PrayerPreview;
}
bool HasPreviewPanel(ArcholosList list) {
    return HasStackedPreview(list) || list == ArcholosList::TrophyOffer;
}
bool IsPrayerList(ArcholosList list) {
    return list==ArcholosList::Prayer || list==ArcholosList::PrayerPreview;
}

struct Frame {
    const zCViewDialogChoice* view{};
    const oCNpc* npc{};
    const oCNpc* hero{};
    const oCMobInter* mob{};
    const oCInfo* info{};
    const oCWorld* world{};
    const zCFont* nativeFont{};
    zCFont* font{};
    Manager::zTInfoMgrMode mode{};
    int width{}, height{}, selected{};
    int scrollDelta{}, subtitleCeiling{}, previewTop{};
    ArcholosList archolosList = ArcholosList::None;
    std::optional<Point> previewPointer;
    std::optional<Box> recipeCard;
    unsigned long generation{};
    bool interactive = false;
    bool hidden = false;
    std::vector<std::string> choices;
    Panel panel;
};

struct UiResources {
    std::unique_ptr<Visuals> visuals;
    ChoiceMouse mouse;
};

// Only game lifecycle hooks may destroy this owner. An exit path that never reaches
// them leaves process reclamation to the OS, without a late engine or Win32 destructor.
UiResources* ui = nullptr;
bool finalShutdown = false;
std::optional<Frame> frame;
struct SpeechBounds {
    zCView* view;
    Box native, styled;
    std::array<int, 4> nativePadding, styledPadding;
};
std::optional<SpeechBounds> speechBounds;
struct PointerSession {
    const Manager* owner;
    const oCWorld* world;
    const oCNpc* hero;
    const oCNpc* npc;
};
std::optional<PointerSession> pointerSession;
Manager* manager = nullptr;
int loadDepth = 0;
bool rendering = false;
bool drewChoice = false;
ChoiceHandoff handoff;
unsigned long choiceGeneration = 0;
std::optional<unsigned long> tracedNativeShape;
std::optional<unsigned long> recoverNpcAfterGeneration;
const zCViewDialogChoice* submittedView = nullptr;
unsigned long submittedGeneration = 0;
const oCWorld* nativeWorld = nullptr;
const oCNpc* nativeNpc = nullptr;
const oCNpc* nativePlayer = nullptr;
const oCMobInter* nativeMob = nullptr;
std::optional<Point> lastPointer;
struct DialogueEscapeTarget {
    const Manager* owner;
    const oCWorld* world;
    const oCNpc* hero;
    const oCNpc* partner;
    const oCMobInter* mob;
    const zCViewDialogChoice* view;
    const oCInfo* info;
    const void* subtitle;
    std::array<const oCMsgConversation*, 2> output;
    unsigned long generation;
    Manager::zTInfoMgrMode mode;
    bool operator==(const DialogueEscapeTarget&) const = default;
};
std::vector<DialogueEscapeTarget> pendingDialogueEscapes;
enum class EngineRightPress { Up, Forwarded, Escape };
EngineRightPress engineRightPress = EngineRightPress::Up;
bool awaitingPollKey = false;
bool keyboardHighlight = true;
struct RecipeLayoutLease {
    const void* scriptOwner;
    const void* storage;
    const void* symbol;
    int offset, width, height, nativeBarWidth;
    const oCWorld* world;
    const Manager* manager;
    const oCMobInter* mob;
    bool observed = false;
};
std::optional<RecipeLayoutLease> recipeLayoutLease;
bool recipeLayoutRestorePending=false;
constexpr int recipeDivisorOpcode = 56, recipeDivisorOperand = 57;
constexpr unsigned char oldRecipeDivisor[]{4,0,0,0};
constexpr unsigned char upperRecipeDivisor[]{254,255,255,255}; // signed -2
bool RecipeLayoutOwns(const unsigned char* body, int offset) {
    return recipeLayoutLease && parser && recipeLayoutLease->scriptOwner == parser
        && recipeLayoutLease->storage == parser->stack.stack
        && recipeLayoutLease->offset == offset && body[recipeDivisorOpcode] == 64
        && std::memcmp(body+recipeDivisorOperand, upperRecipeDivisor, sizeof upperRecipeDivisor) == 0;
}
void SyncRecipeLayout();
void ReleaseRecipeLayout(bool requestRefresh);

struct Binding { int row, instance, action, order; std::string text; };
std::vector<Binding> bindings;
std::vector<Binding> robeCandidates; // current CollectInfos invocation only
const zCViewDialogChoice* boundView = nullptr;
unsigned long boundInfoGeneration = 0;
Manager* collector = nullptr;
const oCInfo* pendingInfo = nullptr;

using MiningCounters = std::array<int, 60>;
struct GoldMiningState {
    int pickaxe, fatigue;
    bool operator==(const GoldMiningState&) const = default;
};
struct MiningProgress {
    MiningCounters sites{};
    std::optional<GoldMiningState> gold;
    bool operator==(const MiningProgress&) const = default;
};
struct MiningProfile;
struct MiningRun {
    const MiningProfile* profile;
    const oCMobInter* mob;
    int instance, action;
    MiningProgress before;
    std::optional<std::size_t> site;
    bool executing = false;
    bool accepted = false;
    bool tracedBackground = false;
};
std::optional<MiningRun> miningRun;

void ResetHandoff() {
    handoff.Reset();
    recoverNpcAfterGeneration.reset();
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

void InvalidateChoice() {
    if (frame) frame->interactive = false;
    if (ui) ui->mouse.DiscardChoices();
}

void DropFrame() {
    InvalidateChoice();
    frame.reset();
}

void ReleasePointer() {
    if (ui) ui->mouse.Leave();
}

void ReleaseView() {
    DropFrame();
    pointerSession.reset();
    ReleasePointer();
    if (ui) ui->visuals.reset();
    lastPointer.reset();
    keyboardHighlight = true;
}

void UseNativeUI(const char* reason) {
    const bool realNpc = !miningRun && manager && player && manager->Player == player
        && manager->Npc && manager->Npc != player && !player->GetInteractMob();
    if (handoff.State() != ChoiceHandoff::Phase::NativeOnly)
        recoverNpcAfterGeneration = realNpc ? std::optional<unsigned long>{choiceGeneration} : std::nullopt;
    miningRun.reset();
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

bool OtherUiOwnsInput() {
    if (player->inventory2.IsOpen() || zCMenu::GetActive()
        || oCDocumentManager::GetDocumentManager().GetEnableHandleEvent()) return true;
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

bool StandardChoiceMode() {
    return manager->Mode == Manager::INFO_MGR_MODE_INFO || manager->Mode == Manager::INFO_MGR_MODE_CHOICE;
}

bool ActiveChoiceSession() {
    return manager && StandardChoiceMode() && !manager->IsDone && manager->Player == player && manager->Npc;
}

bool ActiveNpcSpeechSession() {
    // Forced greetings are collected in IMPORTANT before any options exist.
    // It is a speech mode only; do not make the choice overlay interactive here.
    return manager && !manager->IsDone && manager->Player == player && manager->Npc
        && manager->Npc != player
        && (StandardChoiceMode() || manager->Mode == Manager::INFO_MGR_MODE_IMPORTANT);
}

bool HasArcholosDialogueScripts() {
    auto* entry = parser ? parser->GetSymbol(zSTRING("ZCVIEWDIALOGCHOICE__HANDLEEVENT_HOOK")) : nullptr;
    return entry && entry->type == zPAR_TYPE_FUNC && entry->HasFlag(zPAR_FLAG_CONST)
        && !entry->HasFlag(zPAR_FLAG_CLASSVAR) && ScriptInt("DIALOG_ANSWER_NR", true).has_value();
}

bool ArcholosScene() {
    if (ScriptInt("ISINCAMERA", false).value_or(0) != 0
        || ScriptInt("ISINFINALBOARDS", false).value_or(0) != 0) return true;

    // Archolos' special story camera clears ISINCAMERA while it is active.
    // Its phase can outlive the scene. Require both the native tracked camera
    // and engine playback; never dereference the address stored in the script.
    const auto phase = ScriptInt("Q306_FUNERAL_HACKCAMERASYSTEM", false);
    return (phase == 1 || phase == 2) && zCCSCamera::playing > 0
        && ScriptInt("CURRENTTRIGGEREDCAMERAPTR", false).value_or(0) != 0;
}

bool ScriptInstance(int actual, const char* name) {
    return actual >= 0 && parser->GetIndex(zSTRING(name)) == actual;
}

bool HasCraftingViewScripts() {
    for (const char* name : {"CRAFTINGVIEW_UPDATE", "CRAFTINGVIEW_RESET"}) {
        auto* symbol = parser->GetSymbol(zSTRING(name));
        if (!symbol || symbol->type != zPAR_TYPE_FUNC || symbol->ele != 0
            || !symbol->HasFlag(zPAR_FLAG_CONST) || symbol->HasFlag(zPAR_FLAG_CLASSVAR)) return false;
    }
    return true;
}

bool ArcholosRecipeInfo(int order) {
    // CRAFTINGVIEW_UPDATE's INFO branch dispatches these exact C_INFO.nr
    // ranges to the game's recipe tables (including the separate bow table).
    return (order >= 10000 && order < 10900) || (order >= 20000 && order < 20200);
}

bool HasVerifiedInfoBindings(const zCViewDialogChoice* view) {
    // All rows must resolve to the current native generation and identities.
    if (!view || collector || boundView != view || boundInfoGeneration != choiceGeneration
        || view->Choices <= 0 || view->Choices > 96 || view->ListTextLines.GetNumInList() != view->Choices
        || bindings.size() != static_cast<std::size_t>(view->Choices)) return false;
    for (int i = 0; i < view->Choices; ++i) {
        const auto* line = view->ListTextLines[i];
        if (!line || bindings[i].row != i || bindings[i].text != line->Text.ToChar()) return false;
    }
    return true;
}

bool ArcholosCraftingInfosNeedNative() {
    return !HasVerifiedInfoBindings(manager->DlgChoice)
        || std::any_of(bindings.begin(), bindings.end(), [](const Binding& binding) {
            return ArcholosRecipeInfo(binding.order);
        });
}

bool ArcholosPlainCookingChoices(bool cooking, bool alchemy) {
    if ((!cooking && !alchemy) || !manager->Info || ArcholosRecipeInfo(manager->Info->pd.nr)) return false;
    const int info = manager->Info->instance;
    // These are plain category/settings/frying lists, not the recipe choices
    // or quantity screen. Match native instance IDs, not translated labels.
    const bool plain = (cooking && (ScriptInstance(info, "PC_COOKMEAL")
        || ScriptInstance(info, "PC_COOKINGMEAL_BACK") || ScriptInstance(info, "PC_COOKMEAT")))
        || ScriptInstance(info, "PC_COOKINGPREFS");
    if (!plain || (cooking && ScriptInt("COOKINGMEALS_MODE", false) != 0)) return false;

    // The game's CHOICE preview checks these in order, even at another
    // station. A live or unrecognized recipe selection must keep native input.
    for (const char* instance : {"POTIONALCHEMY_INSTANCE", "SCROLL_WRITING_INSTANCE",
           "COOKINGMEALS_INSTANCE", "BOWMAKING_INSTANCE", "SMITHWEAPON_INSTANCE"}) {
        if (ScriptInt(instance, true) != -1) return false;
    }
    return true;
}

struct Fingerprint {
    const char* symbol;
    int offset, length;
    std::uint32_t hash;
};
bool MatchesScript(const Fingerprint&);
struct RecipeFingerprint : Fingerprint {
    // alternate == 0 means the audited second build has the same body.
    std::uint32_t alternate;
    int parameters;
    bool ikarusWhile = false;
};
constexpr unsigned recipeOriginal = 1u, recipeAlternate = 2u, recipeEither = recipeOriginal | recipeAlternate;
unsigned MatchRecipeScript(const RecipeFingerprint&, unsigned variants);

constexpr RecipeFingerprint recipeScripts[]{
    // Archolos 2.0.1 stock EN/PL and text-only RU, and the audited RU
    // compilation that relocates code by +15 after a water animation change.
    {{"CRAFTINGVIEW_SHOW", 11052681, 325, 0x91343afdu}, 0x29c2aa6cu, 3},
    {{"BAR_GETINTERFACESCALING", 113188, 58, 0x18ae1104u}, 0, 0},
    {{"CRAFTINGVIEW_UPDATE", 11088638, 2359, 0x548187dau}, 0x14de2fa4u, 0, true},
    {{"CRAFTINGVIEW_TABSWITCHER", 11088336, 242, 0xa769a4b2u}, 0x64d4647eu, 1}
};
constexpr Fingerprint adanosPrayer{"PC_PRAY_ADANOS_PRAY_INFO", 2823489, 817, 0x28656c1fu};

struct RecipeBack {
    const char* instance;
    int order;
    RecipeFingerprint action;
    int category=0; // 0 is common; alchemy submenus have distinct native navigation.
};
constexpr RecipeBack cookingBack[]{
    {"PC_COOKINGMEAL_BACK", 1, {{"PC_COOKINGMEAL_BACK_INFO", 2900888, 194, 0xf3057a0bu}, 0, 0}}
};
constexpr RecipeBack cookingPrefsBack[]{
    {"PC_COOKINGPREFS_MEAL_BACK", 199, {{"PC_COOKINGPREFS_MEAL_BACK_INFO", 2879048, 23, 0x17f56c03u}, 0, 0}}
};
constexpr RecipeFingerprint cookingPrefsEntry{{"PC_COOKINGPREFS_MEAL_INFO", 2879025, 23, 0x4d0d629au}, 0, 0};
constexpr RecipeBack scrollBack[]{
    {"PC_SCROLL_WRITING_SCROLL_BACK", 1, {{"PC_SCROLL_WRITING_SCROLL_BACK_INFO", 2781948, 12, 0x5c8af3cfu}, 0, 0}}
};
constexpr RecipeBack alchemyBack[]{
    {"PC_POTIONALCHEMY_REGENERATE_STOP",1,{{"PC_POTIONALCHEMY_REGENERATE_STOP_INFO",2766500,12,0x56e40657u},0,0},1},
    {"PC_HEALTH_STOP",1,{{"PC_HEALTH_STOP_INFO",2768506,12,0x1129d895u},0,0},2},
    {"PC_MANA_STOP",1,{{"PC_MANA_STOP_INFO",2766728,12,0x1129d895u},0,0},3},
    {"PC_SPECIAL_STOP",1,{{"PC_SPECIAL_STOP_INFO",2769972,12,0x56e40657u},0,0},4},
    {"PC_POTIONALCHEMY_TIMED_STOP",1,{{"PC_POTIONALCHEMY_TIMED_STOP_INFO",2770915,12,0x56e40657u},0,0},5},
    {"PC_POTIONALCHEMY_SEED_STOP",1,{{"PC_POTIONALCHEMY_SEED_STOP_INFO",2774272,12,0x56e40657u},0,0},6},
    {"PC_HEALTH_SEED_STOP",1,{{"PC_HEALTH_SEED_STOP_INFO",2776278,12,0x10676dd8u},0,0},7},
    {"PC_MANA_SEED_STOP",1,{{"PC_MANA_SEED_STOP_INFO",2774500,12,0x10676dd8u},0,0},8},
    {"PC_POTIONALCHEMY_OTHER_STOP",1,{{"PC_POTIONALCHEMY_OTHER_STOP_INFO",2777744,12,0x56e40657u},0,0},9},
    {"PC_POISON_START",2,{{"PC_POISON_START_INFO",2777988,12,0x1f895f5cu},0,0},9},
    {"PC_POISON_STOP",1,{{"PC_POISON_STOP_INFO",2778102,12,0xffa8121du},0,0},10}
};
constexpr RecipeFingerprint alchemyStart{{"POTIONALCHEMY_S1",2780818,117,0x0bde534eu},0xad9c96d2u,0};
constexpr RecipeFingerprint alchemyCheckAmount{{"PC_POTIONALCHEMY_CHECKAMOUNTCHOICES",2765674,90,0x6722c1d4u},0x2f204a48u,0};
constexpr RecipeFingerprint alchemyAmounts[]{
    {{"PC_POTIONALCHEMY_AMOUNTBACK",2765764,23,0x561a954au},0,0},
    {{"PC_POTIONALCHEMY_AMOUNTALL",2765951,58,0xff007358u},0xe5bf5c41u,0},
    {{"PC_POTIONALCHEMY_AMOUNT1",2766093,42,0x6afd4b03u},0xc03e7235u,0},
    {{"PC_POTIONALCHEMY_AMOUNT5",2766051,42,0xd0ba35e2u},0x2f98fd57u,0},
    {{"PC_POTIONALCHEMY_AMOUNT10",2766009,42,0xb2c8376du},0x285e2cafu,0}
};
constexpr RecipeBack alchemyDirectRecipes[]{
    {"PC_Q307POTION_START",10136,{{"PC_Q307POTION_START_INFO",2778416,11,0x8cc5c98cu},0xb76deeaeu,0},10},
    {"PC_TABAKVERYSTRONG_START",10166,{{"PC_TABAKVERYSTRONG_START_INFO",2778835,49,0x46ee3e9au},0x9cd87177u,0},9},
    {"PC_SQ423_POTION_STR_START",10168,{{"PC_SQ423_POTION_STR_START_INFO",2779019,63,0xa1dd6f41u},0x1e6caed8u,0},9},
    {"PC_SQ423_POTION_DEX_START",10169,{{"PC_SQ423_POTION_DEX_START_INFO",2779217,63,0xb4c33895u},0xcfe4f4c0u,0},9},
    {"PC_SQ423_POTION_DEF_START",10170,{{"PC_SQ423_POTION_DEF_START_INFO",2779431,63,0x65595aaau},0x206975bbu,0},9}
};
// C_INFO.NR 10100..10170 and exact POTIONALCHEMYMODE condition.
// Modes 1 and 6 are category-only; stock never enters 11..13.
constexpr int alchemyCategories[]{
    3,3,8,8,2,7,2,7,2,7,5,2,7,5,3,8,3,8,3,8,3,8,4,4,4,4,5,5,5,5,5,4,5,5,5,5,
    10,2,2,2,2,3,3,3,3,10,7,7,7,7,8,8,8,8,9,5,5,5,5,5,5,5,5,5,5,5,9,9,9,9,9
};
static_assert(std::size(alchemyCategories)==71);
constexpr RecipeBack smithBack[]{
    {"PC_SMITHWEAPON_BASICBACK", 99, {{"PC_SMITHWEAPON_BASICBACK_INFO", 2848050, 17, 0x149b35b6u}, 0x9cc1b669u, 0}},
    {"PC_SMITHWEAPON_SOLIDBACK", 99, {{"PC_SMITHWEAPON_SOLIDBACK_INFO", 2848181, 17, 0x149b35b6u}, 0x9cc1b669u, 0}},
    {"PC_SMITHWEAPON_MASTERBACK", 99, {{"PC_SMITHWEAPON_MASTERBACK_INFO", 2848312, 17, 0x149b35b6u}, 0x9cc1b669u, 0}}
};
constexpr RecipeBack bowBack[]{
    {"PC_BOWMAKING_BACK", 999, {{"PC_BOWMAKING_BACK_INFO", 2864562, 12, 0x3028c3cau}, 0, 0}}
};

constexpr RecipeBack runeNormalBack[]{
    {"PC_MAKERUNE_REGULAR_BACK",1,{{"PC_MAKERUNE_REGULAR_BACK_INFO",2794104,12,0x45222462u},0,0}}
};
constexpr RecipeBack runeUpgradeBack[]{
    {"PC_MAKERUNE_TIER3_BACK",1,{{"PC_MAKERUNE_TIER3_BACK_INFO",2794358,12,0x45222462u},0,0}}
};
constexpr RecipeFingerprint runeMakerStart{{"MAKERUNE_S1",2793348,81,0x3e3d68a3u},0x75fc28feu,0};
constexpr RecipeFingerprint runeMakerAmount{{"PC_MAKERUNE_AMOUNT1",2793452,89,0x3d546a93u},0xdc4eb2fbu,0};

struct RecipeStation {
    const char *production, *category, *activeInfo, *activeRecipe, *table;
    // Scroll writing stores its live category in a const-flagged script int.
    // The other four verified stations use writable, non-const symbols.
    bool categoryConst;
    int tableSize, first, end, firstCategory, lastCategory, cardMode;
    RecipeFingerprint amount;
    std::span<const RecipeBack> back;
    bool directRune = false;
    bool alchemy = false;
};
constexpr RecipeStation recipeStations[]{
    {"MOBSI_COOKING", "COOKINGMEALS_MODE", "COOKINGMEALS_INFO", "COOKINGMEALS_INSTANCE", "MEALRECIPEINSTANCE",
        false, 63, 10200, 10300, 1, 7, 1, {{"PC_COOKINGMEALS_AMOUNTCHOICES", 2901082, 233, 0xad3d5fa8u}, 0x9419dfe9u, 0}, cookingBack},
    {"MOBSI_SCROLL_WRITING", "SCROLLWRITING_MODE", "SCROLL_WRITING_INFO", "SCROLL_WRITING_INSTANCE", "SCROLLRECIPEINSTANCE",
        true, 48, 10300, 10400, 1, 1, 1, {{"PC_SCROLL_WRITING_AMOUNTCHOICES", 2780935, 233, 0x848cf29cu}, 0x27a72001u, 0}, scrollBack},
    {"MOBSI_POTIONALCHEMY", "POTIONALCHEMYMODE", "POTIONALCHEMY_INFO", "POTIONALCHEMY_INSTANCE", "POTIONRECIPEINSTANCE",
        false, 71, 10100, 10171, 2, 10, 1, {{"PC_POTIONALCHEMY_AMOUNTCHOICES", 2765384, 290, 0x9c4b03c3u}, 0x1124e92au, 0}, alchemyBack,false,true},
    {"MOBSI_SMITHWEAPON", "SMITHWEAPON_MODE", "SMITHWEAPON_INFO", "SMITHWEAPON_INSTANCE", "WEAPONRECIPEINSTANCE",
        false, 106, 10000, 10100, 1, 3, 0, {{"PC_SMITHWEAPON_AMOUNTCHOICES", 2844965, 228, 0x81a33ec5u}, 0x85998719u, 0}, smithBack},
    {"MOBSI_BOWMAKING", "BOWMAKING_MODE", "BOWMAKING_INFO", "BOWMAKING_INSTANCE", "WEAPONRECIPEINSTANCE",
        false, 106, 20000, 20200, 1, 3, 0, {{"PC_BOWMAKING_AMOUNTCHOICES", 2862378, 302, 0x0de57d22u}, 0xba9034d6u, 0}, bowBack},
    {"MOBSI_BUFFRUNE","MAKERUNE_MODE","MAKERUNE_INFO","MAKERUNE_INSTANCE","RUNECRAFTING",
        true,30,10400,10429,1,1,1,runeMakerAmount,runeNormalBack,true},
    {"MOBSI_BUFFRUNE","MAKERUNE_MODE","MAKERUNE_INFO","MAKERUNE_INSTANCE","RUNEUPGRADE",
        true,22,10450,10471,2,2,1,runeMakerAmount,runeUpgradeBack,true}
};

bool ReadyToChoose(zCViewDialogChoice&);

enum class RecipeReason { Capture, LiveCard, Retained, Shape, Fingerprint, ConflictingRows,
                          CardClosed, CardStale, CardMode, CardType, Amount, Layout, NotReady, CategoryType };

void ReportRecipe(RecipeReason reason, int production, int category, int dialogMode) {
    // Limit each reason to one line per native list generation. The shared
    // opt-in trace marker also caps the overall file writes per launch.
    static unsigned long generation = 0;
    static unsigned seen = 0;
    if (generation != choiceGeneration) { generation = choiceGeneration; seen = 0; }
    const unsigned bit = 1u << static_cast<unsigned>(reason);
    if (seen & bit) return;
    seen |= bit;
    constexpr const char* names[]{"captured", "live-card", "retained", "shape", "fingerprint", "conflicting-rows",
        "card-closed", "card-stale", "card-mode", "card-type", "amount-unverified", "layout", "not-ready", "category-type"};
    const auto* view = manager->DlgChoice;
    TraceRecipe(names[static_cast<unsigned>(reason)], manager, production, category, dialogMode,
        static_cast<int>(bindings.size()), view ? view->Choices : -1,
        view ? view->ChoiceSelected : -1, ScriptInt("CRAFTINGVIEWLASTCHOICE", true).value_or(-1),
        ScriptInt("CRAFTINGVIEW_ISOPEN", true).value_or(-1), ScriptInt("CV_CURRENTMODE", true).value_or(-1),
        ScriptInt("CV_CURRENTITEM", true).value_or(-1), choiceGeneration);
}

struct RecipeProof {
    const Manager* owner;
    const zCViewDialogChoice* view;
    const oCWorld* world;
    const oCNpc* hero;
    const oCMobInter* mob;
    int production, category, mode;
    unsigned long generation;
    std::vector<std::string> rows;
};
std::optional<RecipeProof> recipeProof;

bool RecipeListShape(const zCViewDialogChoice* view) {
    if (!view || view == manager->DlgStatus || !view->ViewParent || !view->ViewFont.Font
        || view->Choices <= 0 || view->Choices > 96 || view->ListTextLines.GetNumInList() != view->Choices)
        return false;
    for (int i = 0; i < view->Choices; ++i) {
        const auto* line = view->ListTextLines[i];
        if (!line || line->Text.Length() <= 0 || line->Text.Length() > 1024) return false;
    }
    return true;
}

bool SameRecipeProof(const RecipeProof& proof, const zCViewDialogChoice& view, int production, int cat, int mode) {
    if (proof.owner != manager || proof.view != &view || proof.world != ogame->GetGameWorld()
        || proof.hero != player || proof.mob != player->GetInteractMob() || proof.production != production
        || proof.category != cat || proof.mode != mode || proof.generation != choiceGeneration
        || proof.rows.size() != static_cast<std::size_t>(view.Choices)) return false;
    for (int i = 0; i < view.Choices; ++i)
        if (proof.rows[i] != view.ListTextLines[i]->Text.ToChar()) return false;
    return true;
}

bool StockRecipeInstance(const RecipeStation& station, int id) {
    if (id <= 0) return false;
    auto* symbol = parser->GetSymbol(id);
    const int base = parser->GetIndex(zSTRING("C_RECIPE"));
    if (!symbol || symbol->type != zPAR_TYPE_INSTANCE || base < 0 || parser->GetBaseClass(symbol) != base)
        return false;
    auto* table = parser->GetSymbol(zSTRING(station.table));
    if (!table || table->type != zPAR_TYPE_INT || table->ele != station.tableSize
        || table->HasFlag(zPAR_FLAG_CLASSVAR) || table->HasFlag(zPAR_FLAG_CONST)) return false;
    for (int i = 0; i < station.tableSize; ++i) {
        int entry = 0;
        table->GetValue(entry, i);
        if (entry == id) return true;
    }
    return false;
}

// In the stock rune maker every regular/upgraded C_INFO is a direct one-item
// transaction. Prove the exact 17-byte wrapper against the selected recipe
// table entry and native amount-one function; do not generate or call it.
bool VerifiedRuneBinding(const RecipeStation& station, const Binding& binding, unsigned variants) {
    auto* table=parser->GetSymbol(zSTRING(station.table));
    auto* action=parser->GetSymbol(binding.action);
    auto* info=parser->GetSymbol(binding.instance);
    auto* amount=parser->GetSymbol(zSTRING(runeMakerAmount.symbol));
    const auto instanceId=parser->GetIndex(zSTRING("MAKERUNE_INSTANCE"));
    if (!table || table->type!=zPAR_TYPE_INT || table->ele!=station.tableSize
        || table->HasFlag(zPAR_FLAG_CONST) || table->HasFlag(zPAR_FLAG_CLASSVAR)
        || !action || action->type!=zPAR_TYPE_FUNC || !action->HasFlag(zPAR_FLAG_CONST)
        || action->HasFlag(zPAR_FLAG_CLASSVAR) || action->ele!=0 || !info
        || info->type!=zPAR_TYPE_INSTANCE || parser->GetIndex(zSTRING("C_INFO"))<0 || parser->GetBaseClass(info)!=parser->GetIndex(zSTRING("C_INFO"))
        || !amount || instanceId<0 || !MatchRecipeScript(runeMakerAmount,variants)) return false;
    int recipe=-1, start=-1, amountStart=-1;
    table->GetValue(recipe,binding.order-station.first);
    action->GetStackPos(start,0); amount->GetStackPos(amountStart,0);
    if (!StockRecipeInstance(station,recipe) || start<0 || amountStart<0
        || !parser->stack.stack || parser->stack.stacksize<17 || start>parser->stack.stacksize-17) return false;
    const auto* b=reinterpret_cast<const unsigned char*>(parser->stack.stack+start);
    const auto word=[b](int at) {
        return std::uint32_t(b[at]) | (std::uint32_t(b[at+1])<<8) | (std::uint32_t(b[at+2])<<16) | (std::uint32_t(b[at+3])<<24);
    };
    return b[0]==64 && word(1)==static_cast<std::uint32_t>(recipe)
        && b[5]==65 && word(6)==static_cast<std::uint32_t>(instanceId)
        && b[10]==9 && b[11]==61 && word(12)==static_cast<std::uint32_t>(amountStart) && b[16]==60;
}

int AlchemyRecipeAt(const RecipeStation& station,int order,int category) {
    if (!station.alchemy || order<10100 || order>=10171 || alchemyCategories[order-10100]!=category) return -1;
    auto* table=parser->GetSymbol(zSTRING(station.table));
    if (!table || table->type!=zPAR_TYPE_INT || table->ele!=station.tableSize
        || table->HasFlag(zPAR_FLAG_CONST) || table->HasFlag(zPAR_FLAG_CLASSVAR)) return -1;
    int recipe=-1;
    table->GetValue(recipe,order-station.first);
    return StockRecipeInstance(station,recipe)?recipe:-1;
}

bool VerifiedAlchemyBinding(const RecipeStation& station,const Binding& binding,int category,
                             unsigned variants,bool quantity=false) {
    const int recipe=AlchemyRecipeAt(station,binding.order,category);
    if (recipe<=0) return false;
    for (const auto& direct:alchemyDirectRecipes) if (binding.order==direct.order)
        return !quantity && category==direct.category && ScriptInstance(binding.instance,direct.instance)
            && ScriptInstance(binding.action,direct.action.symbol) && MatchRecipeScript(direct.action,variants);
    auto* action=parser->GetSymbol(binding.action);
    auto* info=parser->GetSymbol(binding.instance);
    auto* amount=parser->GetSymbol(zSTRING(alchemyCheckAmount.symbol));
    const int infoClass=parser->GetIndex(zSTRING("C_INFO"));
    const int recipeVar=parser->GetIndex(zSTRING("POTIONALCHEMY_INSTANCE"));
    const int infoVar=parser->GetIndex(zSTRING("POTIONALCHEMY_INFO"));
    if (!action || action->type!=zPAR_TYPE_FUNC || !action->HasFlag(zPAR_FLAG_CONST)
        || action->HasFlag(zPAR_FLAG_CLASSVAR) || action->ele!=0 || !info || info->type!=zPAR_TYPE_INSTANCE
        || infoClass<0 || parser->GetBaseClass(info)!=infoClass || !amount || recipeVar<0 || infoVar<0
        || !MatchRecipeScript(alchemyCheckAmount,variants)) return false;
    int start=-1,amountStart=-1;
    action->GetStackPos(start,0);amount->GetStackPos(amountStart,0);
    if (start<0 || amountStart<0 || !parser->stack.stack || parser->stack.stacksize<28 || start>parser->stack.stacksize-28) return false;
    const auto* b=reinterpret_cast<const unsigned char*>(parser->stack.stack+start);
    const auto word=[b](int at) {
        return std::uint32_t(b[at])|(std::uint32_t(b[at+1])<<8)|(std::uint32_t(b[at+2])<<16)|(std::uint32_t(b[at+3])<<24);
    };
    return b[0]==64 && word(1)==static_cast<std::uint32_t>(recipe)
        && b[5]==65 && word(6)==static_cast<std::uint32_t>(recipeVar) && b[10]==9
        && b[11]==64 && word(12)==static_cast<std::uint32_t>(binding.instance)
        && b[16]==65 && word(17)==static_cast<std::uint32_t>(infoVar) && b[21]==9
        && b[22]==61 && word(23)==static_cast<std::uint32_t>(amountStart) && b[27]==60;
}

bool VerifiedAlchemyAmount(const RecipeStation& station,const oCInfo& info,const zCViewDialogChoice& view,
                           int category,int recipe,unsigned variants) {
    if (recipe!=AlchemyRecipeAt(station,info.pd.nr,category) || !VerifiedAlchemyBinding(station,
        Binding{0,info.instance,info.pd.information,info.pd.nr,{}},category,variants,true)
        || view.Choices<3 || view.Choices>static_cast<int>(std::size(alchemyAmounts))) return false;
    const auto* node=info.listChoices.GetNextInList();
    unsigned seen=0;
    for (int i=0;i<view.Choices;++i) {
        const auto* choice=node?node->GetData():nullptr;
        if (!choice || std::string_view(choice->Text.ToChar())!=view.ListTextLines[i]->Text.ToChar()) return false;
        std::size_t k=0;
        for (;k<std::size(alchemyAmounts);++k) if (ScriptInstance(choice->Function,alchemyAmounts[k].symbol)) break;
        if (k==std::size(alchemyAmounts) || (seen&(1u<<k))) return false;
        variants=MatchRecipeScript(alchemyAmounts[k],variants);
        if (!variants) return false;
        seen|=1u<<k;node=node->GetNextInList();
    }
    // Back, all, one always exist; ten implies five. The native script
    // determines counts and ore-specific text and performs the transaction.
    return !node && (seen&7u)==7u && (!(seen&16u) || (seen&8u));
}

enum class RecipeCapture { Missing, Complete, Conflict };

RecipeCapture InspectRecipeBindings(const RecipeStation& station, const zCViewDialogChoice& view, bool settings,
                                    unsigned variants,int category) {
    if (boundView != &view || boundInfoGeneration != choiceGeneration) return RecipeCapture::Missing;
    const auto exits = settings ? std::span<const RecipeBack>(cookingPrefsBack) : station.back;
    int rows = 0, recipes = 0;
    for (const auto& binding : bindings) {
        if (binding.row < 0 || binding.row >= view.Choices
            || binding.text != view.ListTextLines[binding.row]->Text.ToChar()) continue;
        ++rows;
        if (binding.order >= station.first && binding.order < station.end) {
            if (station.directRune && !VerifiedRuneBinding(station,binding,variants)) return RecipeCapture::Conflict;
            if (station.alchemy && !VerifiedAlchemyBinding(station,binding,category,variants)) return RecipeCapture::Conflict;
            ++recipes;
            continue;
        }
        if (std::none_of(exits.begin(), exits.end(), [&](const RecipeBack& back) {
            return binding.order == back.order && (!back.category || back.category==category) && ScriptInstance(binding.instance, back.instance)
                && ScriptInstance(binding.action, back.action.symbol) && MatchRecipeScript(back.action, variants);
        })) return RecipeCapture::Conflict;
    }
    return rows == view.Choices && recipes > 0 && HasVerifiedInfoBindings(&view)
        ? RecipeCapture::Complete : RecipeCapture::Missing;
}

bool MatchesArcholosRecipe(const RecipeStation& station, int production, int category, int mode, bool settings) {
    auto* view = manager->DlgChoice;
    if (collector) return false; // Do not sample bindings/card in the middle of native collection.
    const auto result = [&](RecipeReason reason, bool matched = false) {
        ReportRecipe(reason, production, category, mode);
        if (!matched) recipeProof.reset();
        return matched;
    };
    if (!RecipeListShape(view)) return result(RecipeReason::Shape);
    auto variants = recipeEither;
    for (const auto& script : recipeScripts) {
        variants = MatchRecipeScript(script, variants);
        if (!variants) return result(RecipeReason::Fingerprint);
    }
    if (station.alchemy) {
        variants=MatchRecipeScript(alchemyStart,variants);
        variants=MatchRecipeScript(alchemyCheckAmount,variants);
        if (!variants) return result(RecipeReason::Fingerprint);
    }
    if (station.directRune) {
        variants=MatchRecipeScript(runeMakerStart,variants);
        variants=MatchRecipeScript(runeMakerAmount,variants);
        if (!variants || manager->Mode!=Manager::INFO_MGR_MODE_INFO
            || ScriptInt("MAKERUNE_INSTANCE",true)!=-1) return result(RecipeReason::Fingerprint);
    }
    if (settings) {
        variants = MatchRecipeScript(cookingPrefsEntry, variants);
        if (!variants) return result(RecipeReason::Fingerprint);
    }

    if (manager->Mode == Manager::INFO_MGR_MODE_CHOICE) {
        recipeProof.reset();
        const auto recipe = ScriptInt(station.activeRecipe, true);
        if (!settings && manager->Info && manager->Info->pd.nr >= station.first && manager->Info->pd.nr < station.end
            && ScriptInt(station.activeInfo, true) == manager->Info->instance
            && recipe && *recipe >= 0 && MatchRecipeScript(station.amount, variants)) {
            if (station.alchemy && !VerifiedAlchemyAmount(station,*manager->Info,*view,category,*recipe,variants))
                return result(RecipeReason::Amount);
            return result(RecipeReason::Capture,true);
        }
        return result(RecipeReason::Amount);
    }

    const auto captured = InspectRecipeBindings(station, *view, settings, variants,category);
    if (captured == RecipeCapture::Conflict) return result(RecipeReason::ConflictingRows);
    if (captured == RecipeCapture::Complete) return result(RecipeReason::Capture, true);
    // Crafting runes spends materials immediately. Native card evidence alone
    // cannot authenticate a missing direct callback; leave that list native.
    if (station.directRune) return result(RecipeReason::ConflictingRows);
    const bool retained = recipeProof && SameRecipeProof(*recipeProof, *view, production, category, mode);
    if (!retained && !ReadyToChoose(*view)) return result(RecipeReason::NotReady);

    // In INFO mode stock CraftingView resolves and paints the currently
    // selected recipe itself. Use that positive evidence when full C_INFO
    // capture is unavailable; don't read any script pointer as a C++ object.
    if (ScriptInt("CRAFTINGVIEW_ISOPEN", true) != 1
        || ScriptInt("CRAFTINGVIEW_DLG", true).value_or(0) == 0)
        return retained ? result(RecipeReason::Retained, true) : result(RecipeReason::CardClosed);
    if (view->ChoiceSelected < 0 || view->ChoiceSelected >= view->Choices) return result(RecipeReason::CardStale);
    if (ScriptInt("CRAFTINGVIEWLASTCHOICE", true) != view->ChoiceSelected)
        return retained ? result(RecipeReason::Retained, true) : result(RecipeReason::CardStale);
    if (ScriptInt("CV_CURRENTMODE", true) != station.cardMode) return result(RecipeReason::CardMode);
    const int current=ScriptInt("CV_CURRENTITEM",true).value_or(-1);
    if (!StockRecipeInstance(station,current)) return result(RecipeReason::CardType);
    if (station.alchemy) {
        bool known=false;
        for (int order=station.first;order<station.end;++order)
            if (AlchemyRecipeAt(station,order,category)==current) {known=true;break;}
        if (!known) return result(RecipeReason::CardType);
    }
    if (retained) return result(RecipeReason::Retained, true);

    RecipeProof proof{manager, view, ogame->GetGameWorld(), player, player->GetInteractMob(), production,
                      category, mode, choiceGeneration, {}};
    proof.rows.reserve(view->Choices);
    for (int i = 0; i < view->Choices; ++i) proof.rows.emplace_back(view->ListTextLines[i]->Text.ToChar());
    recipeProof = std::move(proof);
    return result(RecipeReason::LiveCard, true);
}


struct PrayerScript {
    Fingerprint original;
    std::uint32_t alternate; // Same audited +15 relocation as the recipe alternate profile.
};

bool MatchesPrayerScript(const PrayerScript& expected, bool alternate) {
    auto* symbol = parser->GetSymbol(zSTRING(expected.original.symbol));
    if (!symbol || symbol->ele != 0 || symbol->HasFlag(zPAR_FLAG_CLASSVAR)) return false;
    auto function = expected.original;
    if (alternate) {
        function.offset += 15;
        if (expected.alternate) function.hash = expected.alternate;
    }
    return MatchesScript(function);
}

struct PrayerEntry {
    const char* instance;
    int order;
    PrayerScript action;
    bool choices = false;
};

constexpr PrayerEntry prayerVision{"PC_PRAY_SUMMONSTATS_CHECK", 900,
    {{"PC_PRAY_SUMMONSTATS_CHECK_INFO", 2802851, 912, 0x06ca85a5u}, 0x2e66a5efu}, true};

constexpr PrayerEntry innosPrayers[]{
    {"PC_PRAYSHRINE_PRAY", 2, {{"PC_PRAYSHRINE_PRAY_INFO", 2817654, 811, 0x7d1e6b56u}, 0x8c989697u}, true},
    {"PC_PRAYSHRINE_SPELLSCOSTHEALTH_LEARN", 300,
        {{"PC_PRAYSHRINE_SPELLSCOSTHEALTH_LEARN_INFO", 2820954, 818, 0x48040e10u}, 0xb3764814u}},
    {"PC_PRAYSHRINE_SPELLSCOSTHEALTH_LEARN_HARDCORE", 300,
        {{"PC_PRAYSHRINE_SPELLSCOSTHEALTH_LEARN_INFO", 2820954, 818, 0x48040e10u}, 0xb3764814u}},
    {"PC_PRAYSHRINE_SPELLSCOSTHEALTH_ON", 301,
        {{"PC_PRAYSHRINE_SPELLSCOSTHEALTH_ON_INFO", 2821894, 33, 0x1b0d3dbeu}, 0}},
    {"PC_PRAYSHRINE_SPELLSCOSTHEALTH_OFF", 302,
        {{"PC_PRAYSHRINE_SPELLSCOSTHEALTH_OFF_INFO", 2822049, 33, 0xebd7eca7u}, 0}},
    prayerVision,
    {"PC_PRAYSHRINE_END", 999, {{"PC_PRAYSHRINE_END_INFO", 2817511, 53, 0x7a7b1c8bu}, 0}}
};
constexpr PrayerEntry beliarPrayers[]{
    {"PC_PRAYIDOL_PRAYIDOL", 2, {{"PC_PRAYIDOL_PRAYIDOL_INFO", 2813223, 206, 0x69ce1cb3u}, 0x3148ea3au}, true},
    {"PC_PRAYIDOL_MINIMALDAMAGE", 300,
        {{"PC_PRAYIDOL_MINIMALDAMAGE_INFO", 2815558, 634, 0x8c148d8fu}, 0xb362ee9cu}},
    {"PC_PRAYIDOL_MINIMALDAMAGE_OFF", 301,
        {{"PC_PRAYIDOL_MINIMALDAMAGE_INFO", 2815558, 634, 0x8c148d8fu}, 0xb362ee9cu}},
    prayerVision,
    {"PC_PRAYIDOL_END", 999, {{"PC_PRAYIDOL_END_INFO", 2813080, 53, 0x7bdefbf3u}, 0}}
};
constexpr PrayerEntry adanosPrayers[]{
    {"PC_PRAY_ADANOS_PRAY", 2, {adanosPrayer, 0x7c893b87u}, true},
    {"PC_PRAY_ADANOS_MANAPERLEVEL",300,{{"PC_PRAY_ADANOS_MANAPERLEVEL_INFO",2830961,246,0x7509320eu},0x7271d58du}},
    {"PC_PRAY_ADANOS_HPPERLEVEL",301,{{"PC_PRAY_ADANOS_MANAPERLEVEL_INFO",2830961,246,0x7509320eu},0x7271d58du}},
    {"PC_PRAY_ADANOS_CHANGEARMOR_ADANOS_ONETIME",500,{{"PC_PRAY_ADANOS_CHANGEARMOR_ADANOS_ONETIME_INFO",2832611,301,0x528c6cdeu},0x7c110c16u}},
    {"PC_PRAY_ADANOS_CHANGEARMOR_ADANOS",501,{{"PC_PRAY_ADANOS_CHANGEARMOR_ADANOS_INFO",2833034,52,0x1167d6d3u},0xcabb024bu}},
    {"PC_PRAY_ADANOS_CHANGEARMOR_NORMAL",502,{{"PC_PRAY_ADANOS_CHANGEARMOR_NORMAL_INFO",2833208,52,0x38a454f8u},0xa31d60bcu}},
    {"PC_PRAY_ADANOS_PEACEKEEPER",800,{{"PC_PRAY_ADANOS_PEACEKEEPER_INFO",2826935,3803,0x4e603e1bu},0xc99306a3u}},
    {"PC_PRAY_ADANOS_MG102_SECRET",1,{{"PC_PRAY_ADANOS_MG102_SECRET_INFO",2823296,103,0xef3b0a65u},0}},
    {"PC_PRAY_ADANOS_MG104_VOW",1,{{"PC_PRAY_ADANOS_MG104_VOW_INFO",2831466,136,0x521c2a79u},0x3e6f6ce1u}},
    prayerVision,
    {"PC_PRAY_ADANOS_END", 999, {{"PC_PRAY_ADANOS_END_INFO", 2823071, 68, 0x21888160u}, 0}}
};
struct PrayerStation {
    const char* production;
    PrayerScript start;
    std::span<const PrayerEntry> entries;
};
constexpr PrayerStation prayerStations[]{
    {"MOBSI_PRAYSHRINE", {{"PRAYSHRINE_S1", 2817162, 259, 0x38c780b0u}, 0xaf0e215au}, innosPrayers},
    {"MOBSI_PRAYIDOL", {{"PRAYIDOL_S1", 2812691, 299, 0x2f9534c9u}, 0xb4b4d9ffu}, beliarPrayers},
    {"MOBSI_PRAY_ADANOS", {{"PRAY_ADANOS_S1", 2822878, 103, 0xbfe1900cu}, 0x2cb0c565u}, adanosPrayers}
};

constexpr PrayerScript adanosPrayerChoices[]{
    {{"PC_PRAY_ADANOS_PRAY_BACK",2824306,11,0xa03edb9au},0},
    {{"PC_PRAY_ADANOS_PRAY_NOPAY",2824873,114,0x66609068u},0x3f966e27u},
    {{"PC_PRAY_ADANOS_PRAY_SMALLPAY",2824987,614,0xf9c14a2eu},0x163df231u},
    {{"PC_PRAY_ADANOS_PRAY_MEDIUMPAY",2825601,614,0x10fffb1bu},0xee6d6cf2u},
    {{"PC_PRAY_ADANOS_PRAY_BIGPAY",2826215,614,0xc96cb338u},0xa131500eu}
};
constexpr PrayerScript adanosVisionChoices[]{
    {{"PC_PRAY_SUMMONSTATS_CHECK_BACK",2803763,11,0x595792cbu},0},
    {{"PC_PRAY_SUMMONSTATS_CHECK_WOLF",2803774,639,0xb110d75eu},0x86b78ae1u},
    {{"PC_PRAY_SUMMONSTATS_CHECK_WOLF_TIER2",2804413,639,0xce59cd70u},0x26f72b9bu},
    {{"PC_PRAY_SUMMONSTATS_CHECK_SNAPPER",2805052,639,0x76d2d8ffu},0x1840cb64u},
    {{"PC_PRAY_SUMMONSTATS_CHECK_SNAPPER_TIER2",2805691,639,0x8e2dd089u},0xaca51846u},
    {{"PC_PRAY_SUMMONSTATS_CHECK_BEAR",2806330,639,0xa05fdd9bu},0x47c27f70u},
    {{"PC_PRAY_SUMMONSTATS_CHECK_BEAR_TIER2",2806969,639,0x4716b524u},0xfe26e4bfu},
    {{"PC_PRAY_SUMMONSTATS_CHECK_GOLEM",2807608,639,0xe56ee162u},0x96c3f4e5u},
    {{"PC_PRAY_SUMMONSTATS_CHECK_GOLEM_TIER2",2808247,639,0x94660a3eu},0x6a0cbdc1u},
    {{"PC_PRAY_SUMMONSTATS_CHECK_ICEGOLEM",2808886,639,0x60ec7bf9u},0xa81c9696u},
    {{"PC_PRAY_SUMMONSTATS_CHECK_DEMON",2809525,639,0x7e74661au},0xd41a501du},
    {{"PC_PRAY_SUMMONSTATS_CHECK_SKELETON",2810164,639,0x7087a8b9u},0xb7b7c356u},
    {{"PC_PRAY_SUMMONSTATS_CHECK_GOBBO",2810803,639,0xd8abad0fu},0x5c7f4514u},
    {{"PC_PRAY_SUMMONSTATS_CHECK_SWAMPDRONE",2811442,639,0x33f3801au},0x89996a1du}
};
struct AdanosGuard {
    const Manager* owner;
    const oCWorld* world;
    const oCNpc* hero;
    const oCMobInter* mob;
    bool verifiedRoot=false;
};
std::optional<AdanosGuard> adanosGuard;
bool AdanosContext() {
    if (!ogame || !player || !manager || manager->Player!=player || manager->Npc!=player || !player->GetInteractMob()) {
        adanosGuard.reset(); return false;
    }
    const auto production=ScriptInt("PLAYER_MOBSI_PRODUCTION",false);
    const auto adanos=ScriptInt("MOBSI_PRAY_ADANOS",true);
    if (!production || !adanos || *adanos<=0 || (*production!=0 && *production!=*adanos)) {
        adanosGuard.reset();return false;
    }
    if (adanosGuard && (adanosGuard->owner!=manager || adanosGuard->world!=ogame->GetGameWorld()
        || adanosGuard->hero!=player || adanosGuard->mob!=player->GetInteractMob())) adanosGuard.reset();
    if (*production==*adanos && !adanosGuard)
        adanosGuard=AdanosGuard{manager,ogame->GetGameWorld(),player,player->GetInteractMob(),false};
    return adanosGuard.has_value();
}
bool VerifiedAdanosChoices(const oCInfo& info,const zCViewDialogChoice& view,bool alternate) {
    const bool prayer=ScriptInstance(info.instance,"PC_PRAY_ADANOS_PRAY");
    const auto callbacks=prayer?std::span<const PrayerScript>(adanosPrayerChoices):std::span<const PrayerScript>(adanosVisionChoices);
    if (view.Choices<=0 || view.Choices>static_cast<int>(callbacks.size())) return false;
    auto* node=info.listChoices.GetNextInList();
    unsigned seen=0;
    for (int i=0;i<view.Choices;++i) {
        const auto* choice=node?node->GetData():nullptr;
        if (!choice || std::string_view(choice->Text.ToChar())!=view.ListTextLines[i]->Text.ToChar()) return false;
        std::size_t k=0;
        for (;k<callbacks.size();++k) if (ScriptInstance(choice->Function,callbacks[k].original.symbol)) break;
        if (k==callbacks.size() || (seen&(1u<<k)) || !MatchesPrayerScript(callbacks[k],alternate)) return false;
        seen|=1u<<k;node=node->GetNextInList();
    }
    // Back exists in both builders; the prayer also always has the free action.
    return !node && (seen&1u) && (!prayer || (seen&2u));
}

constexpr RecipeFingerprint adanosCardLookup{{"CRAFTINGVIEW_CHECKARMORS_MAGE",11050784,1897,0x8fc1440cu},0x8e07ca70u,1};
bool VerifiedAdanosPreview(bool alternate) {
    auto variants=alternate?recipeAlternate:recipeOriginal;
    for (const auto& script:recipeScripts) variants=MatchRecipeScript(script,variants);
    if (!variants || !MatchRecipeScript(adanosCardLookup,variants)) return false;
    const auto open=ScriptInt("CRAFTINGVIEW_ISOPEN",true);
    if (open==0) return true;
    if (open!=1 || ScriptInt("CV_CURRENTMODE",true)!=2
        || ScriptInt("CRAFTINGVIEW_DLG",true).value_or(0)==0) return false;
    const auto item=ScriptInt("CV_CURRENTITEM",true);
    if (!item || *item<=0) return false;
    auto* symbol=parser->GetSymbol(*item);
    const int base=parser->GetIndex(zSTRING("C_ITEM"));
    if (!symbol || symbol->type!=zPAR_TYPE_INSTANCE || base<0 || parser->GetBaseClass(symbol)!=base) return false;
    // Exact return set of the Adanos and ordinary robe branches, plus the
    // blessing toggle's informational native item. Never calculate the tier,
    // execute the price callback or manufacture a preview object.
    for (const char* name : {"ITAR_MAGE_ADANOS","ITAR_MAGE_ADANOS_TIER2","ITAR_MAGE_ADANOS_TIER3",
        "ITAR_MAGE_ADANOS_CIRCLE2","ITAR_MAGE_ADANOS_CIRCLE2_TIER2","ITAR_MAGE_ADANOS_CIRCLE2_TIER3",
        "ITAR_MAGE_ADANOS_CIRCLE3","ITAR_MAGE_ADANOS_CIRCLE3_TIER2","ITAR_MAGE_ADANOS_CIRCLE3_TIER3",
        "ITAR_MAGE_ADANOS_CIRCLE4","ITAR_MAGE_ADANOS_CIRCLE4_TIER2","ITAR_MAGE_ADANOS_CIRCLE4_TIER3",
        "ITAR_MAGE","ITAR_MAGE_TIER2","ITAR_MAGE_TIER3",
        "ITAR_MAGE_CIRCLE2","ITAR_MAGE_CIRCLE2_TIER2","ITAR_MAGE_CIRCLE2_TIER3",
        "ITAR_MAGE_CIRCLE3","ITAR_MAGE_CIRCLE3_TIER2","ITAR_MAGE_CIRCLE3_TIER3",
        "ITAR_MAGE_CIRCLE4","ITAR_MAGE_CIRCLE4_TIER2","ITAR_MAGE_CIRCLE4_TIER3","ITFS_MANAPERLEVEL"})
        if (ScriptInstance(*item,name)) return true;
    return false;
}

bool MatchesArcholosPrayer(int production,bool& preview) {
    preview=false;
    auto* view = manager->DlgChoice;
    const bool adanos=AdanosContext();
    if (adanos && (!view || !ReadyToChoose(*view))) return false;
    if (adanos && manager->Mode==Manager::INFO_MGR_MODE_INFO) adanosGuard->verifiedRoot=false;
    if (collector || !RecipeListShape(view)
        || ((!adanos || manager->Mode!=Manager::INFO_MGR_MODE_INFO) && ScriptInt("CRAFTINGVIEW_ISOPEN",true)!=0)) {
        if (adanos && manager->Mode==Manager::INFO_MGR_MODE_INFO && !collector) adanosGuard->verifiedRoot=false;
        return false;
    }
    if (ScriptInt("MAKERUNE_INSTANCE",true).value_or(-1)!=-1) return false;
    for (const char* instance : {"POTIONALCHEMY_INSTANCE", "SCROLL_WRITING_INSTANCE",
           "COOKINGMEALS_INSTANCE", "BOWMAKING_INSTANCE", "SMITHWEAPON_INSTANCE"}) {
        if (ScriptInt(instance, true) != -1) return false;
    }
    for (const auto& station : prayerStations) {
        if (ScriptInt(station.production, true) != production) continue;
        const bool alternate = !MatchesPrayerScript(station.start, false);
        if (alternate && !MatchesPrayerScript(station.start, true)) return false;
        const auto find = [&](int instance, int action, int order, bool choicesOnly) {
            return std::any_of(station.entries.begin(), station.entries.end(), [&](const PrayerEntry& entry) {
                return order == entry.order && (!choicesOnly || entry.choices)
                    && ScriptInstance(instance, entry.instance)
                    && ScriptInstance(action, entry.action.original.symbol)
                    && MatchesPrayerScript(entry.action, alternate);
            });
        };
        if (manager->Mode == Manager::INFO_MGR_MODE_CHOICE) {
            const auto* info = manager->Info;
            if (!info || !find(info->instance,info->pd.information,info->pd.nr,true)) return false;
            return !adanos || (adanosGuard->verifiedRoot && VerifiedAdanosChoices(*info,*view,alternate));
        }
        // Mode 6 also handles real robe previews. Prove every row through the
        // engine's current C_INFO capture, not through its translated label.
        // Unverified armor, quest or third-party rows leave the entire list native.
        const bool verified=manager->Mode == Manager::INFO_MGR_MODE_INFO && HasVerifiedInfoBindings(view)
            && std::any_of(bindings.begin(), bindings.end(), [](const Binding& b) { return b.order == 999; })
            && std::all_of(bindings.begin(), bindings.end(), [&](const Binding& b) {
                return find(b.instance, b.action, b.order, false);
            });
        if (!adanos) return verified;
        if (!verified) return false;
        preview=std::any_of(bindings.begin(),bindings.end(),[](const Binding& b) {
            return b.order==300 || b.order==301 || b.order==500 || b.order==501 || b.order==502;
        });
        if (preview ? !VerifiedAdanosPreview(alternate) : ScriptInt("CRAFTINGVIEW_ISOPEN",true)!=0) return false;
        adanosGuard->verifiedRoot=true;
        return true;
    }
    return false;
}


struct TrophyChoice {
    RecipeFingerprint callback;
    const char* item = nullptr;
};
constexpr RecipeFingerprint markusOfferEntry{{"DIA_MARKUS_SELLTROPHY_INFO", 9531719, 148, 0x6349909fu}, 0x5d60aa10u, 0};
constexpr RecipeFingerprint trophyCardLookup{{"CRAFTINGVIEW_CHECKSELLTROPHY", 11032093, 5707, 0x904a6451u}, 0xfbe31e16u, 1};
constexpr TrophyChoice markusTrophyChoices[]{
    {{{"DIA_MARKUS_SELLTROPHY_CLAWS", 9532060, 28, 0xc89775aeu}, 0xdf2c40edu, 0}, "ITAT_CLAW"},
    {{{"DIA_MARKUS_SELLTROPHY_CLAWSLURKER", 9532088, 28, 0x33895ccau}, 0x166b4369u, 0}, "ITAT_LURKERCLAW"},
    {{{"DIA_MARKUS_SELLTROPHY_CLAWSSEALURKER", 9532116, 28, 0x79d70f7du}, 0x35dc2a9eu, 0}, "ITAT_SEALURKERCLAW"},
    {{{"DIA_MARKUS_SELLTROPHY_BOARTEETH", 9532144, 28, 0xb95bcef3u}, 0xefc69d54u, 0}, "ITAT_BOARTUSK"},
    {{{"DIA_MARKUS_SELLTROPHY_SWAMPSHARKTEETH", 9532172, 28, 0x56b9a6cdu}, 0x132687ceu, 0}, "ITAT_SHARKTEETH"},
    {{{"DIA_MARKUS_SELLTROPHY_SEASHARKTEETH", 9532200, 28, 0x2e29e12fu}, 0x80551570u, 0}, "ITAT_SEASHARKTEETH"},
    {{{"DIA_MARKUS_SELLTROPHY_TROLLTEETH", 9532228, 28, 0x2121dd09u}, 0x979b322au, 0}, "ITAT_TROLLTOOTH"},
    {{{"DIA_MARKUS_SELLTROPHY_TEETH", 9532256, 28, 0xf2842e06u}, 0x4c41aec5u, 0}, "ITAT_TEETH"},
    {{{"DIA_MARKUS_SELLTROPHY_EVERYTHING", 9530646, 956, 0xcfba833u}, 0x915b552eu, 0}},
    {{{"DIA_MARKUS_SELLTROPHY_BACK", 9531639, 80, 0x48287f0u}, 0x5cf21c65u, 0}}
};
constexpr RecipeFingerprint markusTrophyAmount{{"DIA_MARKUS_SELLTROPHY_AMMOUNT", 9531867, 193, 0x9d83e5ffu}, 0x9d83e5ffu, 0};
constexpr RecipeFingerprint markusTrophyAmounts[]{
    {{"DIA_MARKUS_SELLTROPHY_CHOICES", 9529573, 1032, 0x57afd4bu}, 0x15716fbfu, 0},
    {{"DIA_MARKUS_SELLTROPHY_ALL", 9532284, 202, 0xb9766fc9u}, 0x6f10e054u, 0},
    {{"DIA_MARKUS_SELLTROPHY_25", 9532486, 420, 0x2333d851u}, 0x1b6c0cfeu, 0},
    {{"DIA_MARKUS_SELLTROPHY_10", 9532906, 420, 0xd7ca7a00u}, 0xdd3efb67u, 0},
    {{"DIA_MARKUS_SELLTROPHY_5", 9533326, 420, 0x5143fe39u}, 0x54f9396u, 0},
    {{"DIA_MARKUS_SELLTROPHY_1", 9533746, 189, 0x5a1f4a5eu}, 0x1cfedb18u, 0},
};

bool MatchesArcholosMarkusTrophies() {
    const auto* info = manager->Info;
    const auto* view = manager->DlgChoice;
    if (collector || manager->Mode != Manager::INFO_MGR_MODE_CHOICE || !info || info->pd.nr != 500
        || !ScriptInstance(manager->Npc->GetInstance(), "NONE_11037_MARKUS")
        || !ScriptInstance(info->instance, "DIA_MARKUS_SELLTROPHY")
        || !ScriptInstance(info->pd.information, markusOfferEntry.symbol)
        || ScriptInt("CRAFTINGVIEW_DIALOGMODE", false) != 4
        || player->GetInteractMob() || !RecipeListShape(view)) return false;
    for (const char* instance : {"POTIONALCHEMY_INSTANCE", "SCROLL_WRITING_INSTANCE",
           "COOKINGMEALS_INSTANCE", "BOWMAKING_INSTANCE", "SMITHWEAPON_INSTANCE"}) {
        if (ScriptInt(instance, true) != -1) return false;
    }
    const auto item = ScriptInt("MARKUS_TROHPYINSTANCE", false); // Stock script spelling.
    if (!item) return false;
    const bool choosingTrophy = *item == -1;
    if (choosingTrophy ? view->Choices > static_cast<int>(std::size(markusTrophyChoices))
        : view->Choices != static_cast<int>(std::size(markusTrophyAmounts))) return false;
    if (!choosingTrophy && !std::any_of(std::begin(markusTrophyChoices), std::end(markusTrophyChoices),
        [&](const TrophyChoice& c) { return c.item && ScriptInstance(*item, c.item); })) return false;

    // Mode 4 recomputes the original card from the native selected row. The
    // same stock geometry as crafting is required; the script never runs here.
    unsigned variants = recipeEither;
    for (const auto& script : recipeScripts) {
        variants = MatchRecipeScript(script, variants);
        if (!variants) return false;
    }
    for (const auto* script : {&trophyCardLookup, &markusOfferEntry,
        choosingTrophy ? &markusTrophyAmounts[0] : &markusTrophyAmount}) {
        variants = MatchRecipeScript(*script, variants);
        if (!variants) return false;
    }

    // Stock CollectChoices walks precisely this linked list (sentinel.next),
    // painting one row per oCInfoChoice.Text. Prove the current row/callback
    // pairs before hiding anything, even when the preview card is not open.
    const auto* node = info->listChoices.GetNextInList();
    unsigned seen = 0;
    for (int i = 0; i < view->Choices; ++i) {
        const auto* choice = node ? node->GetData() : nullptr;
        if (!choice || std::string_view(choice->Text.ToChar()) != view->ListTextLines[i]->Text.ToChar()) return false;
        const auto count = choosingTrophy ? std::size(markusTrophyChoices) : std::size(markusTrophyAmounts);
        std::size_t index = 0;
        for (; index < count; ++index) {
            const auto& callback = choosingTrophy ? markusTrophyChoices[index].callback : markusTrophyAmounts[index];
            if (!ScriptInstance(choice->Function, callback.symbol)) continue;
            variants = MatchRecipeScript(callback, variants);
            break;
        }
        if (!variants || index == count || (seen & (1u << index))) return false;
        seen |= 1u << index;
        node = node->GetNextInList();
    }
    // Both stock builders add Back. Amount rows are an exact six-item set.
    const unsigned back = choosingTrophy
        ? 1u << (std::size(markusTrophyChoices) - 1) : 1u;
    return !node && (seen & back);
}

// The teacher uses the stock ARMORUPGRADE table (C_INFO.nr 10612..10623).
// Unlike mobility crafting, this is a real NPC INFO list, and each recipe
// is a direct one-item transaction. Keep the engine's live recipe card.
constexpr RecipeFingerprint mageRobeAmount{{"DIA_WULSTAN_UPGRADE_AMOUNT1",8187823,268,0xf1ceb283u},0,0};
constexpr RecipeFingerprint mageRobeBack{{"DIA_WULSTAN_UPGRADE_END_INFO",8188181,34,0xfd71e751u},0,0};
constexpr const char* mageRobeInfos[]{
    "PC_ITAR_MAGE_CIRCLE2","PC_ITAR_MAGE_INNOS_CIRCLE2","PC_ITAR_MAGE_ADANOS_CIRCLE2","PC_ITAR_MAGE_BELIAR_CIRCLE2",
    "PC_ITAR_MAGE_CIRCLE3","PC_ITAR_MAGE_INNOS_CIRCLE3","PC_ITAR_MAGE_ADANOS_CIRCLE3","PC_ITAR_MAGE_BELIAR_CIRCLE3",
    "PC_ITAR_MAGE_CIRCLE4","PC_ITAR_MAGE_INNOS_CIRCLE4","PC_ITAR_MAGE_ADANOS_CIRCLE4","PC_ITAR_MAGE_BELIAR_CIRCLE4"
};

bool MageRobeOwner(const Manager* owner) {
    return player && parser && owner && owner->Player==player && owner->Npc && owner->Npc!=player
        && !player->GetInteractMob() && ScriptInstance(owner->Npc->GetInstance(),"KDW_210_WULSTAN")
        && ScriptInt("WULSTAN_UPGRADEMODE",false)==1;
}
bool MageRobeContext() {
    return ActiveChoiceSession() && MageRobeOwner(manager);
}

// NPC CollectInfos may enumerate before drawing or retrieve text on a separate
// pass. Keep snapshots of the real returned C_INFO, not guessed callback IDs.
// Reconcile only an unambiguous exact native row in this same collection.
void RememberRobeCandidate(const oCInfo* info, const zSTRING& text) {
    if (!info || !MageRobeOwner(collector) || text.Length()<=0 || text.Length()>1024) return;
    if (robeCandidates.size()>=96) return;
    const Binding candidate{-1,info->instance,info->pd.information,info->pd.nr,text.ToChar()};
    const auto same=[&](const Binding& b) {
        return b.instance==candidate.instance && b.action==candidate.action
            && b.order==candidate.order && b.text==candidate.text;
    };
    if (std::none_of(robeCandidates.begin(),robeCandidates.end(),same))
        robeCandidates.push_back(candidate);
}
void ReconcileRobeBindings(Manager* owner) {
    if (!MageRobeOwner(owner) || !owner->DlgChoice) return;
    auto& view=*owner->DlgChoice;
    if (view.Choices<=0 || view.Choices>96 || view.ListTextLines.GetNumInList()!=view.Choices) return;
    std::vector<Binding> recovered;
    for (int i=0;i<view.Choices;++i) {
        const auto* line=view.ListTextLines[i];
        if (!line || line->Text.Length()<=0 || line->Text.Length()>1024) {bindings.clear();return;}
        const auto text=std::string_view(line->Text.ToChar());
        const Binding* found=nullptr;
        for (const auto& candidate:robeCandidates) {
            if (candidate.text!=text) continue;
            if (found) {bindings.clear();return;} // identical label, different native identity
            found=&candidate;
        }
        if (!found) {bindings.clear();return;}
        for (const auto& b:bindings) if (b.row==i &&
            (b.instance!=found->instance || b.action!=found->action || b.order!=found->order)) {bindings.clear();return;}
        auto pair=*found;pair.row=i;
        recovered.push_back(std::move(pair));
    }
    bindings=std::move(recovered);
}

bool MatchesMageRobeRecipes() {
    if (!MageRobeContext() || manager->Mode!=Manager::INFO_MGR_MODE_INFO) return false;
    const auto recipeState=ScriptInt("ARMORUPGRADE_WULSTAN_INSTANCE",true);
    if (recipeState!=0 && recipeState!=-1) {ReportRecipe(RecipeReason::Amount,-1,1,0);return false;}
    if (!RecipeListShape(manager->DlgChoice)) {ReportRecipe(RecipeReason::Shape,-1,1,0);return false;}
    if (!HasVerifiedInfoBindings(manager->DlgChoice)) {ReportRecipe(RecipeReason::ConflictingRows,-1,1,0);return false;}
    unsigned variants=recipeEither;
    for (const auto& script:recipeScripts) variants=MatchRecipeScript(script,variants);
    variants=MatchRecipeScript(mageRobeAmount,variants);
    variants=MatchRecipeScript(mageRobeBack,variants);
    if (!variants) return false;
    auto* table=parser->GetSymbol(zSTRING("ARMORUPGRADE"));
    auto* amount=parser->GetSymbol(zSTRING(mageRobeAmount.symbol));
    const int recipeClass=parser->GetIndex(zSTRING("C_RECIPE"));
    const int infoClass=parser->GetIndex(zSTRING("C_INFO"));
    const int instanceVar=parser->GetIndex(zSTRING("ARMORUPGRADE_WULSTAN_INSTANCE"));
    if (!table || table->type!=zPAR_TYPE_INT || table->ele!=124 || table->HasFlag(zPAR_FLAG_CONST)
        || table->HasFlag(zPAR_FLAG_CLASSVAR) || !amount || recipeClass<0 || infoClass<0 || instanceVar<0) return false;
    int amountStart=-1;amount->GetStackPos(amountStart,0);
    if (amountStart<0 || !parser->stack.stack || parser->stack.stacksize<17) return false;
    unsigned seen=0;
    bool back=false;
    for (const auto& binding:bindings) {
        if (binding.order==1999) {
            if (back || !ScriptInstance(binding.instance,"DIA_WULSTAN_UPGRADE_END")
                || !ScriptInstance(binding.action,mageRobeBack.symbol)) return false;
            back=true;continue;
        }
        const int index=binding.order-10612;
        if (index<0 || index>=static_cast<int>(std::size(mageRobeInfos)) || (seen&(1u<<index))) return false;
        const std::string infoName=mageRobeInfos[index];
        const std::string recipeName="RECIPE_"+infoName.substr(3);
        if (!ScriptInstance(binding.instance,infoName.c_str()) || !ScriptInstance(binding.action,(infoName+"_INFO").c_str())) return false;
        int recipe=-1;table->GetValue(recipe,binding.order-10500);
        if (recipe<=0) return false;
        auto* rs=parser->GetSymbol(recipe);
        auto* action=parser->GetSymbol(binding.action);
        auto* info=parser->GetSymbol(binding.instance);
        if (!ScriptInstance(recipe,recipeName.c_str()) || !rs || rs->type!=zPAR_TYPE_INSTANCE
            || parser->GetBaseClass(rs)!=recipeClass || !info || info->type!=zPAR_TYPE_INSTANCE
            || parser->GetBaseClass(info)!=infoClass || !action || action->type!=zPAR_TYPE_FUNC
            || action->ele!=0 || !action->HasFlag(zPAR_FLAG_CONST) || action->HasFlag(zPAR_FLAG_CLASSVAR)) return false;
        int start=-1;action->GetStackPos(start,0);
        if (start<0 || start>parser->stack.stacksize-17) return false;
        const auto* b=reinterpret_cast<const unsigned char*>(parser->stack.stack+start);
        const auto word=[b](int at) {
            return std::uint32_t(b[at])|(std::uint32_t(b[at+1])<<8)|(std::uint32_t(b[at+2])<<16)|(std::uint32_t(b[at+3])<<24);
        };
        if (b[0]!=64 || word(1)!=static_cast<std::uint32_t>(recipe)
            || b[5]!=65 || word(6)!=static_cast<std::uint32_t>(instanceVar) || b[10]!=9 || b[11]!=61
            || word(12)!=static_cast<std::uint32_t>(amountStart) || b[16]!=60) return false;
        seen|=1u<<index;
    }
    return back && seen!=0;
}

ArcholosList ArcholosListOverlay() {
    if (!ogame || !ActiveChoiceSession()) {
        recipeProof.reset();
        return ArcholosList::None;
    }
    if (manager->Npc != player) {
        recipeProof.reset();
        if (MageRobeContext()) return MatchesMageRobeRecipes() ? ArcholosList::Recipe : ArcholosList::None;
        return MatchesArcholosMarkusTrophies() ? ArcholosList::TrophyOffer : ArcholosList::None;
    }
    if (!player->GetInteractMob()) {
        recipeProof.reset();
        return ArcholosList::None;
    }
    const auto production = ScriptInt("PLAYER_MOBSI_PRODUCTION", false);
    const auto mode = ScriptInt("CRAFTINGVIEW_DIALOGMODE", false);
    if (!production || !mode || !HasCraftingViewScripts()) {
        recipeProof.reset();
        return ArcholosList::None;
    }
    bool prayerPreview=false;
    if (*mode == 6 && MatchesArcholosPrayer(*production,prayerPreview)) {
        recipeProof.reset();
        return prayerPreview?ArcholosList::PrayerPreview:ArcholosList::Prayer;
    }
    for (const auto& station : recipeStations) {
        if (ScriptInt(station.production, true) != production) continue;
        const auto category = ScriptInt(station.category, station.categoryConst);
        if (!category) {
            ReportRecipe(RecipeReason::CategoryType, *production, -1, *mode);
            break;
        }
        const bool settings = &station == &recipeStations[0] && *mode == 3 && category == 8
            && manager->Mode == Manager::INFO_MGR_MODE_INFO;
        if (settings || (*mode == 0 && *category >= station.firstCategory && *category <= station.lastCategory
            && (!station.alchemy || *category!=6)))
            return MatchesArcholosRecipe(station, *production, *category, *mode, settings)
                ? ArcholosList::Recipe : ArcholosList::None;
        // Multiple categories of the same production can have distinct native tables.
        continue;
    }
    recipeProof.reset();
    return ArcholosList::None;
}

void ReportRecipeLayout() {
    for (const auto& station : recipeStations) {
        const auto production = ScriptInt(station.production, true);
        if (production && production == ScriptInt("PLAYER_MOBSI_PRODUCTION", false)) {
            ReportRecipe(RecipeReason::Layout, *production, ScriptInt(station.category, station.categoryConst).value_or(-1),
                ScriptInt("CRAFTINGVIEW_DIALOGMODE", false).value_or(-1));
            return;
        }
    }
}

std::optional<int> RecipePanelTop() {
    if (!screen || !ogame || !ogame->hpBar) return std::nullopt;
    // The verified stock script's card centers at H/2 + (H/4)/2. Its height
    // is round(200 * interfaceScale), with scale read from native HP bar width
    // divided by round(180 pixels in X virtual units). Never dereference a
    // Daedalus integer as a view pointer.
    return RecipeListTop(screen->psizex, screen->psizey, ogame->hpBar->vsizex);
}


constexpr RecipeFingerprint recipeCardGeometryScripts[]{
    // Verify the exact creation and registration of the native background,
    // beyond the shorter prefix already required by the original lower list.
    {{"CRAFTINGVIEW_SHOW", 11052681, 411, 0xb89bead8u}, 0xe3ddf47eu, 3},
    {{"VIEWPTR_CREATECENTERPXL", 95381, 91, 0x44174e47u}, 0, 4},
    {{"VIEWPTR_CREATECENTER", 95159, 111, 0x1f56ef9du}, 0, 4},
    {{"VIEWPTR_CREATE", 94748, 77, 0xc7c23f4fu}, 0, 4},
    {{"_VIEWPTR_CREATEINTOPTR", 94604, 144, 0xbd649125u}, 0, 5}
};

std::optional<Box> RecipeStackedCard() {
    if (!screen || !ogame || !ogame->hpBar) return std::nullopt;
    const auto box = NativePreviewCardBounds(screen->psizex, screen->psizey, ogame->hpBar->vsizex);
    if (!box) return std::nullopt;
    auto variants = recipeEither;
    for (const auto& script : recipeCardGeometryScripts) {
        variants = MatchRecipeScript(script, variants);
        if (!variants) return std::nullopt;
    }
    if (recipeLayoutLease && parser && recipeLayoutLease->scriptOwner == parser
        && recipeLayoutLease->storage == parser->stack.stack
        && recipeLayoutLease->width == screen->psizex && recipeLayoutLease->height == screen->psizey
        && recipeLayoutLease->nativeBarWidth == ogame->hpBar->vsizex
        && recipeLayoutLease->world == ogame->GetGameWorld() && recipeLayoutLease->manager == manager
        && player && recipeLayoutLease->mob == player->GetInteractMob()) {
        // Until the actual native background draws at the new location, leave
        // the lower list clear of both card positions during the rebuild.
        if (recipeLayoutLease->observed || ScriptInt("CRAFTINGVIEW_ISOPEN",true)==0)
            return NativePreviewCardBounds(screen->psizex,screen->psizey,ogame->hpBar->vsizex,true);
        return std::nullopt;
    }
    if (recipeLayoutRestorePending && ScriptInt("CRAFTINGVIEW_ISOPEN",true)==1) return std::nullopt;
    return box;
}

bool ArcholosPreviewOwnsList() {
    // The preview may be hidden on entry or while "Back" is selected.
    // Scope ownership to the native menu, not to visibility of its preview.
    const auto mode = ScriptInt("CRAFTINGVIEW_DIALOGMODE", false);
    if (!mode || *mode < 0 || *mode > 6 || !HasCraftingViewScripts()) return false;
    if (manager->Npc == player) {
        if (!player->GetInteractMob()) return false;
        const auto production = ScriptInt("PLAYER_MOBSI_PRODUCTION", false);
        if (!production || *production == 0) return false;
        const bool cooking = ScriptInt("MOBSI_COOKING", true) == production;
        const bool alchemy = ScriptInt("MOBSI_POTIONALCHEMY", true) == production;
        if (*mode == 0) {
            if (ScriptInt("MOBSI_BUFFRUNE",true)==production) {
                // A verified category menu can remain ordinary; an unverified
                // actual crafting/upgrade list stays native.
                return ScriptInt("MAKERUNE_MODE",true)!=0 || manager->Mode!=Manager::INFO_MGR_MODE_INFO
                    || ArcholosCraftingInfosNeedNative();
            }
            if (!(cooking || alchemy || ScriptInt("MOBSI_SMITHWEAPON", true) == production
                || ScriptInt("MOBSI_BOWMAKING", true) == production
                || ScriptInt("MOBSI_SCROLL_WRITING", true) == production)) return false;
            if (manager->Mode == Manager::INFO_MGR_MODE_INFO) return ArcholosCraftingInfosNeedNative();
            return !ArcholosPlainCookingChoices(cooking, alchemy);
        }
        struct Station { int mode; const char* production; };
        constexpr Station stations[]{
            {3, "MOBSI_COOKING"},
            {5, "MOBSI_GARDENPLANTS_01"}, {5, "MOBSI_GARDENPLANTS_02"}, {5, "MOBSI_GARDENPLANTS_03"},
            {5, "MOBSI_GARDENPLANTS_04"}, {5, "MOBSI_GARDENPLANTS_05"}, {5, "MOBSI_GARDENPLANTS_06"},
            {5, "MOBSI_GARDENPLANTS_07"},
            {6, "MOBSI_PRAYIDOL"}, {6, "MOBSI_PRAYSHRINE"}, {6, "MOBSI_PRAY_ADANOS"}
        };
        return std::any_of(std::begin(stations), std::end(stations), [&](const Station& station) {
            return station.mode == *mode && ScriptInt(station.production, true) == production;
        });
    }

    if (*mode == 0 || manager->Mode != Manager::INFO_MGR_MODE_CHOICE || !manager->Info) return false;
    struct Offer { int mode; const char* info; };
    constexpr Offer offers[]{
        {1, "DIA_LAUDUS_SELLRUNE"}, {1, "DIA_ODGAR_IHAVEWEAPON"}, {1, "DIA_BORIS_IHAVEWEAPON"},
        {2, "DIA_NOB_SELLMEALS"},
        {4, "DIA_SMITH_NS56_ITMISWORDRAW"}, {4, "DIA_BORIS_TRADE_ANIMALSKIN"}, {4, "DIA_BAES_GIVEFUR"},
        {4, "DIA_CARDEN_SELLFUR"}, {4, "DIA_MARKUS_SELLTROPHY"},
        {5, "DIA_DAVIS_IHAVESOMETHING"}, {5, "DIA_HERSHLIK_IHAVEPOTION"}, {5, "DIA_SLAGER_IHAVEMEAT"},
        {5, "DIA_VICENTE_SELLWING"}, {5, "DIA_REMY_SELLMEAT"}
    };
    return std::any_of(std::begin(offers), std::end(offers), [&](const Offer& offer) {
        return offer.mode == *mode && ScriptInstance(manager->Info->instance, offer.info);
    });
}

bool VerifiedShipTrialog() {
    // These are normal C_INFO trialogs beneath the Q101 rail camera, not
    // window replacement dialogs. The later split-screen ship sequence
    // and all other camera modes keep their native presentation.
    if (!player || !ActiveNpcSpeechSession() || !manager->Info || player->GetInteractMob()
        || !HasArcholosDialogueScripts() || !ScriptInstance(manager->Npc->GetInstance(), "PIR_2_CAPTAIN")
        || zCCSCamera::playing <= 0 || ScriptInt("ISINCAMERA", false) != 1
        || ScriptInt("CURRENTTRIGGEREDCAMERAPTR", false).value_or(0) == 0
        || ScriptInt("ISINFINALBOARDS", false) != 0 || ScriptInt("Q306_FUNERAL_HACKCAMERASYSTEM", false) != 0
        || ScriptInt("INFOMANAGERANSWERPOSSIBLE", false) != 0 || ScriptInt("INFOMANAGERANSWERMODE", false) != 0
        || ScriptInt("CRAFTINGVIEW_ISOPEN", true) != 0) return false;

    const auto world = ScriptInt("ARCHOLOS_ZEN", true);
    if (!world || world != ScriptInt("CURRENTLEVEL", false)) return false;
    const auto phase = ScriptInt("Q101_CAPTAIN_CUTSCENEENABLE", false);
    struct Trialog { int phase; const char* info; Fingerprint action; };
    static constexpr Trialog trialogs[]{
        {2, "TRIA_CAPTAIN_Q101_JORNTRIALOG", {"TRIA_CAPTAIN_Q101_JORNTRIALOG_INFO", 6079596, 241, 0x3d79bc74u}},
        {4, "TRIA_CAPTAIN_Q101_TIMOTRIALOG", {"TRIA_CAPTAIN_Q101_TIMOTRIALOG_INFO", 6080497, 656, 0x06e3be39u}}
    };
    constexpr Fingerprint hook{"ZCVIEW__DIALOGMESSAGECXY_HOOK", 189213, 278, 0x2ebfb1c1u};
    for (const auto& scene : trialogs)
        if (phase == scene.phase && ScriptInstance(manager->Info->instance, scene.info)
            && ScriptInstance(manager->Info->pd.information, scene.action.symbol))
            return MatchesScript(scene.action) && MatchesScript(hook);
    return false;
}

bool GameOwnsDialogue() {
    if (finalShutdown || loadDepth || !player || !HasArcholosDialogueScripts()) return false;
    // The scenario may redirect ambient messages to the ordinary conversation view.
    if (ArcholosScene()) return true;
    // The altar sets dialog mode 6 after AI_PROCESSINFOS; protect the whole
    // self-dialogue from premature pointer capture and native prayer animation.
    const bool adanos=AdanosContext();
    if (!ActiveChoiceSession() && !adanos) return false;

    // The native handler uses the real click/confirm to enter text mode and
    // consumes the keyboard while typing. Do not send a simulated Enter there.
    if (ScriptInt("INFOMANAGERANSWERPOSSIBLE", false).value_or(0)
        || ScriptInt("INFOMANAGERANSWERMODE", false).value_or(0)) return true;
    if (adanos) return !IsPrayerList(ArcholosListOverlay());

    if (ArcholosListOverlay() != ArcholosList::None) return false;

    // CraftingView is a native overlay driven by the engine's highlighted row.
    // Its flag is declared const in Archolos but changed by the script show/hide.
    if (MageRobeContext() || ScriptInt("CRAFTINGVIEW_ISOPEN", true).value_or(0) || ArcholosPreviewOwnsList()) return true;
    if (manager->Mode != Manager::INFO_MGR_MODE_CHOICE || !manager->Info) return false;

    // These scripts preview the highlighted choice before confirmation. Our
    // pointer highlights visually and selects only on click; use native input
    // rather than jumping straight to commit while skipping a preview.
    if (manager->Npc == player) {
        const auto house = ScriptInt("MOBSI_HOUSE_CRAFT", true);
        return house && house == ScriptInt("PLAYER_MOBSI_PRODUCTION", false);
    }
    const int npc = manager->Npc->GetInstance();
    if (ScriptInstance(npc, "VLK_13998_TICKTACKTOEGAME") || ScriptInstance(npc, "VLK_13997_TICKTACKTOEGAME")
        || (ScriptInstance(npc, "VLK_6284_FIGARO")
            && ScriptInstance(manager->Info->instance, "DIA_FIGARO_USEBARBER"))) return true;
    const auto level = ScriptInt("ARCHOLOS_VOLFZACKE_ZEN", true);
    const auto warrior = ScriptInt("NPC_VOLFZACK_IAMWARRIOR", true);
    return level && warrior && *warrior != 0 && level == ScriptInt("CURRENTLEVEL", false)
        && (manager->Npc->aiscriptvars[74] & *warrior) == *warrior;
}

bool YieldScriptDialogue() {
    if (!GameOwnsDialogue()) return false;
    if (frame || pointerSession || miningRun || !handoff.OwnsUI() || (ui && ui->mouse.IsActive())) {
        TraceChoice("script-dialogue-native", manager);
        miningRun.reset();
        ResetHandoff();
        DropFrame();
        pointerSession.reset();
        ReleasePointer();
    }
    return true;
}

UiResources* EnsureUi() {
    if (finalShutdown || loadDepth || !ogame || !screen || !zrenderer) return nullptr;
    if (!ui) ui = new UiResources;
    return ui;
}

Visuals* EnsureVisuals() {
    auto* resources = EnsureUi();
    if (!resources) return nullptr;
    if (!resources->visuals) resources->visuals = std::make_unique<Visuals>();
    return resources->visuals.get();
}

bool DialogEnvironmentAvailable() {
    return !finalShutdown && !loadDepth && ogame && player && screen && zrenderer
        && HasFocus() && !ogame->IsOnPause() && !OtherUiOwnsInput();
}
bool DialogInputAvailable() {
    return handoff.State() != ChoiceHandoff::Phase::NativeOnly && DialogEnvironmentAvailable()
        && !GameOwnsDialogue();
}

bool ChoiceContext(const zCViewDialogChoice* choice) {
    return manager && choice && choice == manager->DlgChoice && choice != manager->DlgStatus
        && choice->ViewParent && DialogInputAvailable()
        && (ActiveChoiceSession() || (StandardChoiceMode() && manager->IsDone && !manager->Player && !manager->Npc));
}

bool StatsMenuActive() {
    auto* menu = zCMenu::GetActive();
    const auto window = InventoryMouse::WindowRoot(hWndApp);
    return menu && window && GetPropW(window, L"G2NR.CharStats.Active") == menu;
}

bool ChoiceBehindStats(const zCViewDialogChoice* choice) {
    return !finalShutdown && !loadDepth && ogame && screen && zrenderer && player && ActiveChoiceSession()
        && manager->Npc != player && choice && choice == manager->DlgChoice && choice != manager->DlgStatus
        && choice->ViewParent && StatsMenuActive();
}

int __fastcall ChoiceEvent(zCViewDialogChoice*, void*, int);
auto ChoiceEventHook = Union::CreateHook(SIGNATURE_OF(&zCViewDialogChoice::HandleEvent),
    &ChoiceEvent, Union::HookType::Hook_Detours);
int __fastcall ChoiceEvent(zCViewDialogChoice* view, void* edx, int key) {
    // The character menu has priority. A key it leaves unhandled cannot act on the dialogue below.
    return ChoiceBehindStats(view) ? FALSE : ChoiceEventHook(view, edx, key);
}

bool CanKeepPointer() {
    return pointerSession && DialogInputAvailable()
        && (ActiveChoiceSession() || ActiveNpcSpeechSession()) && !manager->IsWaitingForEnd
        && (!manager->DlgChoice || manager->DlgChoice != manager->DlgStatus)
        && pointerSession->owner == manager && pointerSession->world == ogame->GetGameWorld()
        && pointerSession->hero == player && pointerSession->npc == manager->Npc;
}

bool RealNpcDialogue() {
    return player && ActiveNpcSpeechSession() && !player->GetInteractMob()
        && (!manager->DlgChoice || manager->DlgChoice != manager->DlgStatus);
}

bool SupportsDialogueText(zCFont& original, std::string_view text) {
    const bool ascii = std::all_of(text.begin(), text.end(), [](unsigned char ch) { return ch < 0x80; });
    if (ascii) return true;

    constexpr std::array<unsigned char, 8> sample{0xA8, 0xB8, 0xC0, 0xC6, 0xD8, 0xE0, 0xE6, 0xFF};
    const auto matches = [&](const std::array<int, 8>& widths) {
        for (std::size_t i = 0; i < sample.size(); ++i)
            if (original.GetWidth(static_cast<char>(sample[i])) != widths[i]) return false;
        return true;
    };
    const int h = original.GetFontY();
    if (HasArcholosDialogueScripts()) {
        // Measured from the RU packs' FNT tables. The OS locale alone cannot
        // distinguish Polish/Western game glyphs from CP1251 in this build.
        return ((h == 17 || h == 18) && matches({11, 10, 14, 15, 14, 10, 15, 9}))
            || (h == 18 && matches({10, 9, 10, 15, 16, 8, 13, 9}));
    }
    // Preserve the established behavior for Russian Gothic and Odyssee.
    return GetACP() == 1251 || (h == 17 && matches({0, 0, 8, 13, 11, 8, 13, 9}));
}

int DialogueFontLimit(bool speech) {
    const bool large = !zoptions || zoptions->ReadBool(zSTRING("G2NRInteractions"), "LargeDialogueText", 1);
    const int height = screen->psizey;
    if (height >= 900) return speech ? (large ? 47 : 34) : (large ? 41 : 28);
    if (height >= 650) return speech ? (large ? 34 : 28) : (large ? 28 : 24);
    return speech ? (large ? 28 : 24) : (large ? 24 : 20);
}

template<class Accept>
zCFont* LargerDialogueFont(zCFont* original, bool speech, Accept accept) {
    if (!original || !zfontman || screen->psizex < 640 || screen->psizey < 480) return nullptr;
    constexpr int sizes[]{47, 41, 34, 28, 24, 20};
    const int limit = DialogueFontLimit(speech);
    for (const int size : sizes) {
        if (size <= original->GetFontY() || size > limit) continue;
        const auto name = "G2NRI_DIALOG" + std::to_string(size) + ".TGA";
        const int index = zfontman->Load(zSTRING(name.c_str()));
        auto* font = index >= 0 && index < zfontman->GetNumber() ? zfontman->GetFont(index) : nullptr;
        if (font && font->GetFontY() == size && font->GetFontTexture() && accept(font)) return font;
    }
    return nullptr;
}

bool SuspendUnfocusedDialogue() {
    if (HasFocus()) {
        handoff.Resume(GetTickCount64());
        return false;
    }
    // Real focus loss is a temporary suspension, not a rejected choice.
    // Self dialogues (crafting/prayer) are genuine manager sessions too.
    if (miningRun || !ogame || !player || !manager || finalShutdown || loadDepth
        || (!RealNpcDialogue() && !(ActiveChoiceSession() && manager->Npc == player
                && player->GetInteractMob()))) return false;
    // Keep the native list and its presentation snapshot. Retire only the input lease.
    handoff.Suspend(GetTickCount64());
    InvalidateChoice();
    if (frame) frame->scrollDelta = 0;
    ReleasePointer();
    return true;
}

bool CaptureRightPress(bool pressed);

bool SyncPointer() {
    if (YieldScriptDialogue()) return false;
    // An important NPC greeting may start before any choice view has been painted.
    // Scope early ownership to the ordinary conversation layer, not ambient or cutscene text.
    if (!pointerSession && DialogInputAvailable() && ActiveNpcSpeechSession()
        && !manager->IsWaitingForEnd
        && (!manager->DlgChoice || manager->DlgChoice != manager->DlgStatus)) {
        auto* speech = ogame->array_view[oCGame::GAME_VIEW_CONVERSATION];
        if (speech && speech->owner && speech->textLines.GetNextInList())
            pointerSession = PointerSession{manager, ogame->GetGameWorld(), player, manager->Npc};
    }
    if (CanKeepPointer()) {
        if (auto* resources = EnsureUi(); resources && resources->mouse.Prepare(CaptureRightPress)) return true;
    }
    ReleasePointer();
    return false;
}

void SuspendChoiceInput() {
    InvalidateChoice();
    // Only the choice generation changes. The Win32 pointer retains its lease.
    SyncPointer();
}

bool HasRows(const zCViewDialogChoice& view) {
    return view.ViewFont.Font && view.Choices > 0 && view.Choices <= 96
        && view.ListTextLines.GetNumInList() == view.Choices;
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

constexpr Fingerprint endProduction{"B_ENDPRODUCTIONDIALOG", 1710213, 49, 0x95711dbau};
constexpr std::array<Fingerprint, 4> goldScript{{
    {"GOLDHACKEN_S1", 2170143, 81, 0xe127c00au},
    {"PC_GOLDHACKEN_ADDON_HOUR_INFO", 2170421, 555, 0x803cea10u},
    {"B_GOLDMOB_BESTIMMUNG", 2166601, 3542, 0x7757a94cu},
    endProduction
}};

enum class MiningNative { Odyssee, ArcholosOre, ArcholosCave, ArcholosAraxos };

struct MiningProfile {
    const char* mobState;
    const char* production;
    const char* instance;
    const char* counterPrefix;
    std::size_t counters;
    const wchar_t* label;
    std::array<Fingerprint, 4> script;
    MiningNative native = MiningNative::Odyssee;
    const char* extraPrefix = nullptr;
    std::size_t extraCounters = 0;
    const char* namedCounter = nullptr;
    std::array<Fingerprint, 5> extraScript{};
};

constexpr Fingerprint archolosEnd{"B_ENDPRODUCTIONDIALOG", 2706172, 49, 0x7bf7fabfu};
constexpr Fingerprint archolosLearn{"B_TEACHEXTRACTION_MYSELF", 2744439, 87, 0x17965743u};

constexpr MiningProfile mines[]{
    {"GOLDHACKEN", "MOBSI_GOLDHACKEN", "PC_GOLDHACKEN_ADDON_HOUR", "GOLDMOB", 53,
     L"Добыть всю руду", goldScript},
    {"ROTESERZHACKEN", "MOBSI_ROTESERZHACKEN", "PC_ROTESERZHACKEN_ADDON_HOUR", "REDOREMOB", 33,
     L"Добыть всю красную руду", {{
         {"ROTESERZHACKEN_S1", 2333950, 81, 0x896bc501u},
         {"PC_ROTESERZHACKEN_ADDON_HOUR_INFO", 2334228, 555, 0x1e8d0d67u},
         {"B_REDOREMOB_BESTIMMUNG", 2331765, 2185, 0x9dd65213u},
         endProduction
     }}},
    {"RUBINHACKEN", "MOBSI_RUBINHACKEN", "PC_RUBINHACKEN_ADDON_HOUR", "RUBINMOB", 18,
     L"Добыть все рубины", {{
         {"RUBINHACKEN_S1", 2337473, 81, 0x8409e211u},
         {"PC_RUBINHACKEN_ADDON_HOUR_INFO", 2337751, 555, 0x8803ad99u},
         {"B_RUBINMOB_BESTIMMUNG", 2336263, 1210, 0x6cc7aa2au},
         endProduction
     }}},
    // Verified against native Archolos 2.0.1. No names-only detection or
    // global inventory/proficiency deltas: a miss still uses one unit at a site.
    {"MINING_IRON", "MOBSI_MINING_IRON", "PC_MINING_IRON_HOUR",
     "MINING_IRON", 50, L"Добыть всё железо", {{
         {"MINING_IRON_S1", 2976457, 139, 0x65245cbau},
         {"PC_MINING_IRON_HOUR_INFO", 2980745, 432, 0xa0ea3623u},
         {"B_IRONMINE_CHECKWP", 2972539, 3918, 0x9453dc14u},
         archolosEnd
     }}, MiningNative::ArcholosOre, "MINING_IRON_SQ301", 10, nullptr, {{
         {"PC_MINING_IRON_HOUR_CONDITION", 2980722, 23, 0x8d08356au},
         {"PC_MINING_IRON_END_INFO", 2980557, 98, 0x62be3bb6u},
         archolosLearn
     }}},
    {"MINING_SILVER", "MOBSI_MINING_SILVER", "PC_MINING_SILVER_HOUR",
     "MINING_SILVER", 38, L"Добыть всё серебро", {{
         {"MINING_SILVER_S1", 2983697, 139, 0x4d4ec979u},
         {"PC_MINING_SILVER_HOUR_INFO", 2986267, 1046, 0x15256c17u},
         {"B_SILVERMINE_CHECKWP", 2981177, 2520, 0x2952f222u},
         archolosEnd
     }}, MiningNative::ArcholosOre, nullptr, 0, nullptr, {{
         {"PC_MINING_SILVER_HOUR_CONDITION", 2986244, 23, 0x56014f49u},
         {"PC_MINING_SILVER_END_INFO", 2986079, 98, 0x2cf28739u},
         archolosLearn
     }}},
    {"MINING_ORE", "MOBSI_MINING_ORE", "PC_MINING_ORE_HOUR",
     "MINING_ORE", 9, L"Добыть всю магическую руду", {{
         {"MINING_ORE_S1", 2987916, 139, 0xf83932d1u},
         {"PC_MINING_ORE_HOUR_INFO", 2988858, 563, 0xe6822009u},
         {"B_OREMINE_CHECKWP", 2987313, 603, 0xd65a30deu},
         archolosEnd
     }}, MiningNative::ArcholosOre, nullptr, 0, nullptr, {{
         {"PC_MINING_ORE_HOUR_CONDITION", 2988835, 23, 0x28f8d0e7u},
         {"PC_MINING_ORE_END_INFO", 2988670, 98, 0xe3f9d5beu},
         archolosLearn
     }}},
    {"GOLDHACKEN_CAVE", "MOBSI_GOLDHACKEN_CAVE", "PC_GOLDHACKEN_CAVE_ADDON_HOUR",
     "GOLDMOB_CAVE", 4, L"Добыть всё золото", {{
         {"GOLDHACKEN_CAVE_S1", 2752631, 205, 0x7becce93u},
         {"PC_GOLDHACKEN_CAVE_ADDON_HOUR_INFO", 2753799, 846, 0x8952a98cu},
         {"B_CAVE_CHECKWP", 2752369, 262, 0x87ca1afeu},
         archolosEnd
     }}, MiningNative::ArcholosCave, nullptr, 0, nullptr, {{
         {"PC_GOLDHACKEN_CAVE_ADDON_HOUR_CONDITION", 2753494, 23, 0xfa34e44eu},
         {"PC_GOLDHACKEN_CAVE_END_INFO", 2753298, 129, 0xba7ccc06u},
         archolosLearn,
         {"GOLDCOUNTER_CAVE_PICKAXEBROKE_PREPARE", 2753517, 80, 0x9c1a40f8u},
         {"GOLDCOUNTER_CAVE_PICKAXEBROKE_APPLY", 2753597, 202, 0x677bb598u}
     }}},
    {"GOLDHACKEN_ARAXOSMINE", "MOBSI_GOLDHACKEN_ARAXOSMINE", "PC_GOLDHACKEN_ARAXOSMINE_ADDON_HOUR",
     "GOLDMOB_ARAXOSMINE", 24, L"Добыть всё золото", {{
         {"GOLDHACKEN_ARAXOSMINE_S1", 2748283, 466, 0xb632282au},
         {"PC_GOLDHACKEN_ARAXOSMINE_ADDON_HOUR_INFO", 2751322, 1047, 0x25ca0cfeu},
         {"B_MINE_CHECKWP", 2746656, 1627, 0xf1d6f595u},
         archolosEnd
     }}, MiningNative::ArcholosAraxos, nullptr, 0, "GOLDMOB_ARAXOSMINE_NIKOLT_AMOUNT", {{
         {"PC_GOLDHACKEN_ARAXOSMINE_ADDON_HOUR_CONDITION", 2750734, 97, 0x31582e0bu},
         {"PC_GOLDHACKEN_ARAXOSMINE_END_INFO", 2750492, 175, 0x88af2148u},
         archolosLearn,
         {"GOLDCOUNTER_PICKAXEBROKE_PREPARE", 2750831, 80, 0x9ee4e4efu},
         {"GOLDCOUNTER_PICKAXEBROKE_APPLY", 2750911, 411, 0x0bebd817u}
     }}},
};

bool ArcholosMining(const MiningProfile& profile) {
    return profile.native != MiningNative::Odyssee;
}

bool ArcholosMiningActive() {
    return miningRun && ArcholosMining(*miningRun->profile);
}

const MiningProfile* MiningProduction(oCNpc& hero) {
    const auto* mob = hero.GetInteractMob();
    if (!mob) return nullptr;
    const auto production = ScriptInt("PLAYER_MOBSI_PRODUCTION", false);
    for (const auto& mine : mines) {
        if (IsMiningScript(mob->onStateFuncName.ToChar(), mine.mobState)
            && production && ScriptInt(mine.production, true) == production) return &mine;
    }
    return nullptr;
}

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

void TraceRecipeFingerprintOnce(const RecipeFingerprint& function, const char* reason, int offset,
                                std::uint32_t raw, std::uint32_t canonical, unsigned candidates) {
    static unsigned long generation = 0;
    static std::array<const RecipeFingerprint*, 24> seen{};
    if (generation != choiceGeneration) { generation = choiceGeneration; seen.fill(nullptr); }
    if (std::find(seen.begin(), seen.end(), &function) != seen.end()) return;
    const auto slot = std::find(seen.begin(), seen.end(), nullptr);
    if (slot == seen.end()) return;
    *slot = &function;
    TraceRecipeFingerprint(function.symbol, reason, offset, raw, canonical, candidates, choiceGeneration);
}

unsigned MatchRecipeScript(const RecipeFingerprint& function, unsigned variants) {
    auto* symbol = parser ? parser->GetSymbol(zSTRING(function.symbol)) : nullptr;
    if (!symbol || symbol->type != zPAR_TYPE_FUNC || !symbol->HasFlag(zPAR_FLAG_CONST)
        || symbol->HasFlag(zPAR_FLAG_CLASSVAR) || symbol->ele != function.parameters) {
        TraceRecipeFingerprintOnce(function, "symbol", -1, 0, 0, variants);
        return 0;
    }
    // Read the engine's live symbol, not a byte offset taken from a DAT on disk.
    int offset = -1;
    symbol->GetStackPos(offset, 0);
    const auto& bytecode = parser->stack;
    if (!bytecode.stack || offset < 0 || function.length <= 0 || bytecode.stacksize < function.length
        || offset > bytecode.stacksize - function.length) {
        TraceRecipeFingerprintOnce(function, "bounds", offset, 0, 0, variants);
        return 0;
    }
    const auto* body = reinterpret_cast<const unsigned char*>(bytecode.stack + offset);
    constexpr int whileOp = 427, endOp = 528, resumeAt = 422, exitAt = 533;
    constexpr unsigned char sourceWhile[]{61, 0xce, 0x54, 0, 0}; // CALL WHILE (21710)
    constexpr unsigned char sourceEnd[]{65, 0xd6, 0x29, 0, 0};     // PUSHVAR END (10710)
    const auto word = [body](int at) {
        return std::uint32_t(body[at]) | (std::uint32_t(body[at + 1]) << 8)
            | (std::uint32_t(body[at + 2]) << 16) | (std::uint32_t(body[at + 3]) << 24);
    };
    // Ikarus rewrites the one caller WHILE/END pair after its first run.
    // Accept only its exact two opcodes AND exact two in-function destinations.
    // A partial or different rewrite is hashed as-is and stays native.
    const bool normalized = function.ikarusWhile && function.length >= exitAt
        && body[whileOp] == 76 && word(whileOp + 1) == static_cast<std::uint32_t>(offset + exitAt)
        && body[endOp] == 75 && word(endOp + 1) == static_cast<std::uint32_t>(offset + resumeAt);
    auto raw = std::uint32_t{2166136261u};
    auto canonical = raw;
    const bool ownLayout = std::string_view(function.symbol) == "CRAFTINGVIEW_SHOW"
        && function.length >= recipeDivisorOperand + 4 && RecipeLayoutOwns(body, offset);
    for (int i = 0; i < function.length; ++i) {
        const auto token = normalized && i >= whileOp && i < whileOp + 5 ? sourceWhile[i - whileOp]
            : normalized && i >= endOp && i < endOp + 5 ? sourceEnd[i - endOp]
            : ownLayout && i >= recipeDivisorOperand && i < recipeDivisorOperand + 4
                ? oldRecipeDivisor[i - recipeDivisorOperand] : body[i];
        raw = (raw ^ body[i]) * 16777619u;
        canonical = (canonical ^ token) * 16777619u;
    }
    const unsigned found = (canonical == function.hash ? recipeOriginal : 0u)
        | (canonical == (function.alternate ? function.alternate : function.hash) ? recipeAlternate : 0u);
    if (!(found & variants))
        TraceRecipeFingerprintOnce(function, found ? "mixed-profile" : "hash", offset, raw, canonical, variants);
    return found & variants;
}

// Inspect the bounded current-thread SEH chain. Archolos Ikarus owns the
// native DoStack frame; no VM hook or script invocation is used here.
bool RecipeLayoutVmIdle() {
#if defined(G2NRI_LIFECYCLE_TEST)
    return recipeTestVmIdle;
#elif defined(_MSC_VER) && defined(_M_IX86)
    const auto* entry = reinterpret_cast<const unsigned char*>(0x00791960);
    constexpr unsigned char before[]{0x6a,0xff,0x68};
    constexpr unsigned char after[]{0x64,0xa1,0,0,0,0,0x50,0x64,0x89,0x25,0,0,0,0};
    if (std::memcmp(entry,before,sizeof before) || std::memcmp(entry+7,after,sizeof after)) return false;
    std::uint32_t handler=0;
    std::memcpy(&handler,entry+3,sizeof handler);
    if (!handler) return false;
    const auto top=__readfsdword(4), limit=__readfsdword(8);
    if (top<=limit || top-limit<8) return false;
    auto at=__readfsdword(0);
    for (unsigned depth=0;depth<512;++depth) {
        if (at==UINT32_MAX) return true;
        if (at<limit || at>top-8 || (at&3)) return false;
        std::uint32_t record[2]{};
        std::memcpy(record,reinterpret_cast<const void*>(static_cast<std::uintptr_t>(at)),sizeof record);
        if (record[1]==handler || record[1]==0x0082a880u || record[0]<=at) return false;
        at=record[0];
    }
    return false;
#else
    return false;
#endif
}

constexpr RecipeFingerprint recipeCardReset{{"CRAFTINGVIEW_RESET",11088625,13,0x30e9fb7bu},0,0};
bool RecipeRefreshAvailable() {
    return ScriptInt("CRAFTINGVIEWLASTCHOICE",true).has_value() && MatchRecipeScript(recipeCardReset,recipeEither);
}
void RequestRecipeCardRefresh() {
    if (RecipeRefreshAvailable()) {
        // Exactly the stock RESET action: invalidate a presentation cache,
        // never the native selected row or amount, and do not call the VM.
        int reset=-1;
        parser->GetSymbol(zSTRING("CRAFTINGVIEWLASTCHOICE"))->SetValue(reset,0);
    }
}
unsigned char* CurrentRecipeLiteralBody() {
    if (!parser) return nullptr;
    auto* symbol=parser->GetSymbol(zSTRING("CRAFTINGVIEW_SHOW"));
    if (!symbol || symbol->type!=zPAR_TYPE_FUNC || !symbol->HasFlag(zPAR_FLAG_CONST)
        || symbol->HasFlag(zPAR_FLAG_CLASSVAR) || symbol->ele!=3) return nullptr;
    int offset=-1;
    symbol->GetStackPos(offset,0);
    const auto& stack=parser->stack;
    if (!stack.stack || offset<0 || stack.stacksize<411 || offset>stack.stacksize-411) return nullptr;
    return reinterpret_cast<unsigned char*>(stack.stack+offset);
}
void ReleaseRecipeLayout(bool requestRefresh) {
    if (!recipeLayoutLease) return;
    if (!parser || recipeLayoutLease->scriptOwner!=parser || recipeLayoutLease->storage!=parser->stack.stack) {
        recipeLayoutLease.reset();recipeLayoutRestorePending=false;
        return;
    }
    if (!RecipeLayoutVmIdle()) return;
    const auto* symbol=parser->GetSymbol(zSTRING("CRAFTINGVIEW_SHOW"));
    auto* body=CurrentRecipeLiteralBody();
    if (body && symbol==recipeLayoutLease->symbol && RecipeLayoutOwns(body,recipeLayoutLease->offset)
        && body==reinterpret_cast<unsigned char*>(parser->stack.stack+recipeLayoutLease->offset)) {
        // Exact owned operand, same parser storage and function identity.
        std::memcpy(body+recipeDivisorOperand,oldRecipeDivisor,sizeof oldRecipeDivisor);
        recipeLayoutRestorePending=requestRefresh && ScriptInt("CRAFTINGVIEW_ISOPEN",true)==1;
        if (recipeLayoutRestorePending) RequestRecipeCardRefresh();
        TraceChoice("recipe-layout-restored",manager);
    }
    recipeLayoutLease.reset();
}
bool RecipeLayoutFits(Box box) {
    const auto& view=*manager->DlgChoice;
    if (!HasRows(view)) return false;
    std::vector<std::string> rows;
    for (int i=0;i<view.Choices;++i) {
        const auto* row=view.ListTextLines[i];
        if (!row || row->Text.Length()>1024) return false;
        rows.emplace_back(row->Text.ToChar());
    }
    const auto measure=[&](std::string_view text) {
        return view.ViewFont.Font->GetFontX(zSTRING(std::string(text).c_str()));
    };
    return BuildPanel(screen->psizex,screen->psizey,view.ViewFont.Font->GetFontY(),
        rows,-1,measure,SubtitleCeiling(),0,0,box,true).has_value();
}
void SyncRecipeLayout() {
    if (!recipeLayoutLease && (!parser || !HasArcholosDialogueScripts())) return;
    if (!RecipeLayoutVmIdle()) return;
    if (ScriptInt("CRAFTINGVIEW_ISOPEN",true)!=1) recipeLayoutRestorePending=false;
    const bool live=!finalShutdown && !loadDepth && parser && ogame && player && screen && zrenderer
        && ogame->hpBar && manager && ActiveChoiceSession()
        && ((manager->Npc==player && player->GetInteractMob()) || MageRobeContext()) && manager->DlgChoice && manager->DlgChoice!=manager->DlgStatus
        && !manager->IsWaitingForEnd && !manager->IsWaitingForClose && !miningRun
        && handoff.OwnsUI() && HasArcholosDialogueScripts() && !OtherUiOwnsInput();
    if (!live) {ReleaseRecipeLayout(true);return;}
    if (!HasFocus() || ogame->IsOnPause()) return;
    const auto box=NativePreviewCardBounds(screen->psizex,screen->psizey,ogame->hpBar->vsizex,true);
    if (!box || !HasStackedPreview(ArcholosListOverlay()) || !RecipeLayoutFits(*box)
        || !RecipeRefreshAvailable()) {ReleaseRecipeLayout(true);return;}
    auto variants=recipeEither;
    for (const auto& script:recipeScripts) variants=MatchRecipeScript(script,variants);
    for (const auto& script:recipeCardGeometryScripts) variants=MatchRecipeScript(script,variants);
    if (!variants) {ReleaseRecipeLayout(true);return;}
    auto* body=CurrentRecipeLiteralBody();
    if (!body) {ReleaseRecipeLayout(true);return;}
    const auto offset=static_cast<int>(body-reinterpret_cast<unsigned char*>(parser->stack.stack));
    if (recipeLayoutLease && RecipeLayoutOwns(body,offset)) {
        auto& lease=*recipeLayoutLease;
        if (lease.world==ogame->GetGameWorld() && lease.manager==manager && lease.mob==player->GetInteractMob()) {
            if (lease.width!=screen->psizex || lease.height!=screen->psizey || lease.nativeBarWidth!=ogame->hpBar->vsizex) {
                lease.width=screen->psizex;lease.height=screen->psizey;lease.nativeBarWidth=ogame->hpBar->vsizex;
                lease.observed=false;
                RequestRecipeCardRefresh();
            }
            return;
        }
    }
    ReleaseRecipeLayout(true);
    if (recipeLayoutLease || body[recipeDivisorOpcode]!=64
        || std::memcmp(body+recipeDivisorOperand,oldRecipeDivisor,sizeof oldRecipeDivisor)) return;
    // The audited SHOW has one divisor used by all native card layers.
    // 4 -> -2 moves its center from H*5/8 to H/4. The native HIDE/SHOW
    // rebuild retains actual ingredient colours, texts, item rendering and tabs.
    recipeLayoutLease=RecipeLayoutLease{parser,parser->stack.stack,parser->GetSymbol(zSTRING("CRAFTINGVIEW_SHOW")),
        offset,screen->psizex,screen->psizey,ogame->hpBar->vsizex,ogame->GetGameWorld(),manager,player->GetInteractMob(),false};
    recipeLayoutRestorePending=false;
    std::memcpy(body+recipeDivisorOperand,upperRecipeDivisor,sizeof upperRecipeDivisor);
    if (ScriptInt("CRAFTINGVIEW_ISOPEN",true)==1) RequestRecipeCardRefresh();
    TraceChoice("recipe-layout-relocated",manager);
}
void ObserveRelocatedRecipeCard(zCView* self) {
    if ((!recipeLayoutLease && !recipeLayoutRestorePending) || !rendering || !self || self==screen
        || !screen || !ogame || !ogame->hpBar || ScriptInt("CRAFTINGVIEW_ISOPEN",true)!=1) return;
    const auto handle=ScriptInt("CRAFTINGVIEW_DLG",true);
    if (!handle || !*handle || static_cast<std::uint32_t>(*handle)
        !=static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self))) return;
    const Box actual{self->pposx,self->pposy,self->psizex,self->psizey};
    if (!recipeLayoutLease) {
        const auto stock=NativePreviewCardBounds(screen->psizex,screen->psizey,ogame->hpBar->vsizex);
        if (stock && MatchesPreviewCardBounds(actual,*stock)) {recipeLayoutRestorePending=false;InvalidateChoice();}
        return;
    }
    if (!player || !manager || recipeLayoutLease->world!=ogame->GetGameWorld()
        || recipeLayoutLease->manager!=manager || recipeLayoutLease->mob!=player->GetInteractMob()
        || recipeLayoutLease->width!=screen->psizex || recipeLayoutLease->height!=screen->psizey
        || recipeLayoutLease->nativeBarWidth!=ogame->hpBar->vsizex
        || recipeLayoutLease->scriptOwner!=parser || !parser
        || recipeLayoutLease->storage!=parser->stack.stack) return;
    const auto upper=NativePreviewCardBounds(screen->psizex,screen->psizey,ogame->hpBar->vsizex,true);
    const bool observed=upper && MatchesPreviewCardBounds(actual,*upper);
    if (observed!=recipeLayoutLease->observed) {
        recipeLayoutLease->observed=observed;InvalidateChoice();
    }
}

std::string MiningCounterName(const MiningProfile& mine, std::size_t index) {
    const char* prefix = mine.counterPrefix;
    if (index >= mine.counters) {
        index -= mine.counters;
        if (index >= mine.extraCounters) return mine.namedCounter ? mine.namedCounter : "";
        prefix = mine.extraPrefix;
    }
    char name[48]{};
    std::snprintf(name, sizeof(name), "%s_%02u_AMOUNT", prefix, static_cast<unsigned>(index + 1));
    return name;
}

constexpr int archolosPickaxeLimit = 25;
constexpr int archolosFatigueLimit = 50;

std::optional<MiningProgress> ReadMiningProgress(const MiningProfile& mine) {
    MiningProgress result{};
    const auto count = mine.counters + mine.extraCounters + (mine.namedCounter ? 1 : 0);
    if (count > result.sites.size()) return std::nullopt;
    for (std::size_t i = 0; i < count; ++i) {
        const auto value = ScriptInt(MiningCounterName(mine, i), false);
        if (!value || *value < 0) return std::nullopt;
        result.sites[i] = *value;
    }
    if (mine.native == MiningNative::ArcholosCave || mine.native == MiningNative::ArcholosAraxos) {
        const auto pickaxe = ScriptInt("GOLDCOUNTER_PICKAXEBROKE", false);
        const auto fatigue = ScriptInt("GOLDCOUNTER_NEEDTOTAKEBREAK", false);
        if (!pickaxe || *pickaxe < 0 || *pickaxe > archolosPickaxeLimit
            || !fatigue || *fatigue < 0 || *fatigue > archolosFatigueLimit) return std::nullopt;
        if (mine.native == MiningNative::ArcholosAraxos && ScriptInt("SQ119_NEEDTOREST", false) != 0)
            return std::nullopt;
        result.gold = GoldMiningState{*pickaxe, *fatigue};
    }
    return result;
}

bool NativeGoldStops(const MiningProfile& mine, const MiningProgress& before) {
    if (!before.gold) return false;
    const auto [pickaxe, fatigue] = *before.gold;
    // The verified callbacks can still spend a site unit after scheduling
    // a pickaxe break or ending for rest. Let the stock action run once, but
    // do not interpret that site delta as permission to submit another row.
    return pickaxe == archolosPickaxeLimit || (fatigue == archolosFatigueLimit
        && (mine.native == MiningNative::ArcholosAraxos || pickaxe == archolosPickaxeLimit - 1));
}

bool NativeGoldAdvanced(const MiningProgress& before, const MiningProgress& after) {
    if (!before.gold) return !after.gold;
    const auto [pickaxe, fatigue] = *before.gold;
    return after.gold && after.gold->pickaxe == pickaxe + 1
        && after.gold->fatigue == (std::min)(fatigue + 1, archolosFatigueLimit);
}

std::optional<std::size_t> AdvancedMiningSite(const MiningCounters& before, const MiningCounters& after) {
    std::optional<std::size_t> changed;
    for (std::size_t i = 0; i < before.size(); ++i) {
        if (after[i] == before[i]) continue;
        if (after[i] <= before[i] || after[i] - before[i] != 1 || changed) return std::nullopt;
        changed = i;
    }
    return changed;
}

struct MiningOption { int row, instance, action; const MiningProfile* profile; };

std::optional<MiningOption> CurrentMining(zCViewDialogChoice& view, bool requireMobReady = true) {
    if (!parser || !player || manager->Npc != player || manager->Mode != Manager::INFO_MGR_MODE_INFO
        || boundView != &view) return std::nullopt;
    const auto* mine = MiningProduction(*player);
    if (!mine) return std::nullopt;
    auto* mob = player->GetInteractMob();
    if (!mob || (requireMobReady && !mob->IsInState(player, 1))) return std::nullopt;
    for (const auto& fingerprint : mine->script) if (!MatchesScript(fingerprint)) return std::nullopt;
    for (const auto& fingerprint : mine->extraScript)
        if (fingerprint.symbol && !MatchesScript(fingerprint)) return std::nullopt;
    const int action = parser->GetIndex(zSTRING(mine->script[1].symbol));
    const int instance = parser->GetIndex(zSTRING(mine->instance));
    if (action < 0 || instance < 0) return std::nullopt;
    std::optional<MiningOption> result;
    for (const auto& binding : bindings) {
        if (binding.instance != instance || binding.action != action) continue;
        if (result || binding.row < 0 || binding.row >= view.Choices
            || binding.row >= view.ListTextLines.GetNumInList()) return std::nullopt;
        const auto* line = view.ListTextLines[binding.row];
        if (!line || binding.text != line->Text.ToChar()) return std::nullopt;
        result = MiningOption{binding.row, instance, action, mine};
    }
    return result;
}

std::string MiningLabel(const MiningProfile* profile) {
    if (!profile) return {};
    char text[64]{};
    return WideCharToMultiByte(1251, 0, profile->label, -1, text, sizeof(text), nullptr, nullptr) > 0
        ? std::string(text) : std::string{};
}

bool SameView(const Frame& previous, const zCViewDialogChoice* choice) {
    const auto* mob = player->GetInteractMob();
    return previous.view == choice && (previous.npc == manager->Npc || (manager->IsDone && !manager->Npc))
        && previous.hero == player && (!mob || previous.mob == mob) && previous.nativeFont == choice->ViewFont.Font
        && previous.world == ogame->GetGameWorld() && previous.width == screen->psizex
        && previous.height == screen->psizey;
}

bool SameSession(const Frame& previous, const zCViewDialogChoice* choice) {
    return SameView(previous, choice) && previous.info == manager->Info && previous.mode == manager->Mode;
}

bool SameChoices(const Frame& snapshot, zCViewDialogChoice& choice) {
    if (static_cast<int>(snapshot.choices.size()) != choice.Choices) return false;
    for (int i = 0; i < choice.Choices; ++i) {
        const auto* row = choice.ListTextLines[i];
        if (!row || snapshot.choices[i] != row->Text.ToChar()) return false;
    }
    return true;
}

void PaintCursor(Visuals& view, Point point) {
    auto& sprite = view.pointer;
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

int RecipeDisplayedSelection(const Frame& current) {
    // When the card is visible, the stock script records the row it last
    // rendered. A stationary mouse after scrolling may point to a different
    // row without issuing a new native Select.
    if (HasStackedPreview(current.archolosList) && ScriptInt("CRAFTINGVIEW_ISOPEN", true) == 1) {
        const auto displayed = ScriptInt("CRAFTINGVIEWLASTCHOICE", true);
        if (displayed && *displayed >= 0 && *displayed < static_cast<int>(current.choices.size()))
            return *displayed;
    }
    return current.selected;
}

void PaintChoice(Visuals& view, const Frame& current, zCFont* font, float scale, bool nativeOnly = false) {
    const auto& panel = current.panel;
    const auto box = panel.frame;
    view.zoom = {box, scale};
    const auto point = current.interactive ? ui->mouse.Position() : std::nullopt;
    if (current.interactive && point != lastPointer) {
        lastPointer = point;
        keyboardHighlight = !point;
    }
    const auto highlight = nativeOnly ? ChoiceHighlight{current.selected}
        : (current.interactive && current.archolosList == ArcholosList::Recipe)
            ? ChoiceHighlight{RecipeDisplayedSelection(current)}
            : current.interactive ? panel.Highlight(point, keyboardHighlight, current.selected) : ChoiceHighlight{};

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
        view.Text(row, line.text, highlighted ? Bright : (current.npc != current.hero ? DialoguePaper : Paper), *font);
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
    if (panel.miningTab.w) {
        const auto tab = panel.miningTab;
        const bool over = highlight.control == HighlightControl::Mining;
        for (int y = 0; y < tab.h; ++y) {
            const int chamfer = (std::max)(0, 5 - y);
            view.Fill({tab.x + chamfer, tab.y + y, tab.w - 2 * chamfer, 1}, over ? Hover : Background);
            view.Fill({tab.x + chamfer, tab.y + y, 1, 1}, Border);
            view.Fill({tab.Right() - chamfer - 1, tab.y + y, 1, 1}, Border);
        }
        view.Fill({tab.x + 5, tab.y, tab.w - 10, 1}, Border);
        view.Text({tab.x + 7, tab.y + 2, tab.w - 14, tab.h - 2}, MiningLabel(MiningProduction(*player)), over ? Bright : Paper, *font);
    }
    zrenderer->SetAlphaBlendSource(alpha);
    view.text.DrawItems();
}

bool PrepareChoice(zCViewDialogChoice& view) {
    auto* nativeFont = view.ViewFont.Font;
    const int ceiling = SubtitleCeiling();
    const auto mode = HasArcholosDialogueScripts() ? ArcholosListOverlay() : ArcholosList::None;
    const auto recipeTop = HasPreviewPanel(mode) ? RecipePanelTop() : std::optional<int>(0);
    if (!recipeTop) { ReportRecipeLayout(); return false; }
    const auto recipeCard = HasStackedPreview(mode) ? RecipeStackedCard() : std::nullopt;
    if (!frame || !SameSession(*frame, &view) || !SameChoices(*frame, view)
        || frame->generation != choiceGeneration || frame->subtitleCeiling != ceiling
        || frame->archolosList != mode || frame->previewTop != *recipeTop || frame->recipeCard != recipeCard) {
        DropFrame();
        std::vector<std::string> choices;
        choices.reserve(view.Choices);
        for (int i = 0; i < view.Choices; ++i) {
            auto* row = view.ListTextLines[i];
            if (!row || row->Text.Length() > 1024) return false;
            choices.emplace_back(row->Text.ToChar());
        }
        const int exit = manager->Mode == Manager::INFO_MGR_MODE_INFO
            ? ExitIndex(choices, manager->IndexBye, ExitDescriptor()) : -1;
        const auto build = [&](zCFont* chosen) {
            const auto measure = [chosen](std::string_view word) {
                return chosen->GetFontX(zSTRING(std::string(word).c_str()));
            };
            const auto mining = CurrentMining(view, false);
            const int tabWidth = mining ? measure(MiningLabel(mining->profile)) : 0;
            if (recipeCard) {
                const auto shifted=ogame && ogame->hpBar
                    ? NativePreviewCardBounds(screen->psizex,screen->psizey,ogame->hpBar->vsizex,true) : std::nullopt;
                const bool underCard=recipeLayoutLease && shifted==recipeCard;
                if (auto stacked=BuildPanel(screen->psizex,screen->psizey,chosen->GetFontY(),choices,
                                            exit,measure,ceiling,tabWidth,*recipeTop,recipeCard,underCard))
                    return stacked;
            }
            auto panel = BuildPanel(screen->psizex, screen->psizey, chosen->GetFontY(), choices,
                                    exit, measure, ceiling, tabWidth, *recipeTop);
            if (!panel && tabWidth)
                panel = BuildPanel(screen->psizex, screen->psizey, chosen->GetFontY(), choices, exit, measure, ceiling);
            return panel;
        };
        auto* font = nativeFont;
        std::optional<Panel> panel;
        if (RealNpcDialogue() && std::all_of(choices.begin(), choices.end(), [nativeFont](const auto& text) {
            return SupportsDialogueText(*nativeFont, text);
        })) {
            if (auto* larger = LargerDialogueFont(nativeFont, false, [&](auto* candidate) {
                return (panel = build(candidate)).has_value();
            })) font = larger;
        }
        if (!panel) panel = build(font);
        if (!panel) {
            if (mode == ArcholosList::Recipe) ReportRecipeLayout();
            else if (mode == ArcholosList::PrayerPreview) TraceChoice("prayer-preview-layout",manager);
            return false;
        }
        panel->Follow(view.ChoiceSelected);
        frame.emplace(Frame{&view, manager->Npc, player, player->GetInteractMob(), manager->Info,
                            ogame->GetGameWorld(), nativeFont, font, manager->Mode, screen->psizex, screen->psizey,
                            view.ChoiceSelected, 0, ceiling, *recipeTop, mode,
                            HasPreviewPanel(mode) && ui ? ui->mouse.Position() : std::nullopt,
                            recipeCard, choiceGeneration, false, false,
                            std::move(choices), std::move(*panel)});
    }
    if (frame->selected != view.ChoiceSelected) {
        frame->selected = view.ChoiceSelected;
        frame->panel.Follow(frame->selected);
        frame->scrollDelta = 0;
    }
    auto& panel = frame->panel;
    panel.offset = std::clamp(panel.offset + std::exchange(frame->scrollDelta, 0), 0, panel.MaxOffset());
    const auto* viewResources = EnsureVisuals();
    return viewResources && viewResources->color.backTex != nullptr;
}

// Invalidate painted rows when the native manager repopulates either list.
void __fastcall CollectOptions(Manager*, void*);
auto CollectHook = Union::CreateHook(SIGNATURE_OF(&Manager::CollectInfos), &CollectOptions, Union::HookType::Hook_Detours);
void __fastcall CollectOptions(Manager* self, void* edx) {
    if (finalShutdown) {
        CollectHook(self, edx);
        return;
    }
    if (collector) {
        CollectHook(self, edx);
        return;
    }
    manager = self;
    collector = self;
    pendingInfo = nullptr;
    bindings.clear();
    robeCandidates.clear();
    SuspendChoiceInput();
    ++choiceGeneration;
    if (!handoff.OwnsUI()) TraceChoice("collect-infos", self);
    CollectHook(self, edx);
    if (finalShutdown) return;
    ReconcileRobeBindings(self);
    robeCandidates.clear();
    boundView = self->DlgChoice;
    boundInfoGeneration = ++choiceGeneration;
    pendingInfo = nullptr;
    collector = nullptr;
}

oCInfo* __fastcall ReadOption(oCInfoManager*, void*, oCNpc*, oCNpc*, int);
auto ReadOptionHook = Union::CreateHook(SIGNATURE_OF(&oCInfoManager::GetInfoUnimportant),
                                       &ReadOption, Union::HookType::Hook_Detours);
oCInfo* __fastcall ReadOption(oCInfoManager* self, void* edx, oCNpc* npc, oCNpc* hero, int index) {
    auto* info = ReadOptionHook(self, edx, npc, hero, index);
    if (collector && npc == collector->Npc && hero == collector->Player) {
        pendingInfo = info;
        if (info) RememberRobeCandidate(info,info->pd.description);
    }
    return info;
}

zSTRING& __fastcall ReadOptionText(oCInfo*, void*);
auto OptionTextHook = Union::CreateHook(SIGNATURE_OF(&oCInfo::GetText), &ReadOptionText, Union::HookType::Hook_Detours);
zSTRING& __fastcall ReadOptionText(oCInfo* info, void* edx) {
    auto& text = OptionTextHook(info, edx);
    if (collector && (collector->Npc == collector->Player || MageRobeOwner(collector))) {
        pendingInfo = info;
        RememberRobeCandidate(info,text);
    }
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
    if (!finalShutdown && match && view->Choices == row + 1 && view->ListTextLines.GetNumInList() == view->Choices) {
        if (const auto* line = view->ListTextLines[row])
            bindings.push_back({row, info->instance, info->pd.information, info->pd.nr, line->Text.ToChar()});
    }
}

int __fastcall CollectSubchoices(Manager*, oCInfo*);
auto CollectSubchoicesHook = Union::CreateHook(SIGNATURE_OF(&Manager::CollectChoices),
    &CollectSubchoices, Union::HookType::Hook_Detours);
int __fastcall CollectSubchoices(Manager* self, oCInfo* info) {
    if (finalShutdown) return CollectSubchoicesHook(self, info);
    manager = self;
    SuspendChoiceInput();
    ++choiceGeneration;
    if (!handoff.OwnsUI()) TraceChoice("collect-choices", self);
    return CollectSubchoicesHook(self, info);
}

void __fastcall AcceptInfo(Manager*, oCInfo*);
auto AcceptInfoHook = Union::CreateHook(
    SIGNATURE_OF(static_cast<void(__fastcall Manager::*)(oCInfo*)>(&Manager::OnInfo)),
    &AcceptInfo, Union::HookType::Hook_Detours);
void __fastcall AcceptInfo(Manager* self, oCInfo* info) {
    if (finalShutdown) {
        AcceptInfoHook(self, info);
        return;
    }
    if (miningRun) {
        if (!info || self != manager || info->instance != miningRun->instance
            || info->pd.information != miningRun->action
            || handoff.State() != ChoiceHandoff::Phase::Pending || miningRun->executing
            || (ArcholosMiningActive() && (!DialogEnvironmentAvailable() || GameOwnsDialogue()
                || player != nativePlayer || ogame->GetGameWorld() != nativeWorld || self->Npc != player
                || self->DlgChoice != submittedView || player->GetInteractMob() != miningRun->mob
                || MiningProduction(*player) != miningRun->profile))) {
            UseNativeUI("auto-unexpected-action");
        } else {
            miningRun->executing = true;
            miningRun->accepted = true;
        }
    }
    if (!miningRun && self == manager && info && self->DlgChoice == submittedView) handoff.Confirm();
    TraceChoice("native-info", self);
    AcceptInfoHook(self, info);
    if (finalShutdown || !miningRun || !miningRun->executing) return;
    miningRun->executing = false;
    const auto production = ScriptInt("PLAYER_MOBSI_PRODUCTION", false);
    if (production && production == ScriptInt("MOBSI_NONE", true)) {
        TraceChoice("auto-production-ended", self);
        miningRun.reset();
        ResetHandoff();
        SuspendChoiceInput();
        return;
    }
    const auto& profile = *miningRun->profile;
    if (NativeGoldStops(profile, miningRun->before)) {
        UseNativeUI("auto-native-gold-limit");
        return;
    }
    const auto progress = ReadMiningProgress(profile);
    const auto site = progress ? AdvancedMiningSite(miningRun->before.sites, progress->sites) : std::nullopt;
    if (!site || !NativeGoldAdvanced(miningRun->before, *progress)
        || (ArcholosMining(profile) && miningRun->site && miningRun->site != site)) {
        UseNativeUI("auto-no-progress");
        return;
    }
    if (ArcholosMining(profile)) {
        miningRun->site = site;
        miningRun->before = *progress;
    }
    handoff.Confirm();
    TraceChoice("auto-progress", self);
}

void __fastcall AcceptSubchoice(Manager*, oCInfoChoice*);
auto AcceptSubchoiceHook = Union::CreateHook(
    SIGNATURE_OF(static_cast<void(__fastcall Manager::*)(oCInfoChoice*)>(&Manager::OnChoice)),
    &AcceptSubchoice, Union::HookType::Hook_Detours);
void __fastcall AcceptSubchoice(Manager* self, oCInfoChoice* choice) {
    if (finalShutdown) {
        AcceptSubchoiceHook(self, choice);
        return;
    }
    if (!miningRun && self == manager && choice && self->DlgChoice == submittedView) handoff.Confirm();
    TraceChoice("native-choice", self);
    AcceptSubchoiceHook(self, choice);
}

bool CurrentFrame(zCViewDialogChoice* choice) {
    return frame && frame->interactive && handoff.OwnsUI() && ChoiceContext(choice)
        && ReadyToChoose(*choice) && HasRows(*choice)
        && SameSession(*frame, choice) && SameChoices(*frame, *choice) && frame->generation == choiceGeneration
        && (!HasPreviewPanel(frame->archolosList) || RecipePanelTop() == frame->previewTop)
        && (!HasStackedPreview(frame->archolosList) || RecipeStackedCard() == frame->recipeCard)
        && (frame->archolosList != ArcholosList::TrophyOffer || MatchesArcholosMarkusTrophies());
}

void SubmitChoice(zCViewDialogChoice& choice, int row, int confirm = KEY_RETURN);

void AdvanceMining(zCViewDialogChoice& choice) {
    const auto mine = CurrentMining(choice);
    const auto progress = ReadMiningProgress(*miningRun->profile);
    if (!mine || mine->profile != miningRun->profile || !progress || player->GetInteractMob() != miningRun->mob
        || mine->instance != miningRun->instance || mine->action != miningRun->action
        || (ArcholosMiningActive() && (!DialogEnvironmentAvailable() || GameOwnsDialogue()
            || !miningRun->site || *progress != miningRun->before))) {
        UseNativeUI("auto-view-not-verified");
        return;
    }
    miningRun->before = *progress;
    SubmitChoice(choice, mine->row);
}

void __fastcall TrackManager(Manager*, void*);
auto UpdateHook = Union::CreateHook(SIGNATURE_OF(&Manager::Update), &TrackManager, Union::HookType::Hook_Detours);
void __fastcall TrackManager(Manager* self, void* edx) {
    if (finalShutdown) {
        UpdateHook(self, edx);
        return;
    }
    manager = self;
    SyncRecipeLayout();
    UpdateHook(self, edx);
    if (finalShutdown || SuspendUnfocusedDialogue()) return;
    auto* choice = self->DlgChoice;
    if (frame && !CurrentFrame(choice)) {
        if (ChoiceContext(choice) && SameView(*frame, choice)) InvalidateChoice();
        else DropFrame();
    }
    SyncPointer();
    if (handoff.OwnsUI()) return;
    if (ArcholosMiningActive() && (!DialogEnvironmentAvailable() || !ActiveChoiceSession())) {
        UseNativeUI("auto-archolos-context-ended");
        return;
    }
    if (!HasFocus() && handoff.State() != ChoiceHandoff::Phase::NativeOnly) UseNativeUI("focus-loss");
    if (!ogame || ogame->GetGameWorld() != nativeWorld || player != nativePlayer
        || (self->Npc && self->Npc != nativeNpc)
        || (nativeMob && player->GetInteractMob() && player->GetInteractMob() != nativeMob)) {
        miningRun.reset();
        ResetHandoff();
        return;
    }
    if (handoff.State() == ChoiceHandoff::Phase::NativeOnly && recoverNpcAfterGeneration
        && *recoverNpcAfterGeneration != choiceGeneration && DialogEnvironmentAvailable()
        && ActiveChoiceSession() && self->Npc == nativeNpc && self->Npc != player
        && !player->GetInteractMob() && choice && choice != self->DlgStatus
        && choice->ViewParent && HasRows(*choice) && ReadyToChoose(*choice)) {
        // A new native list is authoritative. Never replay the old click or rescue an auto-mining run.
        ResetHandoff();
        TraceChoice("npc-choice-recovered", self);
        return;
    }
    if (!miningRun && handoff.State() == ChoiceHandoff::Phase::Confirmed) {
        // An accepted manual choice can run a long script, trade or build a nested list.
        if (self->IsWaitingForEnd || self->IsDone || self->Mode == Manager::INFO_MGR_MODE_TRADE
            || (choice && ReadyToChoose(*choice))) ResetHandoff();
        return;
    }
    const bool rebuilt = submittedView != choice || submittedGeneration != choiceGeneration;
    const auto outcome = handoff.Observe(GetTickCount64(), rebuilt, choice && ReadyToChoose(*choice) && (!miningRun || rebuilt));
    switch (outcome) {
    case ChoiceHandoff::Outcome::Complete:
        TraceChoice("native-ready", self);
        if (miningRun) AdvanceMining(*choice);
        else ResetHandoff();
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

void __fastcall StartInfoSession(Manager*, oCNpc*);
auto SetNpcHook = Union::CreateHook(SIGNATURE_OF(&Manager::SetNpc), &StartInfoSession, Union::HookType::Hook_Detours);
void __fastcall StartInfoSession(Manager* self, oCNpc* npc) {
    if (finalShutdown) {
        SetNpcHook(self, npc);
        return;
    }
    manager = self;
    // SetNpc ignores calls during an active conversation, including repeated calls for the same NPC.
    if (self->IsDone) {
        adanosGuard.reset();
        miningRun.reset();
        bindings.clear();
        boundView = nullptr;
        ResetHandoff();
        ReleaseView();
    }
    SetNpcHook(self, npc);
}

void __fastcall ExitInfoSession(Manager*, void*);
auto ExitInfoHook = Union::CreateHook(SIGNATURE_OF(&Manager::OnExit), &ExitInfoSession, Union::HookType::Hook_Detours);
void __fastcall ExitInfoSession(Manager* self, void* edx) {
    if (finalShutdown) {
        ExitInfoHook(self, edx);
        return;
    }
    if (self == manager) {
        if (!miningRun && self->DlgChoice == submittedView) handoff.Confirm();
        InvalidateChoice();
        pointerSession.reset();
        ReleasePointer();
    }
    ExitInfoHook(self, edx);
}

void __fastcall EndInfoSession(Manager*, void*);
auto EndInfoHook = Union::CreateHook(SIGNATURE_OF(&Manager::OnTermination), &EndInfoSession, Union::HookType::Hook_Detours);
void __fastcall EndInfoSession(Manager* self, void* edx) {
    if (finalShutdown) {
        EndInfoHook(self, edx);
        return;
    }
    TraceChoice("native-termination", self);
    if (self == manager) {
        if (miningRun && !miningRun->executing) UseNativeUI("auto-termination");
        else if (!miningRun && handoff.State() != ChoiceHandoff::Phase::NativeOnly) ResetHandoff();
        InvalidateChoice();
        pointerSession.reset();
        ReleasePointer();
    }
    EndInfoHook(self, edx);
}

void __fastcall BeginTrade(Manager*, void*);
auto TradeBeginHook = Union::CreateHook(SIGNATURE_OF(&Manager::OnTradeBegin), &BeginTrade, Union::HookType::Hook_Detours);
void __fastcall BeginTrade(Manager* self, void* edx) {
    if (finalShutdown) {
        TradeBeginHook(self, edx);
        return;
    }
    if (self == manager) {
        InvalidateChoice();
        ReleasePointer();
    }
    TradeBeginHook(self, edx);
}

// Keep the native draw traversal and its opening/closing bookkeeping.
zCViewDialogChoice* suppressedChoice = nullptr;

bool IsAutoChoiceView(const zCViewDraw* view) {
    return !finalShutdown && miningRun && !ArcholosMiningActive() && miningRun->accepted && manager && view == manager->DlgChoice && view != manager->DlgStatus
        && (view == submittedView || view == boundView) && !loadDepth && ogame && player
        && player == nativePlayer && ogame->GetGameWorld() == nativeWorld
        && manager->Player == player && manager->Npc == player && manager->Mode == Manager::INFO_MGR_MODE_INFO
        && !manager->IsDone && !manager->IsWaitingForEnd && player->GetInteractMob() == miningRun->mob
        && !ogame->IsOnPause() && HasFocus() && !OtherUiOwnsInput() && MiningProduction(*player) == miningRun->profile;
}

void __fastcall AdvanceChoiceFX(zCViewFX*, void*);
auto ChoiceFxHook = Union::CreateHook(SIGNATURE_OF(&zCViewFX::Blit),
    &AdvanceChoiceFX, Union::HookType::Hook_Detours);
void __fastcall AdvanceChoiceFX(zCViewFX* self, void* edx) {
    if (!IsAutoChoiceView(self)) {
        ChoiceFxHook(self, edx);
        return;
    }
    // Update waits for the flags set by the original FX pass. Shorten only its local thresholds.
    constexpr float maxTransition = 0.040f;
    const auto open = self->DurationOpen;
    const auto close = self->DurationClose;
    if (manager->IsWaitingForOpen && self->TimeOpen > 0 && open > maxTransition)
        self->DurationOpen = maxTransition;
    if (manager->IsWaitingForClose && self->TimeClose > 0 && close > maxTransition)
        self->DurationClose = maxTransition;
    ChoiceFxHook(self, edx);
    if (finalShutdown) return;
    self->DurationOpen = open;
    self->DurationClose = close;
}

void __fastcall PaintNativeTexture(zCViewDraw*, void*);
auto NativeTextureHook = Union::CreateHook(SIGNATURE_OF(&zCViewDraw::BlitTexture),
    &PaintNativeTexture, Union::HookType::Hook_Detours);
void __fastcall PaintNativeTexture(zCViewDraw* self, void* edx) {
    if (self == suppressedChoice) return;
    if (IsAutoChoiceView(self)) {
        if (!miningRun->tracedBackground) {
            miningRun->tracedBackground = true;
            TraceChoice("auto-choice-background", manager);
        }
        return;
    }
    NativeTextureHook(self, edx);
}

void __fastcall PaintNativeText(zCViewDialogChoice*, void*);
auto NativeTextHook = Union::CreateHook(SIGNATURE_OF(&zCViewDialogChoice::BlitText),
    &PaintNativeText, Union::HookType::Hook_Detours);
void __fastcall PaintNativeText(zCViewDialogChoice* self, void* edx) {
    if (self != suppressedChoice && !IsAutoChoiceView(self)) NativeTextHook(self, edx);
}

template<class DrawNative>
bool DrawShipChoices(zCViewDialogChoice& choice, DrawNative native) {
    if (&choice == suppressedChoice || !DialogEnvironmentAvailable() || !VerifiedShipTrialog()
        || manager->Mode != Manager::INFO_MGR_MODE_CHOICE || manager->DlgStatus == &choice
        || !choice.ViewParent || choice.TimeOpen > 0 || choice.TimeClose > 0
        || !HasRows(choice) || !ReadyToChoose(choice)) return false;

    // This frame is deliberately not stored in the input adapter's frame or
    // pointer session. The original C_INFO and highlighted index own every
    // navigation and confirmation, including ZGamePad and keyboard.
    Frame visual;
    visual.width = screen->psizex;
    visual.height = screen->psizey;
    visual.selected = choice.ChoiceSelected;
    visual.font = choice.ViewFont.Font;
    if (visual.selected < 0 || visual.selected >= choice.Choices) return false;
    for (int i = 0; i < choice.Choices; ++i) {
        const auto* row = choice.ListTextLines[i];
        if (!row || row->Text.Length() > 1024) return false;
        visual.choices.emplace_back(row->Text.ToChar());
    }
    const auto measure = [&](std::string_view text) {
        return visual.font->GetFontX(zSTRING(std::string(text).c_str()));
    };
    auto panel = BuildPanel(visual.width, visual.height, visual.font->GetFontY(),
                            visual.choices, -1, measure, SubtitleCeiling());
    auto* visuals = panel ? EnsureVisuals() : nullptr;
    if (!visuals || !visuals->color.backTex) return false;
    visual.panel = std::move(*panel);
    visual.panel.Follow(visual.selected);

    const auto previous = std::exchange(suppressedChoice, &choice);
    native(); // Keep native view state, animations and callback registrations.
    suppressedChoice = finalShutdown ? nullptr : previous;
    if (!finalShutdown && manager && manager->DlgChoice == &choice && ui && ui->visuals.get() == visuals)
        PaintChoice(*visuals, visual, visual.font, 1.0f, true);
    return true;
}

template<class DrawNative>
void DrawChoicePass(zCViewDraw* self, DrawNative native) {
    auto* choice = !finalShutdown && manager ? manager->DlgChoice : nullptr;
    if (choice && self == choice && YieldScriptDialogue()) {
        if (!DrawShipChoices(*choice, native)) native();
        return;
    }
    const bool behindStats = choice && self == choice && ChoiceBehindStats(choice);
    if (!choice || self != choice || suppressedChoice == choice || (!behindStats && !ChoiceContext(choice))
        || IsAutoChoiceView(choice)) {
        native();
        return;
    }

    if (behindStats) {
        InvalidateChoice();
        ReleasePointer();
        if (frame) frame->scrollDelta = 0;
        const bool paint = HasRows(*choice) && PrepareChoice(*choice);
        if (!paint) {
            native();
            return;
        }
        const auto prior = std::exchange(suppressedChoice, choice);
        native();
        suppressedChoice = finalShutdown ? nullptr : prior;
        if (finalShutdown) return;
        drewChoice = true;
        if (paint && frame && ui && ui->visuals)
            PaintChoice(*ui->visuals, *frame, frame->font, 1.0f);
        return;
    }

    // Keep an outgoing snapshot during native close even if the manager already cleared the rows.
    const bool closing = choice->TimeClose > 0 || manager->IsWaitingForClose || manager->IsWaitingForEnd;
    const bool previous = frame && SameView(*frame, choice);
    const bool supported = ActiveChoiceSession();
    const bool fresh = supported && !closing && HasRows(*choice);
    const bool paint = fresh ? PrepareChoice(*choice) && !frame->hidden : closing && previous && !frame->hidden;
    const bool knownEmpty = choice->Choices == 0 && choice->ListTextLines.GetNumInList() == 0
        && (closing || manager->IsWaitingForOpen || choice->TimeOpen > 0) && (previous || supported);
    const bool tail = previous && (closing || manager->IsDone || (!miningRun && frame && frame->hidden));
    if (!paint && !knownEmpty && !tail) {
        if (fresh || choice->Choices > 0) {
            if (tracedNativeShape != choiceGeneration) {
                tracedNativeShape = choiceGeneration;
                TraceChoice("native-choice-shape", manager, choice->Choices);
            }
            InvalidateChoice();
            pointerSession.reset();
            ReleasePointer();
        }
        native();
        return;
    }

    const float scale = ChoiceScale(choice->TimeOpen, choice->DurationOpen,
                                    choice->TimeClose, choice->DurationClose, choice->HasClosed != 0);
    if (paint && fresh && !CanKeepPointer()) {
        pointerSession = PointerSession{manager, ogame->GetGameWorld(), player, manager->Npc};
    }
    const bool interactive = paint && fresh && scale >= 1.0f && handoff.OwnsUI() && ReadyToChoose(*choice);
    if (interactive && !SyncPointer()) {
        // Re-acquiring a renderer/window after Alt+Tab may take another frame.
        InvalidateChoice();
        ReleasePointer();
        TraceChoice("mouse-lease-retry", manager);
        native();
        return;
    }
    const auto prior = std::exchange(suppressedChoice, choice);
    native();
    suppressedChoice = finalShutdown ? nullptr : prior;
    if (finalShutdown) return;
    drewChoice = true;
    if (paint && frame && ui && ui->visuals && scale > 0.0f) {
        frame->interactive = interactive && ReadyToChoose(*choice);
        if (!frame->interactive) SuspendChoiceInput();
        PaintChoice(*ui->visuals, *frame, frame->font, scale);
    } else {
        SuspendChoiceInput();
    }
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

bool IsSpeechView(const zCView* view) {
    return !finalShutdown && !loadDepth && ogame && screen && zrenderer && player
        && view == ogame->array_view[oCGame::GAME_VIEW_CONVERSATION] && ActiveNpcSpeechSession()
        && !(HasArcholosDialogueScripts() && ArcholosScene());
}

void RestoreSpeechLayout(zCView& view) {
    if (!speechBounds || speechBounds->view != &view) return;
    const auto previous = *speechBounds;
    speechBounds.reset();
    if (previous.styled == Box{view.vposx, view.vposy, view.vsizex, view.vsizey}) {
        view.SetSize(previous.native.w, previous.native.h);
        view.SetPos(previous.native.x, previous.native.y);
    }
    // Preserve any padding the engine has already reset for the next message.
    if (previous.styledPadding == std::array{view.px1, view.py1, view.px2, view.py2}) {
        view.px1 = previous.nativePadding[0];
        view.py1 = previous.nativePadding[1];
        view.px2 = previous.nativePadding[2];
        view.py2 = previous.nativePadding[3];
    }
}

void __fastcall PrepareSpeech(zCView*, void*, const zSTRING&, const zSTRING&, float, zCOLOR&);
auto PrepareSpeechHook = Union::CreateHook(SIGNATURE_OF(&zCView::PrintMessageCXY),
    &PrepareSpeech, Union::HookType::Hook_Detours);
void __fastcall PrepareSpeech(zCView* self, void* edx, const zSTRING& speaker, const zSTRING& text,
                             float duration, zCOLOR& color) {
    if (ogame && screen && self->owner == screen && self == ogame->array_view[oCGame::GAME_VIEW_CONVERSATION]) {
        RestoreSpeechLayout(*self);
        const Box native{self->vposx, self->vposy, self->vsizex, self->vsizey};
        const std::array nativePadding{self->px1, self->py1, self->px2, self->py2};
        if (IsSpeechView(self) && self->font && SupportsDialogueText(*self->font, speaker.ToChar())
            && SupportsDialogueText(*self->font, text.ToChar())) {
            std::optional<SpeechLayout> layout;
            const int width = screen->psizex, height = screen->psizey;
            if (auto* font = LargerDialogueFont(self->font, true, [&](auto* candidate) {
                const auto measure = [candidate](std::string_view value) {
                    return candidate->GetFontX(zSTRING(std::string(value).c_str()));
                };
                return (layout = FitSpeech(width, height, candidate->GetFontY(),
                                           speaker.ToChar(), text.ToChar(), measure)).has_value();
            })) {
                const int top = std::clamp(self->pposy, layout->padding, height / 2 - layout->height + layout->padding);
                self->SetSize(screen->anx(layout->width), screen->any(layout->height));
                self->SetPos(screen->anx((width - layout->width) / 2), screen->any(top));
                self->px1 = self->anx(layout->padding);
                self->px2 = 8192 - self->px1;
                self->py1 = self->any(layout->padding);
                self->py2 = 8192 - self->py1;
                speechBounds = SpeechBounds{self, native, {self->vposx, self->vposy, self->vsizex, self->vsizey},
                    nativePadding, {self->px1, self->py1, self->px2, self->py2}};
                auto* original = std::exchange(self->font, font);
                auto ink = Ink((color.dword & 0xFF000000) | (DialoguePaper & 0x00FFFFFF));
                // After DialogMessageCXY opens the view, ZenGin wraps both the message and name
                // and stores this font in their zCViewText entries.
                PrepareSpeechHook(self, edx, speaker, text, duration, ink);
                self->font = original;
                return;
            }
        }
    }
    PrepareSpeechHook(self, edx, speaker, text, duration, color);
}


// Archolos draws its preview through LeGo's VIEWPTR_RENDER -> zCView::Render
// -> DrawItems -> Blit. Its labels, arrows and 3D item are separate draws.
bool VerifiedRecipeCardView(zCView* self) {
    if (finalShutdown || loadDepth || !rendering || !frame || !frame->interactive
        || (!frame->panel.abovePreview && !frame->panel.belowPreview) || !frame->recipeCard || !HasStackedPreview(frame->archolosList)
        || !ogame || !screen || !zrenderer || !manager || !manager->DlgChoice || !self || self == screen
        || !self->backTex || (self->owner && self->owner != screen)) return false;
    const auto handle = ScriptInt("CRAFTINGVIEW_DLG", true);
    // Compare the script's 32-bit handle with the already live engine argument.
    // Never derive/dereference a C++ pointer from the script's integer.
    if (!handle || !*handle || static_cast<std::uint32_t>(*handle)
            != static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self))
        || ScriptInt("CRAFTINGVIEW_ISOPEN", true) != 1
        || ScriptInt("CRAFTINGVIEW_RENDERDLG", true).value_or(0) == 0) return false;
    return SubtitleCeiling() == frame->subtitleCeiling && !StatsMenuActive()
        && RecipeStackedCard() == frame->recipeCard && CurrentFrame(manager->DlgChoice)
        && ArcholosListOverlay() == frame->archolosList
        && MatchesPreviewCardBounds({self->pposx, self->pposy, self->psizex, self->psizey}, *frame->recipeCard);
}

// Keep the native draw path for opening, fading and closing. Only the texture
// changes during Blit; the native view still owns the original and its FX state.
void __fastcall PaintSpeechFrame(zCView*, void*);
auto SpeechFrameHook = Union::CreateHook(SIGNATURE_OF(&zCView::Blit),
    &PaintSpeechFrame, Union::HookType::Hook_Detours);
void __fastcall PaintSpeechFrame(zCView* self, void* edx) {
    ObserveRelocatedRecipeCard(self);
    if (VerifiedRecipeCardView(self)) {
        if (auto* view = EnsureVisuals(); view && view->color.backTex) {
            const Box card{self->pposx, self->pposy, self->psizex, self->psizey};
            auto* background = std::exchange(self->backTex, view->color.backTex);
            const auto ink = std::exchange(self->color, Ink(Background));
            const auto blend = std::exchange(self->alphafunc, zRND_ALPHA_FUNC_BLEND);
            const auto opacity = std::exchange(self->alpha, 255);
            SpeechFrameHook(self, edx); // Keep native viewport, text and layering.
            self->backTex = background;
            self->color = ink;
            self->alphafunc = blend;
            self->alpha = opacity;
            const auto previousZoom = std::exchange(view->zoom, ChoiceZoom{card, 1.0f});
            const auto alpha = zrenderer->GetAlphaBlendSource();
            zrenderer->SetAlphaBlendSource(zRND_ALPHA_SOURCE_MATERIAL);
            view->Fill({card.x, card.y, card.w, 1}, Border);
            view->Fill({card.x, card.Bottom() - 1, card.w, 1}, Border);
            view->Fill({card.x, card.y + 1, 1, card.h - 2}, Border);
            view->Fill({card.Right() - 1, card.y + 1, 1, card.h - 2}, Border);
            zrenderer->SetAlphaBlendSource(alpha);
            view->zoom = previousZoom;
            return;
        }
    }
    const bool shipSkin = !finalShutdown && !loadDepth && ogame && screen && zrenderer
        && self == ogame->array_view[oCGame::GAME_VIEW_CONVERSATION] && self->owner == screen
        && VerifiedShipTrialog();
    // In the scripted trialog the native hook owns text, names, colours,
    // font, placement and timing. Apply the skin to its actual view only.
    if ((shipSkin || IsSpeechView(self)) && self->owner && self->backTex) {
        if (auto* view = EnsureVisuals(); view && view->speech.backTex) {
            auto* background = std::exchange(self->backTex, view->speech.backTex);
            auto* font = self->font;
            const auto color = self->fontColor;
            SpeechFrameHook(self, edx);
            self->backTex = background;
            self->font = font;
            self->fontColor = color;
            return;
        }
    }
    SpeechFrameHook(self, edx);
}

void __fastcall GameRender(oCGame*, void*);
auto RenderHook = Union::CreateHook(SIGNATURE_OF(&oCGame::Render), &GameRender, Union::HookType::Hook_Detours);
void __fastcall GameRender(oCGame* game, void* edx) {
    if (finalShutdown) {
        RenderHook(game, edx);
        return;
    }
    const bool outer = !rendering && game == ogame;
    if (outer) {
        SyncRecipeLayout();
        SuspendUnfocusedDialogue();
        rendering = true;
        drewChoice = false;
    }
    RenderHook(game, edx);
    if (outer) {
        rendering = false;
        if (!drewChoice) InvalidateChoice();
        if (finalShutdown) return;
        if (SyncPointer()) {
            if (const auto point = ui->mouse.Position()) {
                auto* viewResources = EnsureVisuals();
                if (!viewResources) return;
                const auto alpha = zrenderer->GetAlphaBlendSource();
                zrenderer->SetAlphaBlendSource(zRND_ALPHA_SOURCE_MATERIAL);
                PaintCursor(*viewResources, *point);
                zrenderer->SetAlphaBlendSource(alpha);
            }
        }
    }
}

std::optional<DialogueEscapeTarget> CurrentDialogueEscapeTarget() {
    // This is a genuine active information-manager session, not an ambient
    // subtitle, a trade/inventory/menu or a dialogue already closing.
    if (!DialogEnvironmentAvailable() || !manager || manager->Player != player
        || !manager->Npc || manager->IsDone
        || (!StandardChoiceMode() && !ActiveNpcSpeechSession())) return std::nullopt;
    if (AdanosContext() && GameOwnsDialogue()) return std::nullopt;
    const auto* view = manager->DlgChoice;
    if (view && view == manager->DlgStatus) return std::nullopt;
    const bool visibleChoices = StandardChoiceMode() && view && view->ViewParent
        && !manager->IsWaitingForClose && !manager->IsWaitingForEnd
        && (manager->IsWaitingForOpen || manager->IsWaitingForSelection || HasRows(*view));
    const auto* mob = player->GetInteractMob();
    if (manager->Npc == player) {
        if (!mob || manager->IsWaitingForEnd || manager->IsWaitingForClose
            || (!visibleChoices && !manager->IsWaitingForScript && !miningRun)) return std::nullopt;
    }

    auto* speech = ogame->array_view[oCGame::GAME_VIEW_CONVERSATION];
    auto* line = speech && speech->owner == screen ? speech->textLines.GetNextInList() : nullptr;
    // These identities only prevent an already queued mouse press from
    // escaping the *next* spoken line. They never decide what Escape does.
    std::array<const oCMsgConversation*, 2> output{};
    if (!visibleChoices && manager->Npc != player) {
        const std::array actors{player, manager->Npc};
        for (std::size_t i = 0; i < actors.size(); ++i) {
            auto* events = actors[i]->GetEM(FALSE);
            const int count = events ? events->GetNumMessages() : 0;
            for (int j = 0; j < count && j < 64; ++j) {
                auto* event = events->GetEventMessage(j);
                auto* message = event ? zDYNAMIC_CAST<oCMsgConversation>(event) : nullptr;
                if (!message || message->IsDeleted() || !message->IsInUse()) continue;
                if (message->GetSubType() != oCMsgConversation::EV_OUTPUT
                    && message->GetSubType() != oCMsgConversation::EV_OUTPUTSVM) continue;
                if (message->target && message->target != actors[1 - i]) continue;
                output[i] = message;
                break;
            }
        }
    }
    const bool speechInFlight = output[0] || output[1];
    if (manager->Npc != player && !visibleChoices
        && ((player->GetTalkingWith()!=manager->Npc && !(speechInFlight && line))
            || (!speechInFlight && !line && !manager->IsWaitingForScript))) return std::nullopt;
    // A native active output is more stable than the rebuilt subtitle line.
    return DialogueEscapeTarget{manager, ogame->GetGameWorld(), player, manager->Npc, mob,
        view, manager->Info, !speechInFlight && line ? line->GetData() : nullptr, output, choiceGeneration, manager->Mode};
}

bool CaptureRightPress(bool pressed) {
    if (!pressed) {
        engineRightPress = EngineRightPress::Up;
        return false;
    }
    // A DirectInput edge can arrive before the corresponding window event.
    if (engineRightPress != EngineRightPress::Up) return engineRightPress == EngineRightPress::Escape;
    const auto target = CurrentDialogueEscapeTarget();
    if (!target) return false;
    if (pendingDialogueEscapes.size() < 8) pendingDialogueEscapes.push_back(*target);
    engineRightPress = EngineRightPress::Escape;
    return true;
}

enum class RightEscapeRoute { Native, Escape, Suppress };

RightEscapeRoute RouteRightPress() {
    if (finalShutdown) return RightEscapeRoute::Native;
    if ((ui && ui->mouse.OwnsRightPress()) || engineRightPress == EngineRightPress::Escape)
        return RightEscapeRoute::Suppress;
    if (engineRightPress == EngineRightPress::Up) {
        if ((!ui || !ui->mouse.RightWasDeclined()) && CurrentDialogueEscapeTarget()) {
            engineRightPress = EngineRightPress::Escape;
            return RightEscapeRoute::Escape;
        }
        engineRightPress = EngineRightPress::Forwarded;
    }
    return RightEscapeRoute::Native;
}

bool TakeDialogueEscape() {
    while (!pendingDialogueEscapes.empty()) {
        const auto target = pendingDialogueEscapes.front();
        pendingDialogueEscapes.erase(pendingDialogueEscapes.begin());
        if (CurrentDialogueEscapeTarget() == target) return true;
    }
    return false;
}
int NativeDialogueEscape() {
    if (miningRun) UseNativeUI("escape-auto");
    TraceChoice("rmb-native-dispatch", manager);
    return KEY_ESCAPE;
}
unsigned short __fastcall ReadPollKey(zCInput_Win32*, void*, int, int);
auto PollGetKeyHook = Union::CreateHook(SIGNATURE_OF(&zCInput_Win32::GetKey),
    &ReadPollKey, Union::HookType::Hook_Detours);
unsigned short __fastcall ReadPollKey(zCInput_Win32* self, void* edx, int a, int b) {
    // The stock ProcessEvents at 0x7A55C0 inlines its HandleEvent loop
    // instead of calling DoEvents. Its first GetKey(1,1) is the only
    // polled event we translate; downstream key reads are unmodified.
    const bool nativeRead = awaitingPollKey && self == zinput && a == 1 && b == 1;
    if (nativeRead) awaitingPollKey = false;
    const auto key = PollGetKeyHook(self, edx, a, b);
    if (!nativeRead) return key;
    const auto code = key & 0x7fff;
    // The preview may yield after a confirmed click while that physical
    // press is still held. Never let the same click hit a newly native list.
    if (code==MOUSE_BUTTONLEFT && ui && ui->mouse.OwnsLeftPress()) return 0;
    // When the free pointer is owned by Win32, its native DirectInput device
    // is disabled. Feed the captured edge into the actual native key read,
    // not a separate choice cancellation route. Respect real keyboard keys.
    if (!code && TakeDialogueEscape()) return static_cast<unsigned short>(NativeDialogueEscape());
    if (code != MOUSE_BUTTONRIGHT) return key;
    const auto route = RouteRightPress();
    if (route == RightEscapeRoute::Suppress)
        return TakeDialogueEscape() ? static_cast<unsigned short>(NativeDialogueEscape()) : 0;
    return route == RightEscapeRoute::Escape ? static_cast<unsigned short>(NativeDialogueEscape()) : key;
}

int __cdecl DispatchInput(int);
auto InputHook = Union::CreateHook(reinterpret_cast<void*>(0x007A5590), &DispatchInput, Union::HookType::Hook_Detours);
int __cdecl DispatchInput(int key) {
    const int code = key & 0x7fff;
    if (code == MOUSE_BUTTONRIGHT) {
        const auto route = RouteRightPress();
        if (route == RightEscapeRoute::Suppress) return TRUE;
        if (route == RightEscapeRoute::Escape) {
            return InputHook(NativeDialogueEscape()); // Original native callback chain.
        }
    }
    if (!finalShutdown && code==MOUSE_BUTTONLEFT && ui && ui->mouse.OwnsLeftPress()) return TRUE;
    if (finalShutdown || YieldScriptDialogue() || StatsMenuActive()) return InputHook(key);
    auto* choice = manager ? manager->DlgChoice : nullptr;
    // Stock ProcessEvents has an inline native callback loop. Escape there
    // doesn't forfeit presentation; the DoEvents route must do the same.
    if (key == KEY_ESCAPE && miningRun) UseNativeUI("escape-auto");
    if (miningRun && (key == KEY_RETURN || key == KEY_NUMPADENTER)) UseNativeUI("manual-enter");
    if ((key == KEY_RETURN || key == KEY_NUMPADENTER) && (frame || !handoff.OwnsUI()))
        TraceChoice("native-enter", manager);
    if (code == KEY_UP || code == KEY_DOWN || code == KEY_LEFT || code == KEY_RIGHT) {
        lastPointer = ui ? ui->mouse.Position() : std::nullopt;
        keyboardHighlight = true;
    }
    if (code == MOUSE_BUTTONLEFT || code == MOUSE_WHEELUP || code == MOUSE_WHEELDOWN) {
        if ((CanKeepPointer() && ui && ui->mouse.BlocksNative()) || CurrentFrame(choice)) return TRUE;
        // A button already swallowed by the window hook still owns its matching release.
        if (ui && ui->mouse.BlocksNative()) {
            SyncPointer();
            if (ui && ui->mouse.BlocksNative()) return TRUE;
        }
        if (miningRun && key == MOUSE_BUTTONLEFT) UseNativeUI("native-manual-click");
    }
    return InputHook(key);
}

void SubmitChoice(zCViewDialogChoice& choice, int row, int confirm) {
    choice.Select(row);
    if (choice.ChoiceSelected != row) {
        UseNativeUI("selection-refused");
        return;
    }
    RememberNativeContext();
    submittedView = &choice;
    submittedGeneration = choiceGeneration;
    handoff.Begin(GetTickCount64(), miningRun ? 8000 : 1500);
    TraceChoice(miningRun ? "auto-submit" : "manual-submit", manager, row);
    SuspendChoiceInput();
    const int handled = choice.HandleEvent(confirm);
    if (miningRun && handled) miningRun->accepted = true;
    TraceChoice(miningRun ? "auto-return" : "manual-return", manager, handled);
    if (!handled && handoff.State() == ChoiceHandoff::Phase::Pending) UseNativeUI("native-rejected");

}

void ClickChoice(zCViewDialogChoice& choice, Point point) {
    if (frame->panel.miningTab.Contains(point)) {
        const auto option = CurrentMining(choice);
        if (!option || miningRun) return;
        const auto progress = ReadMiningProgress(*option->profile);
        if (!progress) return;
        frame->hidden = true;
        miningRun = MiningRun{option->profile, player->GetInteractMob(), option->instance, option->action, *progress, {}};
        SubmitChoice(choice, option->row);
        return;
    }
    const auto selected = frame->panel.Hit(point);
    if (!selected) return;
    if (frame->panel.close.Contains(point)
        && ExitIndex(frame->choices, manager->IndexBye, ExitDescriptor()) != *selected) return;
    const bool adanosPrayerClick=IsPrayerList(frame->archolosList) && AdanosContext();
    const int confirm = frame->archolosList == ArcholosList::None || adanosPrayerClick ? KEY_RETURN : MOUSE_BUTTONLEFT;
    SubmitChoice(choice, *selected, confirm);
}

void SyncPreviewHover(zCViewDialogChoice& choice, std::optional<Point> point) {
    if (!HasPreviewPanel(frame->archolosList) || !point || frame->previewPointer == point) return;
    frame->previewPointer = point;
    const auto row = frame->panel.Hit(*point);
    // Select updates the native selected row (which CraftingView reads). It
    // never confirms, creates an item, runs a callback or simulates a key.
    if (row && *row >= 0 && *row < choice.Choices && *row != choice.ChoiceSelected) choice.Select(*row);
}

bool DialogueRightHeld() {
    // DirectInput exclusive input and some wrappers need not mirror their
    // held button into Win32. Ignore an old cached device state when our
    // cursor lease has disabled the engine mouse.
    return HasFocus() && ((GetAsyncKeyState(VK_RBUTTON) & 0x8000)
        || (zinput && zinput->GetDeviceEnabled(zINPUT_MOUSE) && zinput->GetMouseButtonPressedRight()));
}

void RelayDialogueEscapes() {
    if (TakeDialogueEscape()) InputHook(NativeDialogueEscape());
}

void __cdecl PollChoice();
auto PollHook = Union::CreateHook(reinterpret_cast<void*>(0x007A55C0), &PollChoice, Union::HookType::Hook_Detours);
void __cdecl PollChoice() {
    if (finalShutdown) {
        PollHook();
        return;
    }
    const auto sync = [] {
        const bool signaled = ui && ui->mouse.TakeFocusLoss();
        if (signaled || !HasFocus()) pendingDialogueEscapes.clear();
        if (SuspendUnfocusedDialogue()) return;
        if (!HasFocus() && (frame || pointerSession || handoff.State() == ChoiceHandoff::Phase::Pending
                           || handoff.State() == ChoiceHandoff::Phase::Confirmed)) {
            UseNativeUI("focus-loss");
        } else if (signaled && (frame || pointerSession || !handoff.OwnsUI())) {
            TraceChoice("activation-not-foreground-loss", manager);
        }
        SyncPointer();
    };
    sync();
    SyncRecipeLayout();
    const bool priorRead = std::exchange(awaitingPollKey, true);
    PollHook();
    const bool bypassedStockRead = awaitingPollKey;
    awaitingPollKey = priorRead;
    if (finalShutdown) return;
    if (ui) ui->mouse.AfterNativePoll();
    sync();
    // A wrapper which bypasses stock GetKey can still use the same original
    // DoEvents callbacks. Never replay a second callback after a stock poll.
    if (bypassedStockRead) RelayDialogueEscapes();
    if (!DialogueRightHeld()) engineRightPress = EngineRightPress::Up;

    if (!ui || !ui->mouse.IsActive()) return;
    const auto actions = ui->mouse.Take();
    auto* choice = manager ? manager->DlgChoice : nullptr;
    if (actions.click && ArcholosMiningActive()) {
        UseNativeUI("auto-manual-click");
        return;
    }
    if (!CurrentFrame(choice)) return;
    if (!actions.click && !actions.wheelAt) SyncPreviewHover(*choice, ui->mouse.Position());
    // Resolve the click against the last painted frame, before applying wheel movement.
    if (actions.click) {
        ClickChoice(*choice, *actions.click);
        return;
    }
    if (actions.wheelAt && frame->panel.frame.Contains(*actions.wheelAt))
        frame->scrollDelta = std::clamp(frame->scrollDelta - 3 * actions.wheel, -96, 96);

}

void ResetSession() {
    adanosGuard.reset();
    ReleaseRecipeLayout(false);
    recipeProof.reset();
    pendingDialogueEscapes.clear();
    // A held physical press must stay consumed until release even on load.
    if (engineRightPress == EngineRightPress::Up && DialogueRightHeld())
        engineRightPress = EngineRightPress::Forwarded;
    speechBounds.reset();
    miningRun.reset();
    bindings.clear();
    boundView = nullptr;
    collector = nullptr;
    pendingInfo = nullptr;
    robeCandidates.clear();
    ResetHandoff();
    ReleaseView();
}

struct LoadScope {
    LoadScope() {
        ++loadDepth;
        ResetSession();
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

void BeginFinalShutdown() {
    if (std::exchange(finalShutdown, true)) return;
    std::unique_ptr<UiResources> resources(std::exchange(ui, nullptr));
    ResetSession();
    manager = nullptr;
    suppressedChoice = nullptr;
    // Leave before the original Quit tears down input, texture caches and class registries.
    if (resources) resources->mouse.Leave();
}

void __fastcall ManagerDone(CGameManager*, void*);
auto ManagerDoneHook = Union::CreateHook(SIGNATURE_OF(&CGameManager::Done),
    &ManagerDone, Union::HookType::Hook_Detours);
void __fastcall ManagerDone(CGameManager* game, void* edx) {
    BeginFinalShutdown();
    ManagerDoneHook(game, edx);
}

} // namespace
} // namespace GOTHIC_NAMESPACE
