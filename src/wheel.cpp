#include "wheel.h"

#include "dragdrop.h"
#include "ui.h"

namespace rd {

namespace {

constexpr double kPi = 3.14159265358979323846;

// Geometry, in DIPs.
constexpr double kCentre = 48;                      // the centre disc: what is dragged, and Cancel
constexpr double kRing0In = 54, kRing0Out = 150;    // up to 8 options
constexpr double kRing1In = 156, kRing1Out = 230;   // the rest
constexpr double kGrow = 6;                         // a hovered segment reaches out this far
constexpr double kMargin = 30;                      // room around the disc for the shadow and the hover
constexpr double kTabH = 24, kTabGap = 10;        // the Convert · Tools tabs above the disc
constexpr double kTabRoom = kTabH + kTabGap + 4;
constexpr double kTabAt[kWheels] = { -0.42, 0.42 };  // Convert, Tools: their places either side of the top (radians from the top)
constexpr int kTabHit = -10;                        // HitTest: kTabHit - i is tab i
constexpr int kCloseHit = -9;                       // HitTest: the close cross after the tabs
constexpr int kChooseHit = -8;                      // HitTest: the waiting wheel's Choose files… button
constexpr int kPerRing = 8;
constexpr size_t kMagicLimit = 200;                 // beyond this many items, judge by extension (no file reads)

D2D1_POINT_2F Polar(double cx, double cy, double r, double a)
{
    return D2D1::Point2F(float(cx + r * std::sin(a)), float(cy - r * std::cos(a)));   // clockwise from the top
}

Com<ID2D1PathGeometry> Sector(double cx, double cy, double rIn, double rOut, double a0, double a1)
{
    Com<ID2D1PathGeometry> geo;
    Com<ID2D1GeometrySink> sink;
    if (FAILED(D2D()->CreatePathGeometry(geo.Put())) || FAILED(geo->Open(sink.Put()))) return {};
    D2D1_ARC_SIZE big = (a1 - a0) > kPi ? D2D1_ARC_SIZE_LARGE : D2D1_ARC_SIZE_SMALL;
    sink->BeginFigure(Polar(cx, cy, rOut, a0), D2D1_FIGURE_BEGIN_FILLED);
    sink->AddArc(D2D1::ArcSegment(Polar(cx, cy, rOut, a1), D2D1::SizeF(float(rOut), float(rOut)), 0, D2D1_SWEEP_DIRECTION_CLOCKWISE, big));
    sink->AddLine(Polar(cx, cy, rIn, a1));
    sink->AddArc(D2D1::ArcSegment(Polar(cx, cy, rIn, a0), D2D1::SizeF(float(rIn), float(rIn)), 0, D2D1_SWEEP_DIRECTION_COUNTER_CLOCKWISE, big));
    sink->EndFigure(D2D1_FIGURE_END_CLOSED);
    sink->Close();
    return geo;
}

}  // namespace

// ---------------------------------------------------------------- drop target

class WheelDropTarget : public DropTarget {
public:
    Wheel* wheel = nullptr;
    STDMETHODIMP DragEnter(IDataObject* data, DWORD, POINTL pt, DWORD* effect) override
    {
        hasFiles_ = HasFiles(data);
        if (hasFiles_ && wheel) wheel->OnDragEnter(data);
        *effect = hasFiles_ && wheel ? wheel->OnDragOver(pt, *effect) : DROPEFFECT_NONE;
        return S_OK;
    }
    STDMETHODIMP DragOver(DWORD, POINTL pt, DWORD* effect) override
    {
        *effect = hasFiles_ && wheel ? wheel->OnDragOver(pt, *effect) : DROPEFFECT_NONE;
        return S_OK;
    }
    STDMETHODIMP DragLeave() override
    {
        if (wheel) wheel->OnDragLeave();
        return S_OK;
    }
    STDMETHODIMP Drop(IDataObject* data, DWORD, POINTL pt, DWORD* effect) override
    {
        *effect = hasFiles_ && wheel ? wheel->OnDrop(data, pt, *effect) : DROPEFFECT_NONE;
        return S_OK;
    }
private:
    bool hasFiles_ = false;
};

/// The catcher's: over it nothing can be dropped (the pointer says so), and a drop there is a slip of the
/// hand, so the wheel stays open for a click. Leaving it for the wheel is nothing to act on.
class CatcherDropTarget : public DropTarget {
public:
    Wheel* wheel = nullptr;
    STDMETHODIMP DragEnter(IDataObject*, DWORD, POINTL pt, DWORD* effect) override { return DragOver(0, pt, effect); }
    STDMETHODIMP DragOver(DWORD, POINTL pt, DWORD* effect) override
    {
        if (wheel) wheel->OnDragOver(pt, *effect);   // the wheel loses its highlight
        *effect = DROPEFFECT_NONE;
        return S_OK;
    }
    STDMETHODIMP DragLeave() override { return S_OK; }
    STDMETHODIMP Drop(IDataObject* data, DWORD, POINTL pt, DWORD* effect) override
    {
        if (wheel) wheel->OnDrop(data, pt, *effect);
        *effect = DROPEFFECT_NONE;
        return S_OK;
    }
};

// ---------------------------------------------------------------- window

Wheel::Wheel(const Settings& settings) : settings_(settings) {}

Wheel::~Wheel()
{
    if (hwnd_) {
        RevokeDragDrop(hwnd_);
        DestroyWindow(hwnd_);
    }
    if (target_) { target_->wheel = nullptr; target_->Release(); }
    if (catcher_) {
        RevokeDragDrop(catcher_);
        DestroyWindow(catcher_);
    }
    if (catcherTarget_) { catcherTarget_->wheel = nullptr; catcherTarget_->Release(); }
}

bool Wheel::Create(HINSTANCE inst)
{
    WNDCLASSW wc{};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = inst;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = L"RodaWheel";
    RegisterClassW(&wc);
    hwnd_ = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, wc.lpszClassName, L"Roda",
                            WS_POPUP, -10000, -10000, 1, 1, nullptr, nullptr, inst, this);
    if (!hwnd_) return false;
    target_ = new WheelDropTarget();
    target_->wheel = this;
    HRESULT hr = RegisterDragDrop(hwnd_, target_);
    if (FAILED(hr)) Log(L"wheel: could not accept drops (0x%08lx)", hr);
    // The catcher: all but invisible (alpha 1 of 255 still takes the drop; 0 would let it through).
    WNDCLASSW cc{};
    cc.lpfnWndProc = DefWindowProcW;
    cc.hInstance = inst;
    cc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    cc.hbrBackground = static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));
    cc.lpszClassName = L"RodaCatcher";
    RegisterClassW(&cc);
    catcher_ = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, cc.lpszClassName, L"", WS_POPUP,
                               0, 0, 1, 1, nullptr, nullptr, inst, nullptr);
    if (catcher_) {
        SetLayeredWindowAttributes(catcher_, 0, 1, LWA_ALPHA);
        catcherTarget_ = new CatcherDropTarget();
        catcherTarget_->wheel = this;
        if (FAILED(RegisterDragDrop(catcher_, catcherTarget_))) Log(L"wheel: the catcher could not take drops");
    }
    // Load the font now: the first wheel would otherwise wait ~15 ms for DirectWrite.
    for (float size : { 10.5f, 11.0f, 11.5f, 12.0f, 12.5f, 14.0f })
        for (auto wt : { DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_WEIGHT_SEMI_BOLD }) {
            Com<IDWriteTextLayout> layout;
            if (auto* fmt = TextFormat(size, wt)) DWrite()->CreateTextLayout(L"WEBP 0", 6, fmt, 100, 20, layout.Put());
        }
    return SUCCEEDED(hr);
}

