#pragma once

// Included inside the plug-in namespace. Writes beside Gothic2.exe only when enabled.
void TraceChoice(const char* event, const Manager* state, int detail = -1) {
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
    if (trace.path.empty() || trace.remaining <= 0) return;
    --trace.remaining;
    const auto file = CreateFileW(trace.path.c_str(), FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE,
                                  nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) return;
    char line[256];
    const int size = std::snprintf(line, sizeof(line),
        "0.1.6 %s detail=%d mode=%d selection=%d open=%d script=%d end=%d close=%d done=%d\r\n",
        event, detail, state ? static_cast<int>(state->Mode) : -1,
        state ? state->IsWaitingForSelection : 0, state ? state->IsWaitingForOpen : 0,
        state ? state->IsWaitingForScript : 0, state ? state->IsWaitingForEnd : 0,
        state ? state->IsWaitingForClose : 0, state ? state->IsDone : 0);
    if (size > 0 && size < static_cast<int>(sizeof(line))) {
        DWORD written = 0;
        WriteFile(file, line, static_cast<DWORD>(size), &written, nullptr);
    }
    CloseHandle(file);
}
