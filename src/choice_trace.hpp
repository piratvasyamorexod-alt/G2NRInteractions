#pragma once

// Included inside the plug-in namespace. Writes beside Gothic2.exe only when enabled.
void WriteChoiceTrace(const char* line, int size) {
    struct Trace {
        std::wstring path;
        int remaining = 128;

        Trace() {
            wchar_t executable[MAX_PATH]{};
            const DWORD size = GetModuleFileNameW(nullptr, executable, MAX_PATH);
            if (!size || size >= MAX_PATH) return;
            std::wstring directory(executable, size);
            const auto slash = directory.find_last_of(L"\\/");
            if (slash == std::wstring::npos) return;
            directory.resize(slash + 1);
            const auto flag = directory + L"G2NRInteractions.trace";
            const DWORD attrs = GetFileAttributesW(flag.c_str());
            if (attrs == INVALID_FILE_ATTRIBUTES || (attrs & FILE_ATTRIBUTE_DIRECTORY)) return;
            path = directory + L"G2NRInteractions.trace.log";
        }
    };
    static Trace trace;
    if (size <= 0 || trace.path.empty() || trace.remaining <= 0) return;
    --trace.remaining;
    const auto file = CreateFileW(trace.path.c_str(), FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE,
                                  nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) return;
    DWORD written = 0;
    WriteFile(file, line, static_cast<DWORD>(size), &written, nullptr);
    CloseHandle(file);
}

void TraceChoice(const char* event, const Manager* state, int detail = -1) {
    char line[256];
    const int size = std::snprintf(line, sizeof(line),
        "0.1.34 %s detail=%d mode=%d selection=%d open=%d script=%d end=%d close=%d done=%d\r\n",
        event, detail, state ? static_cast<int>(state->Mode) : -1,
        state ? state->IsWaitingForSelection : 0, state ? state->IsWaitingForOpen : 0,
        state ? state->IsWaitingForScript : 0, state ? state->IsWaitingForEnd : 0,
        state ? state->IsWaitingForClose : 0, state ? state->IsDone : 0);
    if (size > 0 && size < static_cast<int>(sizeof(line))) WriteChoiceTrace(line, size);
}

void TraceRecipe(const char* reason, const Manager* state, int production, int category, int dialogMode,
                 int captures, int rows, int selected, int last, int open, int cardMode, int item,
                 unsigned long generation) {
    char line[320];
    const int size = std::snprintf(line, sizeof(line),
        "0.1.34 recipe=%s generation=%lu production=%d category=%d script-mode=%d manager-mode=%d "
        "captures=%d rows=%d selected=%d last=%d card-open=%d card-mode=%d item-id=%d width=%d height=%d\r\n",
        reason, generation, production, category, dialogMode, state ? static_cast<int>(state->Mode) : -1,
        captures, rows, selected, last, open, cardMode, item, screen ? screen->psizex : 0, screen ? screen->psizey : 0);
    if (size > 0 && size < static_cast<int>(sizeof(line))) WriteChoiceTrace(line, size);
}

void TraceRecipeFingerprint(const char* function, const char* reason, int offset,
                            std::uint32_t raw, std::uint32_t canonical, unsigned candidates,
                            unsigned long generation) {
    char line[256];
    const int size = std::snprintf(line, sizeof(line),
        "0.1.34 recipe-fingerprint=%s reason=%s generation=%lu offset=%d raw=%08lx canonical=%08lx candidates=%u\r\n",
        function, reason, generation, offset, static_cast<unsigned long>(raw),
        static_cast<unsigned long>(canonical), candidates);
    if (size > 0 && size < static_cast<int>(sizeof(line))) WriteChoiceTrace(line, size);
}