LRESULT CALLBACK Wheel::WndProc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    if (m == WM_NCCREATE) SetWindowLongPtrW(h, GWLP_USERDATA, LONG_PTR(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams));
    auto* self = reinterpret_cast<Wheel*>(GetWindowLongPtrW(h, GWLP_USERDATA));
    if (self && self->hwnd_ == h) return self->Handle(m, w, l);
    return DefWindowProcW(h, m, w, l);
}

LRESULT Wheel::Handle(UINT m, WPARAM w, LPARAM l)
{
    switch (m) {
        case WM_MOUSEACTIVATE: return keyboard_ ? MA_ACTIVATE : MA_NOACTIVATE;
        case WM_LBUTTONDOWN:
            // A waiting wheel moves where it's dragged (by anything but its centre, which closes it).
            if (waiting_ && open() && HitTest(CursorPos()) != -1 && HitTest(CursorPos()) != kCloseHit && HitTest(CursorPos()) != kChooseHit) {
                ReleaseCapture();
                moving_ = true;
                SendMessageW(hwnd_, WM_NCLBUTTONDOWN, HTCAPTION, 0);   // Windows moves it until the button goes up
                moving_ = false;
                GetWindowRect(hwnd_, &frame_);
                centre_ = { (frame_.left + frame_.right) / 2, (frame_.top + frame_.bottom) / 2 };
                Fit();   // let go on another screen: its scale, and whole on it
                Draw();
                return 0;
            }
            break;
        case WM_SETCURSOR:
            if (waiting_ && open()) {
                int h = HitTest(CursorPos());
                SetCursor(LoadCursorW(nullptr, h == -1 || h == kCloseHit || h == kChooseHit ? IDC_HAND : IDC_SIZEALL));
                return TRUE;
            }
            break;
        // Dragged onto a screen with another zoom: the window takes the size the wheel needs there, at
        // once, so it isn't cut off while it's carried. (Otherwise it sizes itself for the screen it opens on.)
        case WM_GETDPISCALEDSIZE:
            if (!moving_) return FALSE;
            reinterpret_cast<SIZE*>(l)->cx = reinterpret_cast<SIZE*>(l)->cy = int(std::lround(sizeDip_ * LOWORD(w) / 96.0));
            return TRUE;
        case WM_DPICHANGED:
            if (moving_ && shown_) {
                frame_ = *reinterpret_cast<RECT*>(l);
                centre_ = { (frame_.left + frame_.right) / 2, (frame_.top + frame_.bottom) / 2 };
                scale_ = LOWORD(w) / 96.0;
                surf_.SetScale(scale_);
                surf_.Resize(frame_.right - frame_.left, frame_.bottom - frame_.top);
                Draw();   // the new size and position go with the picture
            }
            return 0;
        case WM_MOUSEMOVE: {
            // Windows sends a move when the wheel appears under the still pointer; that must not steal the
            // keyboard's highlight.
            POINT p = CursorPos();
            if (keyboard_ && open() && (p.x != lastMouse_.x || p.y != lastMouse_.y)) { lastMouse_ = p; SetHot(HitTest(p)); }
            else if (waiting_ && open()) { int h = HitTest(p); SetHot(h == kCloseHit || h == kChooseHit ? h : -2); }   // only the cross and Choose files… light up
            return 0;
        }
        case WM_LBUTTONUP:
            if ((waiting_ || keyboard_) && open() && HitTest(CursorPos()) == kCloseHit) { Log(L"wheel: closed (the cross)"); Hide(); return 0; }
            if (waiting_ && open() && HitTest(CursorPos()) == -1) { Log(L"wheel: closed while waiting for files"); Hide(); return 0; }
            if (waiting_ && open() && HitTest(CursorPos()) == kChooseHit) { ChooseFiles(); return 0; }
            if (keyboard_ && open()) {
                int h = HitTest(CursorPos());
                if (h <= kTabHit) { Switch(static_cast<WheelKind>(kTabHit - h)); if (!segs_.empty()) SetHot(0); }
                else if (h >= 0) Choose(h);
                else if (h == -1) { Log(L"wheel: cancelled"); Hide(); }
            }
            return 0;
        case WM_KEYDOWN: {
            if (waiting_ && open()) {
                if (w == VK_ESCAPE) { Log(L"wheel: Esc, stopped waiting for files"); Hide(); }
                else if (w == VK_RETURN) ChooseFiles();
                return 0;
            }
            if (!keyboard_ || !open()) return 0;
            int n = int(segs_.size());
            if (w == VK_ESCAPE) { Log(L"wheel: Esc, cancelled"); Hide(); }
            else if (w == VK_RETURN) { if (hot_ >= 0) Choose(hot_); }
            else if (w == VK_RIGHT || w == VK_DOWN) SetHot(hot_ < 0 ? 0 : (hot_ + 1) % n);
            else if (w == VK_LEFT || w == VK_UP) SetHot(hot_ < 0 ? n - 1 : (hot_ + n - 1) % n);
            else if (w == VK_TAB) {
                Next((GetKeyState(VK_SHIFT) & 0x8000) != 0);
                if (!segs_.empty()) SetHot(0);
            }
            return 0;
        }
        case WM_ACTIVATE:
            if (keyboard_ && !caught_ && LOWORD(w) == WA_INACTIVE && open()) { Log(L"wheel: closed (another window took the focus)"); Hide(); }
            return 0;
    }
    return DefWindowProcW(hwnd_, m, w, l);
}

