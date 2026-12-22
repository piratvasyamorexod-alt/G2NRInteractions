#pragma once

// This adapter is included inside the G2A plug-in namespace.
class ChoiceMouse {
    InventoryMouse::MouseEvents events;
    InventoryMouse::InventoryPointer cursor;
    HWND window = nullptr, subclass = nullptr;
    RECT client{};
    zCInput* owner = nullptr;
    bool active = false, listening = false, restoreDevice = false;
    bool held = false;
    static inline ChoiceMouse* current = nullptr;
    bool ownPress = false, releaseSeen = false, polledPress = false;
    bool rightHeld = false, ownRightPress = false;
    bool rightPress = false, declinedRight = false;
    bool (*captureRight)() = nullptr;

    static void SetAcquireMouse() { reinterpret_cast<int(__cdecl*)()>(0x004D3D30)(); }

    static bool Filter(UINT message, POINT at) {
        auto* self = current;
        if (!self) return false;
        switch (message) {
        case WM_ACTIVATEAPP:
            self->rightPress = false;
            return false;
        case WM_LBUTTONDOWN:
        case WM_LBUTTONDBLCLK:
            if (!self->active && !self->ownPress) return false;
            self->ownPress = true;
            self->releaseSeen = false;
            self->polledPress = false;
            return true;
        case WM_LBUTTONUP:
            if (!self->active && !self->ownPress) return false;
            if (self->ownPress) self->releaseSeen = true;
            return true;
        case WM_RBUTTONDOWN:
        case WM_RBUTTONDBLCLK:
            // A second source can report the same physical down. Don't turn an
            // unowned press into a new skip if the dialogue advances in between.
            if (self->rightHeld) return self->ownRightPress;
            self->ownRightPress = false;
            if (!self->active) return false;
            self->rightHeld = true;
            if (!self->captureRight || !InventoryMouse::HasFocus(self->window)
                || !InventoryMouse::ClientBounds(self->window, self->client)
                || !PtInRect(&self->client, at) || !self->captureRight()) {
                self->declinedRight = true;
                return false;
            }
            self->declinedRight = false;
            self->ownRightPress = self->rightPress = true;
            return true;
        case WM_RBUTTONUP:
            self->rightHeld = false;
            return self->ownRightPress;
        case WM_MOUSEWHEEL:
            return self->active;
        default:
            return false;
        }
    }

    static LRESULT CALLBACK WindowInput(HWND window, UINT message, WPARAM wp, LPARAM lp,
                                        UINT_PTR id, DWORD_PTR data) {
        auto& self = *reinterpret_cast<ChoiceMouse*>(data);
        if (message == WM_NCDESTROY) {
            RemoveWindowSubclass(window, WindowInput, id);
            self.subclass = nullptr;
        } else if (message == WM_ACTIVATEAPP) {
            if (!wp) {
                self.events.Discard();
                self.rightPress = false;
            }
        } else if (InventoryMouse::HasFocus(window)) {
            POINT at{};
            if (InventoryMouse::RightButtonMessage(message)) {
                at = {static_cast<short>(LOWORD(lp)), static_cast<short>(HIWORD(lp))};
                if (!ClientToScreen(window, &at)) at = {-1, -1};
            }
            if (Filter(message, at) || (self.active && message == WM_MOUSEMOVE)) return 0;
        }
        return DefSubclassProc(window, message, wp, lp);
    }

    void StopWatching() {
        events.Stop();
        if (subclass) RemoveWindowSubclass(std::exchange(subclass, nullptr), WindowInput, 0);
        if (current == this) current = nullptr;
        window = nullptr;
        ownRightPress = rightHeld = false;
        rightPress = declinedRight = false;
    }

    void RestoreDevice() {
        if (std::exchange(restoreDevice, false) && owner && owner == zinput
            && !owner->GetDeviceEnabled(zINPUT_MOUSE)) {
            // The engine acquires an enabled device in its normal input poll.
            owner->SetDeviceEnabled(zINPUT_MOUSE, TRUE);
        }
    }