bool Wheel::Mixed() const
{
    if (kinds_.empty()) return true;
    for (Kind k : kinds_) if (k == Kind::Folder || k == Kind::Unknown || k != kinds_[0]) return true;
    return false;
}

wstring Wheel::CentreText() const
{
    if (waiting_) return L"Drop files";   // "here" below it; the centre says Cancel under the pointer
    if (incoming_) return L"Let go";      // "for new choices" below it
    size_t n = paths_.size();
    if (n == 1 && !kinds_.empty() && kinds_[0] == Kind::Folder) return L"1 folder";
    if (Mixed()) return std::to_wstring(n) + (n == 1 ? L" item" : L" items");
    return std::to_wstring(n) + L" " + KindLabel(kinds_[0]) + (n == 1 ? L" file" : L" files");
}

bool Wheel::Build()
{
    auto opts = OptionsFor(kind_, kinds_, settings_);
    if (opts.empty()) return false;
    segs_.clear();
    // One ring, always in the same places: past 8 choices, the 8th is More…, a list of the rest after the drop.
    more_.clear();
    if (int(opts.size()) > kPerRing) {
        more_.assign(opts.begin() + (kPerRing - 1), opts.end());
        opts.resize(kPerRing - 1);
        opts.push_back({ nullptr, L"More…", L"", Icon::None });
    }
    int n = int(opts.size());
    int inner = std::min(n, kPerRing), outer = n - inner;
    for (int i = 0; i < n; i++) {
        Segment s;
        s.opt = opts[size_t(i)];
        s.ring = i < inner ? 0 : 1;
        int count = s.ring == 0 ? inner : outer, idx = s.ring == 0 ? i : i - inner;
        double step = 2 * kPi / count;
        s.a0 = idx * step - step / 2;
        s.a1 = s.a0 + (count == 1 ? step - 1e-3 : step);
        s.hover = std::make_unique<Anim>();
        segs_.push_back(std::move(s));
    }
    hot_ = -2;
    return true;
}

bool Wheel::BuildFirst(WheelKind want)
{
    // Whichever way the wheel opens (a drag, the hotkey, a drop on the waiting wheel), it starts the same way.
    for (WheelKind k : { want, WheelKind::Tools, WheelKind::Convert }) {
        kind_ = k;
        if (Build()) return true;
    }
    return false;
}

void Wheel::Show(WheelKind kind, const std::vector<wstring>& paths, double keySeenAt)
{
    if (!hwnd_) return;
    keyboard_ = false;
    waiting_ = caught_ = false;
    paths_ = paths;
    kinds_.clear();
    // Magic bytes for the first items (so a mislabelled file still gets the right wheel), the name for the rest.
    for (size_t i = 0; i < paths_.size(); i++) kinds_.push_back(i < kMagicLimit ? KindOfPath(paths_[i]) : KindFromExtension(paths_[i]));
    for (int i = 0; i < kWheels; i++) avail_[i] = !OptionsFor(static_cast<WheelKind>(i), kinds_, settings_).empty();
    if (!BuildFirst(kind)) return;
    if (kind_ != kind) Log(L"wheel: %s has nothing for %s, so %s opens", WheelName(kind), CentreText().c_str(), WheelName(kind_));
    if (keySeenAt >= 0) ShowCatcher(true);   // opened mid-drag: below the wheel, over everything else
    Open(keySeenAt);
}

void Wheel::ShowCatcher(bool on)
{
    if (!catcher_) return;
    if (!on) { ShowWindow(catcher_, SW_HIDE); return; }
    int x = GetSystemMetrics(SM_XVIRTUALSCREEN), y = GetSystemMetrics(SM_YVIRTUALSCREEN);
    SetWindowPos(catcher_, HWND_TOPMOST, x, y, GetSystemMetrics(SM_CXVIRTUALSCREEN), GetSystemMetrics(SM_CYVIRTUALSCREEN), SWP_NOACTIVATE | SWP_SHOWWINDOW);
}

void Wheel::ShowFor(const std::vector<wstring>& paths, POINT at)
{
    ShowWaiting(&at);
    if (!Fill(paths)) { Log(L"wheel: nothing to do with what was dropped"); Hide(); }
}

void Wheel::ShowWaiting(const POINT* at)
{
    if (!hwnd_) return;
    keyboard_ = false;
    paths_.clear();
    kinds_.clear();
    segs_.clear();
    more_.clear();
    for (auto& a : avail_) a = false;
    kind_ = WheelKind::Tools;
    waiting_ = true;
    caught_ = false;
    invite_.Set(0);
    if (at) centre_ = *at;
    Open(-1, at != nullptr);
    // The keys too: Esc closes it, Enter chooses files. Explorer stays usable; the wheel stays when it's clicked.
    SetWindowLongPtrW(hwnd_, GWL_EXSTYLE, GetWindowLongPtrW(hwnd_, GWL_EXSTYLE) & ~WS_EX_NOACTIVATE);
    SetForegroundWindow(hwnd_);
    SetFocus(hwnd_);
}

void Wheel::OnDragEnter(IDataObject* data)
{
    if (!open()) return;
    incoming_ = false;
    if (!waiting_) {
        // A wheel holding files (dropped earlier, or from the keyboard) and other files come: its choices were
        // made for its own files, so none lights up. The whole wheel takes the drop, and their choices follow.
        std::vector<wstring> paths;
        if (!keyboard_) return;   // opened by this very drag
        bool other = HasVirtualFiles(data) && !HasFilesOnDisk(data) ? true : ReadDroppedPaths(data, paths) && paths != paths_;
        if (!other) return;
        incoming_ = true;
        SetHot(-2);
    }
    // Files over the waiting wheel: it dims, swells a little and says where to let go (as a web page's
    // drop zone does).
    if (ReducedMotion()) invite_.Set(1); else invite_.Spring(1, 0.22, 0.8);
    if (!ReducedMotion()) open_.Spring(1.06, 0.25, 0.6);
    dirty_ = true;
    RequestFrame();
}

bool Wheel::Fill(const std::vector<wstring>& paths)
{
    // The dropped files' choices, Tools first (as Space opens), around the same centre; then it waits for a click.
    if (paths.empty()) return false;
    std::vector<Kind> kinds;
    for (size_t i = 0; i < paths.size(); i++) kinds.push_back(i < kMagicLimit ? KindOfPath(paths[i]) : KindFromExtension(paths[i]));
    bool avail[kWheels], any = false;
    for (int i = 0; i < kWheels; i++) { avail[i] = !OptionsFor(static_cast<WheelKind>(i), kinds, settings_).empty(); any = any || avail[i]; }
    if (!any) return false;
    paths_ = paths;
    kinds_ = std::move(kinds);
    for (int i = 0; i < kWheels; i++) avail_[i] = avail[i];
    BuildFirst(WheelKind::Tools);
    waiting_ = false;
    incoming_ = false;
    caught_ = true;
    invite_.Set(0);
    Open(-1, true);   // it pops open again, now with choices
    StayForClicks();
    Log(L"wheel: %d file(s) dropped on the waiting wheel; it waits for a click", int(paths_.size()));
    return true;
}

void Wheel::StayForClicks()
{
    if (!shown_ || closing_ || keyboard_ || waiting_) return;   // still waiting: nothing to click yet, it stays as it is
    // The drag is over, so the catcher can go; the wheel takes clicks now and holds its files until it's closed.
    ShowCatcher(false);
    keyboard_ = true;
    caught_ = true;
    lastMouse_ = CursorPos();
    SetWindowLongPtrW(hwnd_, GWL_EXSTYLE, GetWindowLongPtrW(hwnd_, GWL_EXSTYLE) & ~WS_EX_NOACTIVATE);
    SetForegroundWindow(hwnd_);   // for the keys; Windows may say no after another app's drag, and clicks work anyway
    SetFocus(hwnd_);
    Log(L"wheel: let go off the options; it stays open with its files until a choice, the cross, the centre or Esc");
}

void Wheel::ClickedAt(POINT p)
{
    // Files dropped on the wheel stay with it until a choice, the cross, the centre or Esc: other work in between doesn't lose them.
    if (keyboard_ && !caught_ && open() && !PtInRect(&frame_, p)) { Log(L"wheel: closed (clicked elsewhere)"); Hide(); }
}

void Wheel::ShowForKeyboard(const std::vector<wstring>& paths)
{
    Show(WheelKind::Tools, paths, -1);
    if (!shown_) return;
    keyboard_ = true;
    lastMouse_ = CursorPos();
    // This wheel takes the focus, so the arrows and Enter reach it. The hotkey press lets Roda come to the front.
    SetWindowLongPtrW(hwnd_, GWL_EXSTYLE, GetWindowLongPtrW(hwnd_, GWL_EXSTYLE) & ~WS_EX_NOACTIVATE);
    SetForegroundWindow(hwnd_);
    SetFocus(hwnd_);
    SetHot(0);
}

void Wheel::Open(double keySeenAt, bool keepCentre)
{
    token_++;
    opens_++;
    shown_ = true; closing_ = false; dropped_ = false; chosen_ = -1;
    keySeenAt_ = keySeenAt;

    if (!keepCentre) centre_ = CursorPos();
    Fit();

    if (ReducedMotion()) { open_.Set(1); fade_.Set(1); }
    else {
        open_.Set(0.85); open_.Spring(1, 0.22, 0.78);
        fade_.Set(0.35); fade_.Ease(1, 0.15, Curve::EaseOut);
    }
    pulse_.Set(0);
    Draw();   // the first frame now, not on the next pass of the loop
    ShowWindow(hwnd_, SW_SHOWNOACTIVATE);
    Log(L"wheel: %s opened for %s at %.0f%% scale (%d options)", WheelName(kind_), CentreText().c_str(), scale_ * 100, int(segs_.size()));
}

void Wheel::Fit()
{
    scale_ = ScaleAt(centre_);
    surf_.SetScale(scale_);
    bool twoRings = segs_.size() > size_t(kPerRing);
    double outer = twoRings ? kRing1Out : kRing0Out;
    sizeDip_ = 2 * (outer + kGrow + kMargin + kTabRoom);
    int px = int(std::lround(sizeDip_ * scale_));

    // The disc stays whole on the screen under the pointer; only the shadow may spill over.
    Mon mon = MonitorOf(centre_);
    int disc = int(std::lround((outer + kGrow) * scale_));
    POINT c = centre_;
    int top = disc + int(std::lround(kTabRoom * scale_));   // the tabs stay on the screen too
    int side = top;   // the tabs either side of the top stay on the screen too
    c.x = std::clamp<LONG>(c.x, mon.work.left + side, std::max<LONG>(mon.work.left + side, mon.work.right - side));
    int bottom = waiting_ ? top : disc;   // a waiting wheel's Choose files… sits below it
    c.y = std::clamp<LONG>(c.y, mon.work.top + top, std::max<LONG>(mon.work.top + top, mon.work.bottom - bottom));
    centre_ = c;
    frame_ = { c.x - px / 2, c.y - px / 2, c.x - px / 2 + px, c.y - px / 2 + px };
    surf_.Resize(px, px);
    SetWindowPos(hwnd_, HWND_TOPMOST, frame_.left, frame_.top, px, px, SWP_NOACTIVATE);
}

void Wheel::Switch(WheelKind kind)
{
    if (!shown_ || closing_ || kind == kind_) return;
    WheelKind before = kind_;
    size_t count = segs_.size();
    kind_ = kind;
    if (!Build()) { kind_ = before; Build(); return; }   // nothing there for these files: stay
    bool sizeChanged = (count > size_t(kPerRing)) != (segs_.size() > size_t(kPerRing));
    if (sizeChanged) {
        // The other wheel needs another window size: re-open it where it was (the pointer may be on a tab).
        bool kb = keyboard_;
        Open(-1, true);
        keyboard_ = kb;
        Log(L"wheel: switched to %s", WheelName(kind_));
        return;
    }
    if (!ReducedMotion()) { open_.Set(0.94); open_.Spring(1, 0.2, 0.8); }
    dirty_ = true;
    RequestFrame();
    Log(L"wheel: switched to %s", WheelName(kind_));
}

void Wheel::Next(bool back)
{
    (void)back;   // two wheels: on or back is the same one
    Switch(kind_ == WheelKind::Tools ? WheelKind::Convert : WheelKind::Tools);
}

void Wheel::Hide(bool animated)
{
    if (!shown_ || closing_) return;
    closing_ = true;
    ShowCatcher(false);
    if (!animated || ReducedMotion()) fade_.Set(0);
    else { fade_.Ease(0, 0.12, Curve::EaseIn); open_.Ease(0.92, 0.12, Curve::EaseIn); }
    keyboard_ = false;
    incoming_ = false;
    SetWindowLongPtrW(hwnd_, GWL_EXSTYLE, GetWindowLongPtrW(hwnd_, GWL_EXSTYLE) | WS_EX_NOACTIVATE);
    dirty_ = true;
    RequestFrame();
}

void Wheel::ButtonReleased()
{
    if (!shown_ || closing_ || dropped_) return;
    // The drop is delivered by the drag source a moment after the button goes up.
    uint32_t t = token_;
    After(0.35, [this, t] { if (t == token_ && shown_ && !closing_ && !dropped_) StayForClicks(); });
}