    std::optional<Point> ScreenPoint(std::optional<POINT> p) const {
        if (!p || !screen || !PtInRect(&client, *p)) return std::nullopt;
        return Point{MulDiv(p->x - client.left, screen->psizex, client.right - client.left),
                     MulDiv(p->y - client.top, screen->psizey, client.bottom - client.top)};
    }

public:
    ~ChoiceMouse() { StopWatching(); }

    bool Prepare(bool (*canCaptureRight)() = nullptr) {
        captureRight = canCaptureRight;
        const HWND root = InventoryMouse::WindowRoot(hWndApp);
        if (!zinput || !InventoryMouse::HasFocus(root)) return false;
        if (!InventoryMouse::ClientBounds(root, client)) return false;
        if (active && (window != root || owner != zinput)) Leave();
        if (!active) {
            if (window && root != window) StopWatching();
            window = root;
            current = this;
            events.Filter(Filter);
            listening = events.Restart(window);
            if (!subclass && GetWindowThreadProcessId(window, nullptr) == GetCurrentThreadId()
                && SetWindowSubclass(window, WindowInput, 0, reinterpret_cast<DWORD_PTR>(this))) {
                subclass = window;
            }
            if (!subclass && !listening) {
                StopWatching();
                return false;
            }
            owner = zinput;
            // The stock device is exclusive. Release it once so the Win32
            // pointer stays free through choices, speech and nested lists.
            restoreDevice = owner->GetDeviceEnabled(zINPUT_MOUSE) != 0;
            if (restoreDevice) {
                owner->SetDeviceEnabled(zINPUT_MOUSE, FALSE);
                if (!G2NRMouse::ReleaseGothicMouse()) SetAcquireMouse();
            }
            cursor.Enter(window, client);
            events.Discard();
            held = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
            if (!ownRightPress) rightHeld = (GetAsyncKeyState(VK_RBUTTON) & 0x8000) != 0;
            active = true;
        }
        return zinput == owner;
    }

    void DiscardChoices() {
        events.Discard();
        held = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
    }

    void Leave() {
        if (std::exchange(active, false)) {
            cursor.Leave();
            RestoreDevice();
            owner = nullptr;
            events.Discard();
            rightPress = false;
        }
        if (!ownPress && !ownRightPress) StopWatching();
    }

    bool IsActive() const { return active; }

    bool TakeFocusLoss() {
        const bool lost = events.TakeFocusLoss();
        if (lost && !InventoryMouse::HasFocus(window)) rightPress = false;
        return lost;
    }

    bool OwnsRightPress() const { return ownRightPress && InventoryMouse::HasFocus(window); }

    bool RightWasDeclined() const { return declinedRight || (rightHeld && !ownRightPress); }

    bool TakeRightPress() {
        const bool pressed = std::exchange(rightPress, false);
        return active && pressed;
    }

    bool BlocksNative() const {
        return InventoryMouse::HasFocus(window) && (active || ownPress);
    }

    void AfterNativePoll() {
        // A swallowed low-level press need not reach Win32's asynchronous state.
        // Keep ownership until we see its actual release on the event path.
        if (ownPress && (releaseSeen || !InventoryMouse::HasFocus(window)
            || (polledPress && !(GetAsyncKeyState(VK_LBUTTON) & 0x8000)))) {
            ownPress = releaseSeen = polledPress = false;
        }
        if (ownRightPress && (!rightHeld || !InventoryMouse::HasFocus(window))) ownRightPress = false;
        declinedRight = false;
        if (window && !active && !ownPress && !ownRightPress) StopWatching();
    }

    std::optional<Point> Position() const {
        POINT p{};
        if (!active || !InventoryMouse::HasFocus(window) || !GetCursorPos(&p)) return std::nullopt;
        return ScreenPoint(p);
    }

    struct Actions {
        std::optional<Point> click, wheelAt;
        int wheel = 0;
    };

    Actions Take() {
        const auto input = events.Take();
        const bool down = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
        const bool edge = down && !held;
        held = down;
        if (listening)
            return {ScreenPoint(input.leftClick), ScreenPoint(input.wheelPosition), input.wheel};
        if (edge && !ownPress) ownPress = polledPress = true;
        return {edge ? Position() : std::nullopt, std::nullopt, 0};
    }
};