int Wheel::HitTest(POINT p) const
{
    double k = std::max(0.5, open_.value) * scale_;
    double dx = (p.x - centre_.x) / k, dy = (p.y - centre_.y) / k;
    double d = std::sqrt(dx * dx + dy * dy);
    if (tabR_ > 0) {
        D2D1_POINT_2F x = Polar(0, 0, tabR_, closeA_);
        if (std::hypot(dx - x.x, dy - x.y) <= kTabH / 2 + 3) return kCloseHit;
        for (int i = 0; i < kWheels; i++)
            if (avail_[i] && dx >= tabBox_[i].left - 3 && dx <= tabBox_[i].right + 3 && dy >= tabBox_[i].top - 3 && dy <= tabBox_[i].bottom + 3) return kTabHit - i;
    }
    if (waiting_ && chooseW_ > 0 && std::abs(dx) <= chooseW_ / 2 + 3 && std::abs(dy - chooseY_) <= kTabH / 2 + 3) return kChooseHit;
    if (d < kRing0In) return -1;
    bool twoRings = segs_.size() > size_t(kPerRing);
    int ring;
    if (d <= kRing0Out + (twoRings ? 3 : kGrow)) ring = 0;
    else if (twoRings && d <= kRing1Out + kGrow) ring = 1;
    else return -2;
    double a = std::atan2(dx, -dy);
    if (a < 0) a += 2 * kPi;
    for (size_t i = 0; i < segs_.size(); i++) {
        const auto& s = segs_[i];
        if (s.ring != ring) continue;
        double x = a;
        if (x >= s.a1) x -= 2 * kPi;   // the first segment straddles the top (a lone one reaches round to the bottom)
        if (x >= s.a0 && x < s.a1) return int(i);
    }
    return -2;
}

void Wheel::SetHot(int i)
{
    if (i == hot_) return;
    bool still = ReducedMotion();
    if (hot_ >= 0 && hot_ < int(segs_.size())) { auto& h = *segs_[size_t(hot_)].hover; still ? h.Set(0) : h.Spring(0, 0.2, 0.9); }
    hot_ = i;
    if (hot_ >= 0) { auto& h = *segs_[size_t(hot_)].hover; still ? h.Set(1) : h.Spring(1, 0.16, 0.8); }
    dirty_ = true;
    RequestFrame();
}

void Wheel::ChooseFiles()
{
    Log(L"wheel: Choose files… on the waiting wheel");
    if (onChooseFiles) After(0, [this] { if (onChooseFiles) onChooseFiles(); });
}

void Wheel::Choose(int h)
{
    dropped_ = true;
    chosen_ = h;
    SetHot(h);
    WheelOption opt = segs_[size_t(h)].opt;
    auto paths = paths_;
    POINT at = centre_;
    auto rest = more_;
    if (ReducedMotion()) Hide(false);
    else {
        // The chosen segment pulses, then the wheel shrinks away.
        pulse_.Set(0);
        pulse_.Ease(1, 0.14, Curve::EaseOut);
        uint32_t t = token_;
        After(0.14, [this, t] { if (t == token_) { pulse_.Ease(0, 0.1, Curve::EaseIn); Hide(); } });
    }
    // Run it after the drop has returned: the drag source (Explorer) waits inside DoDragDrop until then,
    // and a folder picker or a popup must not keep it frozen.
    if (!opt.conv) { if (onMore) After(0, [this, rest, paths, at] { if (onMore) onMore(rest, paths, at); }); return; }   // More…
    if (onChoose) After(0, [this, opt, paths, at] { if (onChoose) onChoose(opt, paths, at); });
}

DWORD Wheel::OnDragOver(POINTL pt, DWORD allowed)
{
    if (!shown_ || closing_) return DROPEFFECT_NONE;
    if (waiting_ || incoming_) return CopyEffect(allowed);   // anywhere on it: the pointer says Copy, the files stay where they are
    int h = HitTest({ pt.x, pt.y });
    // Dragging onto a tab opens that wheel; the drop still has to land on an option.
    if (h <= kTabHit && static_cast<WheelKind>(kTabHit - h) != kind_) Switch(static_cast<WheelKind>(kTabHit - h));
    SetHot(h);
    return h >= 0 ? CopyEffect(allowed) : DROPEFFECT_NONE;
}

void Wheel::OnDragLeave()
{
    SetHot(-2);
    if (waiting_ || incoming_) {   // the files went elsewhere (or the drag ended): it settles back, as it was
        incoming_ = false;
        if (ReducedMotion()) invite_.Set(0); else invite_.Spring(0, 0.25, 1.0);
        if (!ReducedMotion()) open_.Spring(1, 0.25, 0.8);
        dirty_ = true;
        RequestFrame();
        return;
    }
    // Leaving with the pointer still over the disc means the drag itself ended: Esc, or the source gave up.
    if (shown_ && !closing_ && !dropped_ && HitTest(CursorPos()) != -2) {
        Log(L"wheel: the drag was cancelled");
        Hide();
    }
}

DWORD Wheel::OnDrop(IDataObject* data, POINTL pt, DWORD allowed)
{
    if (!shown_ || closing_) return DROPEFFECT_NONE;
    if (waiting_ || incoming_) {
        // Dropped on the waiting wheel, or other files on a wheel holding some: it takes them (copied out
        // first from a ZIP or an email), with their own choices.
        std::vector<wstring> paths;
        wstring err;
        bool ok = HasVirtualFiles(data) && !HasFilesOnDisk(data) ? ExtractVirtualFiles(data, paths, err) : ReadDroppedPaths(data, paths);
        if (!ok || !Fill(paths)) { Log(L"drop: nothing to take from it %s", err.c_str()); OnDragLeave(); return DROPEFFECT_NONE; }
        return CopyEffect(allowed);
    }
    int h = HitTest({ pt.x, pt.y });
    if (h == -1 || h == kCloseHit) {   // the centre or the cross: on purpose, cancel
        Log(L"wheel: dropped on the centre, cancelled");
        dropped_ = true;
        Hide();
        return DROPEFFECT_NONE;
    }
    if (h < 0) { StayForClicks(); return DROPEFFECT_NONE; }   // off the options (or on a tab): a slip, the wheel stays
    std::vector<wstring> paths;
    wstring err;
    if (HasVirtualFiles(data) && !HasFilesOnDisk(data)) {
        // Outlook attachments, files inside a ZIP: copied out now, while the source still offers them.
        if (ExtractVirtualFiles(data, paths, err)) paths_ = paths;
        else { Log(L"drop: %s", err.c_str()); dropped_ = true; Hide(); return DROPEFFECT_NONE; }
    } else if (ReadDroppedPaths(data, paths)) paths_ = paths;
    Choose(h);
    return CopyEffect(allowed);
}

// ---------------------------------------------------------------- drawing

void Wheel::Present()
{
    double f = std::clamp(fade_.value, 0.0, 1.0);
    // While open, every pixel of the disc keeps some alpha: alpha-0 pixels let drops fall through.
    int alpha = closing_ ? int(f * 255) : std::max(8, int(f * 255));
    surf_.Present(hwnd_, frame_.left, frame_.top, BYTE(alpha));
}

void Wheel::Draw()
{
    dirty_ = false;
    if (!shown_) return;
    if (closing_ && !fade_.Active() && fade_.value <= 0.001) {
        ShowWindow(hwnd_, SW_HIDE);
        SetWindowPos(hwnd_, nullptr, -10000, -10000, 1, 1, SWP_NOACTIVATE | SWP_NOZORDER);
        surf_.Release();   // a hidden wheel holds no pixels
        shown_ = closing_ = false;
        waiting_ = caught_ = false;
        paths_.clear();
        kinds_.clear();
        segs_.clear();
        uint32_t t = ++token_;
        // Drop the renderer's memory once nothing has been on screen for a moment.
        After(1.5, [this, t] { if (t == token_ && !shown_) GfxTrim(); });
        return;
    }
    ID2D1DCRenderTarget* rt = surf_.Begin();
    if (!rt) return;
    const Theme& th = CurrentTheme();
    float s = float(scale_), k = float(open_.value);
    float c = float(sizeDip_ / 2);
    rt->SetTransform(D2D1::Matrix3x2F::Scale(k, k, D2D1::Point2F(c, c)) * D2D1::Matrix3x2F::Scale(s, s));

    bool twoRings = segs_.size() > size_t(kPerRing);
    float R = float(twoRings ? kRing1Out : kRing0Out);
    surf_.DrawShadow(RectF(c - R, c - R, 2 * R, 2 * R), R, 20, 0, 6, th.shadow);
    rt->FillEllipse(D2D1::Ellipse(D2D1::Point2F(c, c), R, R), surf_.Solid(th.glass));
    rt->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(c, c), R - 0.5f, R - 0.5f), surf_.Solid(th.edge), 1.0f);   // under the segments: a hovered one reaches past it
    if (waiting_) {
        // Waiting: a soft ring where the choices will be. With files over it, the disc dims and the ring
        // lights up, so it's plain where to let go.
        float inv = float(std::clamp(invite_.value, 0.0, 1.0)), rm = float((kRing0In + kRing0Out) / 2);
        if (inv > 0.01f) rt->FillEllipse(D2D1::Ellipse(D2D1::Point2F(c, c), R, R), surf_.Solid(WithAlpha(0xFF000000, 0.3 * inv)));
        rt->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(c, c), rm, rm), surf_.Solid(inv > 0.01f ? WithAlpha(th.accent, 0.35 + 0.65 * inv) : th.sep),
                        1.5f + 3.0f * inv);
        const wchar_t* say = inv > 0.5f ? L"Let go to see the choices" : L"Drag files onto the wheel";
        // Along the ring, under it: letter by letter, each turned to the curve.
        D2D1_MATRIX_3X2_F base;
        rt->GetTransform(&base);
        double rb = rm + 14, total = 0;
        std::vector<float> cw;
        for (const wchar_t* p = say; *p; p++) { wchar_t ch[2] = { *p, 0 }; cw.push_back(surf_.MeasureText(ch, 12, DWRITE_FONT_WEIGHT_SEMI_BOLD)); total += cw.back(); }
        double a = kPi + total / 2 / rb;   // the left end; the bottom is pi, and the text runs to the right (smaller angles)
        for (size_t i = 0; say[i]; i++) {
            double ac = a - cw[i] / 2 / rb;
            D2D1_POINT_2F p = Polar(c, c, rb, ac);
            rt->SetTransform(D2D1::Matrix3x2F::Rotation(float((ac - kPi) * 180 / kPi), p) * base);
            wchar_t ch[2] = { say[i], 0 };
            surf_.DrawText(ch, 12, DWRITE_FONT_WEIGHT_SEMI_BOLD, D2D1::RectF(p.x - cw[i] / 2, p.y - 8, p.x + cw[i] / 2 + 4, p.y + 10), inv > 0.5f ? th.accent : th.dim);
            a -= cw[i] / rb;
        }
        rt->SetTransform(base);
    }

    for (size_t i = 0; i < segs_.size(); i++) {
        const auto& sg = segs_[i];
        double rIn = sg.ring == 0 ? kRing0In : kRing1In, rOut = sg.ring == 0 ? kRing0Out : kRing1Out;
        double hv = std::clamp(sg.hover->value, 0.0, 1.2);
        double pulse = int(i) == chosen_ ? pulse_.value : 0;
        if (hv > 0.01) {
            auto geo = Sector(c, c, rIn + 2, rOut + kGrow * hv + 4 * pulse, sg.a0 + 0.012, sg.a1 - 0.012);
            if (geo) rt->FillGeometry(geo.Get(), surf_.Solid(WithAlpha(th.accent, std::min(1.0, hv))));
        }
        if (segs_.size() > 1) rt->DrawLine(Polar(c, c, rIn + 4, sg.a0), Polar(c, c, rOut - 4, sg.a0), surf_.Solid(th.sep), 1.0f);

        // Icon above the label for tools and actions; formats are their own label, set a little larger.
        bool icon = sg.opt.icon != Icon::None;
        float size = icon ? (sg.ring == 0 ? 11.5f : 10.5f) : (sg.ring == 0 ? 14.0f : 12.5f);
        DWRITE_FONT_WEIGHT wt = icon ? DWRITE_FONT_WEIGHT_NORMAL : DWRITE_FONT_WEIGHT_SEMI_BOLD;
        D2D1_POINT_2F mid = Polar(c, c, (rIn + rOut) / 2 + kGrow * hv / 2, (sg.a0 + sg.a1) / 2);
        uint32_t col = hv > 0.5 ? th.accentText : th.text;
        float maxW = float(sg.ring == 0 ? 78 : 66);
        wstring label = Ellipsize(surf_, sg.opt.label, size, wt, maxW);
        float w = surf_.MeasureText(label.c_str(), size, wt);
        if (icon) {
            float is = sg.ring == 0 ? 20.0f : 17.0f;
            DrawIcon(surf_, sg.opt.icon, D2D1::Point2F(mid.x, mid.y - is * 0.45f), is, col);
            surf_.DrawText(label.c_str(), size, wt, D2D1::RectF(mid.x - w / 2, mid.y + is * 0.3f, mid.x + w / 2 + 2, mid.y + is * 0.3f + size * 1.5f), col);
        } else {
            surf_.DrawText(label.c_str(), size, wt, D2D1::RectF(mid.x - w / 2, mid.y - size * 0.68f, mid.x + w / 2 + 2, mid.y + size), col);
        }
    }
    if (twoRings) rt->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(c, c), float(kRing0Out + 3), float(kRing0Out + 3)), surf_.Solid(th.sep), 1.0f);
    bool guiding = false;
    if (!guide_.empty() && !closing_) {
        // The tour's pointer: the choice it asks for breathes, so it's found at a glance.
        for (size_t i = 0; i < segs_.size(); i++) {
            const auto& sg = segs_[i];
            if (!sg.opt.conv || guide_ != sg.opt.conv->id || hot_ == int(i)) continue;
            double rIn = sg.ring == 0 ? kRing0In : kRing1In, rOut = sg.ring == 0 ? kRing0Out : kRing1Out;
            float beat = ReducedMotion() ? 1.0f : float(0.5 + 0.5 * std::sin(Now() * 5));
            auto geo = Sector(c, c, rIn + 3, rOut - 1, sg.a0 + 0.02, sg.a1 - 0.02);
            if (geo) {
                rt->FillGeometry(geo.Get(), surf_.Solid(WithAlpha(th.accent, 0.12 + 0.18 * beat)));
                rt->DrawGeometry(geo.Get(), surf_.Solid(WithAlpha(th.accent, 0.55 + 0.45 * beat)), 2.5f);
            }
            guiding = !ReducedMotion();
        }
    }
    if (incoming_) {   // the old choices fade back: these files get their own
        float inv = float(std::clamp(invite_.value, 0.0, 1.0));
        rt->FillEllipse(D2D1::Ellipse(D2D1::Point2F(c, c), R, R), surf_.Solid(WithAlpha(th.glass | 0xFF000000, 0.75 * inv)));
        rt->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(c, c), R - 2, R - 2), surf_.Solid(WithAlpha(th.accent, inv)), 3.0f);
    }

    // The tabs: both wheels by name, so nobody has to guess what Space or Tab does next. Upright, either
    // side of the top: Convert left, Tools right. A faint arc between them says Tab; a cross after Tools
    // closes the wheel.
    D2D1_MATRIX_3X2_F base;
    rt->GetTransform(&base);
    auto turn = [&](double a) { rt->SetTransform(D2D1::Matrix3x2F::Rotation(float(a * 180 / kPi), D2D1::Point2F(c, c)) * base); };   // drawn at the top, turned into place
    float tw[kWheels], gap = 6;
    for (int i = 0; i < kWheels; i++) tw[i] = surf_.MeasureText(WheelName(WheelKind(i)), 12, DWRITE_FONT_WEIGHT_SEMI_BOLD) + 22;
    tabR_ = R + kTabGap + kTabH / 2;
    float tr = float(tabR_), h2 = float(kTabH / 2);
    rt->SetTransform(base);
    for (int i = 0; i < kWheels; i++) {
        // Upright, so they read at a glance; each just clear of the disc, wherever it sits around the top.
        double a = kTabAt[i], sa = std::fabs(std::sin(a)), ca = std::fabs(std::cos(a));
        double r = R + kTabGap + sa * tw[i] / 2 + ca * h2;
        D2D1_POINT_2F p = Polar(0, 0, r, a);
        tabBox_[i] = D2D1::RectF(p.x - tw[i] / 2, p.y - h2, p.x + tw[i] / 2, p.y + h2);
        double half = (ca * tw[i] / 2 + sa * h2) / r;   // how much of the rim it covers, for the Tab arcs
        tabA_[i][0] = a - half;
        tabA_[i][1] = a + half;
        D2D1_RECT_F box = D2D1::RectF(c + tabBox_[i].left, c + tabBox_[i].top, c + tabBox_[i].right, c + tabBox_[i].bottom);
        D2D1_ROUNDED_RECT pill = D2D1::RoundedRect(box, h2, h2);
        bool on = i == int(kind_), hover = hot_ == kTabHit - i;
        uint32_t ink = on ? th.accentText : avail_[i] ? th.text : WithAlpha(th.dim, 0.5);
        if (on) rt->FillRoundedRectangle(pill, surf_.Solid(th.accent));
        else {
            rt->FillRoundedRectangle(pill, surf_.Solid(hover ? WithAlpha(th.accent, 0.3) : th.glass));
            rt->DrawRoundedRectangle(pill, surf_.Solid(th.edge), 1.0f);
        }
        if (guideConvert_ && i == int(WheelKind::Convert) && avail_[i])
            rt->DrawRoundedRectangle(pill, surf_.Solid(th.accent), 2.5f);
        surf_.DrawText(WheelName(WheelKind(i)), 12, DWRITE_FONT_WEIGHT_SEMI_BOLD, D2D1::RectF(box.left + 11, box.top + 4, box.right, box.bottom), ink);
    }
    closeA_ = tabA_[kWheels - 1][1] + (gap + h2) / tabR_;
    if (waiting_) {
        // Choose files…: for when dragging isn't handy. Below the disc, where the tabs would be.
        const wchar_t* say = L"Choose files…";
        chooseW_ = surf_.MeasureText(say, 12, DWRITE_FONT_WEIGHT_SEMI_BOLD) + 28;
        chooseY_ = R + kTabGap + h2;
        bool hover = hot_ == kChooseHit;
        D2D1_RECT_F box = D2D1::RectF(c - float(chooseW_ / 2), c + float(chooseY_) - h2, c + float(chooseW_ / 2), c + float(chooseY_) + h2);
        rt->FillRoundedRectangle(D2D1::RoundedRect(box, h2, h2), surf_.Solid(hover ? th.accent : th.glass | 0xFF000000));
        rt->DrawRoundedRectangle(D2D1::RoundedRect(box, h2, h2), surf_.Solid(hover ? th.accent : th.edge), 1.0f);
        surf_.DrawText(say, 12, DWRITE_FONT_WEIGHT_SEMI_BOLD, D2D1::RectF(box.left + 14, box.top + 4, box.right, box.bottom), hover ? th.accentText : th.text);
    }
    {
        // Tab: thin arcs along the rim between two tabs, the word in their middle.
        static Com<ID2D1StrokeStyle> round;
        if (!round) D2D()->CreateStrokeStyle(D2D1::StrokeStyleProperties(D2D1_CAP_STYLE_ROUND, D2D1_CAP_STYLE_ROUND, D2D1_CAP_STYLE_ROUND, D2D1_LINE_JOIN_ROUND), nullptr, 0, round.Put());
        rt->SetTransform(base);   // the arc and its heads are drawn where they are; only the letters turn
        uint32_t col = WithAlpha(th.dim, 0.7);
        ID2D1SolidColorBrush* ink = surf_.Solid(col);
        for (int pair = 0; pair < kWheels - 1; pair++) {   // Convert to Tools
            rt->SetTransform(base);
            double e0 = tabA_[pair][1] + 0.07, e1 = tabA_[pair + 1][0] - 0.07, mid = (e0 + e1) / 2;
            const wchar_t* word = L"Tab";
            float cw[3], ww = 0;
            for (int k = 0; k < 3; k++) { wchar_t ch[2] = { word[k], 0 }; cw[k] = surf_.MeasureText(ch, 10, DWRITE_FONT_WEIGHT_SEMI_BOLD); ww += cw[k]; }
            double half = (ww / 2 + 5) / tabR_;
            auto arc = [&](double from, double to, float r) {
                Com<ID2D1PathGeometry> geo;
                Com<ID2D1GeometrySink> sink;
                if (FAILED(D2D()->CreatePathGeometry(geo.Put())) || FAILED(geo->Open(sink.Put()))) return;
                sink->BeginFigure(Polar(c, c, r, from), D2D1_FIGURE_BEGIN_HOLLOW);
                sink->AddArc(D2D1::ArcSegment(Polar(c, c, r, to), D2D1::SizeF(r, r), 0, D2D1_SWEEP_DIRECTION_CLOCKWISE, D2D1_ARC_SIZE_SMALL));
                sink->EndFigure(D2D1_FIGURE_END_OPEN);
                sink->Close();
                rt->DrawGeometry(geo.Get(), ink, 1.1f, round.Get());
            };
            // Like ⇌: the outer line goes on (Tab), the inner one back (Shift+Tab), each with a half head on its outside.
            float ro = tr + 2.5f, ri = tr - 2.5f;
            for (float r : { ro, ri }) { arc(e0, mid - half, r); arc(mid + half, e1, r); }
            auto barb = [&](double at, float r, float dir, float out) {   // dir +1: pointing clockwise; out +1: barb outwards
                D2D1_POINT_2F t = Polar(c, c, r, at);
                float tx = float(std::cos(at)) * dir, ty = float(std::sin(at)) * dir, nx = float(std::sin(at)) * out, ny = float(-std::cos(at)) * out;
                rt->DrawLine(t, D2D1::Point2F(t.x - 4.5f * tx + 3 * nx, t.y - 4.5f * ty + 3 * ny), ink, 1.1f, round.Get());
            };
            barb(e1, ro, 1, 1);
            barb(e0, ri, -1, -1);
            double ac = mid - ww / 2 / tabR_;
            for (int k = 0; k < 3; k++) {   // the word, letter by letter along the rim
                double at = ac + cw[k] / 2 / tabR_;
                turn(at);
                wchar_t ch[2] = { word[k], 0 };
                surf_.DrawText(ch, 10, DWRITE_FONT_WEIGHT_SEMI_BOLD, D2D1::RectF(c - cw[k] / 2, c - tr - 7, c + cw[k] / 2 + 3, c - tr + 8), col);
                ac += cw[k] / tabR_;
            }
        }
    }
    rt->SetTransform(base);
    {
        D2D1_POINT_2F x = Polar(c, c, tabR_, closeA_);
        bool hover = hot_ == kCloseHit;
        rt->FillEllipse(D2D1::Ellipse(x, h2, h2), surf_.Solid(hover ? 0xFFC42B1C : th.glass));
        rt->DrawEllipse(D2D1::Ellipse(x, h2 - 0.5f, h2 - 0.5f), surf_.Solid(th.edge), 1.0f);
        uint32_t ink = hover ? 0xFFFFFFFF : th.text;
        rt->DrawLine(D2D1::Point2F(x.x - 4.5f, x.y - 4.5f), D2D1::Point2F(x.x + 4.5f, x.y + 4.5f), surf_.Solid(ink), 1.6f);
        rt->DrawLine(D2D1::Point2F(x.x - 4.5f, x.y + 4.5f), D2D1::Point2F(x.x + 4.5f, x.y - 4.5f), surf_.Solid(ink), 1.6f);
    }

    // The centre: what is being dragged, which wheel, and Cancel.
    bool cancelHot = hot_ == -1;
    float cr = float(kCentre);
    rt->FillEllipse(D2D1::Ellipse(D2D1::Point2F(c, c), cr, cr), surf_.Solid(cancelHot ? th.hubHot : th.hub));
    if (cancelHot) {
        float tw = surf_.MeasureText(L"Cancel", 12.5f, DWRITE_FONT_WEIGHT_SEMI_BOLD);
        surf_.DrawText(L"Cancel", 12.5f, DWRITE_FONT_WEIGHT_SEMI_BOLD, D2D1::RectF(c - tw / 2, c - 8.5f, c + tw / 2 + 2, c + 12), th.text);
    } else {
        wstring top = Ellipsize(surf_, CentreText(), 12, DWRITE_FONT_WEIGHT_SEMI_BOLD, 84);
        float tw = surf_.MeasureText(top.c_str(), 12, DWRITE_FONT_WEIGHT_SEMI_BOLD);
        surf_.DrawText(top.c_str(), 12, DWRITE_FONT_WEIGHT_SEMI_BOLD, D2D1::RectF(c - tw / 2, c - 17, c + tw / 2 + 2, c + 2), th.text);
        // How to reach the next wheel: Space while dragging, Tab from the keyboard; waiting, how to close it.
        const wchar_t* hint = waiting_ ? L"here" : incoming_ ? L"for new choices" : keyboard_ ? L"Tab: next" : L"Space: next";
        float bw = surf_.MeasureText(hint, 11, DWRITE_FONT_WEIGHT_NORMAL);
        surf_.DrawText(hint, 11, DWRITE_FONT_WEIGHT_NORMAL, D2D1::RectF(c - bw / 2, c + 1, c + bw / 2 + 2, c + 16), th.dim);
    }

    surf_.End();
    Present();
    if (guiding) { dirty_ = true; RequestFrame(); }   // keeps breathing
    if (keySeenAt_ >= 0) {
        Log(L"wheel: first frame on screen %.1f ms after the key was seen", (Now() - keySeenAt_) * 1000);
        keySeenAt_ = -1;
    }
}

}  // namespace rd
