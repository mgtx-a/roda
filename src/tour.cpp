#include "tour.h"
#include "ui.h"
#include <webp/decode.h>

namespace rd {
namespace {
constexpr float kShadow = 16, kPad = 24;
bool Inside(D2D1_RECT_F r, double x, double y) { return x >= r.left && x <= r.right && y >= r.top && y <= r.bottom; }
}

Tour::~Tour() { if (hwnd_) DestroyWindow(hwnd_); }

bool Tour::Load()
{
    HINSTANCE inst = GetModuleHandleW(nullptr);
    HRSRC res = FindResourceW(inst, L"TUTORIAL_CLIP", RT_RCDATA);
    HGLOBAL mem = res ? LoadResource(inst, res) : nullptr;
    const auto* data = mem ? static_cast<const uint8_t*>(LockResource(mem)) : nullptr;
    if (!data || !clip_.Load({ data, SizeofResource(inst, res) })) return false;
    pixels_.assign(size_t(clip_.width) * clip_.height * 4, 0);
    current_ = 0;
    return Decode(0);
}

void Tour::Start()
{
    ++token_;
    bitmap_.Reset();
    failed_ = !Load();
    hover_ = pressed_ = 0;
    if (!hwnd_) {
        WNDCLASSW wc{};
        wc.lpfnWndProc = WndProc;
        wc.hInstance = GetModuleHandleW(nullptr);
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        wc.lpszClassName = L"RodaTour";
        RegisterClassW(&wc);
        // A focusable player: Space pauses the video; it never triggers a real file operation.
        hwnd_ = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOOLWINDOW, wc.lpszClassName, L"Roda quick guide",
                               WS_POPUP, 0, 0, 1, 1, nullptr, nullptr, wc.hInstance, this);
        if (!hwnd_) return;
    }
    Layout();
    playing_ = !failed_ && !ReducedMotion();
    next_ = Now() + (clip_.fps ? 1.0 / clip_.fps : 1);
    ShowWindow(hwnd_, SW_SHOWNORMAL);
    SetForegroundWindow(hwnd_);
    Changed();
    Draw();
    Tick();
    Log(L"tour: recording %s", failed_ ? L"could not load" : L"opened");
}

void Tour::End()
{
    if (!active()) return;
    ++token_;
    playing_ = false;
    if (GetCapture() == hwnd_) ReleaseCapture();
    ShowWindow(hwnd_, SW_HIDE);
    bitmap_.Reset();
    std::vector<uint8_t>().swap(pixels_);
    clip_.Clear();
    surf_.Release();
    dirty_ = false;
    if (onFinished) onFinished();
}

bool Tour::Decode(size_t index)
{
    if (index >= clip_.frames.size()) return false;
    const auto& f = clip_.frames[index];
    if (!f.data.empty()) {
        int w = 0, h = 0;
        if (!WebPGetInfo(f.data.data(), f.data.size(), &w, &h) || w != int(f.w) || h != int(f.h)) return false;
        size_t offset = (size_t(f.y) * clip_.width + f.x) * 4;
        if (!WebPDecodeBGRAInto(f.data.data(), f.data.size(), pixels_.data() + offset,
                               pixels_.size() - offset, clip_.width * 4)) return false;
        fresh_ = true;
    }
    current_ = index;
    return true;
}

void Tour::Seek(size_t index)
{
    if (failed_ || clip_.frames.empty()) return;
    index = std::min(index, clip_.frames.size() - 1);
    for (size_t i = clip_.KeyFrame(index); i <= index; ++i) {
        if (!Decode(i)) { failed_ = true; playing_ = false; break; }
    }
    next_ = Now() + 1.0 / clip_.fps;
    Changed();
}

void Tour::PlayPause()
{
    if (failed_) return;
    if (current_ + 1 == clip_.frames.size()) Seek(0);
    playing_ = !playing_;
    next_ = Now() + 1.0 / clip_.fps;
    Changed();
}

void Tour::Changed() { dirty_ = true; RequestFrame(); }

void Tour::Tick()
{
    if (!active()) return;
    if (playing_ && Now() >= next_) {
        if (current_ + 1 >= clip_.frames.size()) playing_ = false;
        else if (!Decode(current_ + 1)) { failed_ = true; playing_ = false; }
        // On a busy PC, slow slightly rather than skipping the instruction the viewer was reading.
        next_ = Now() + 1.0 / clip_.fps;
        Changed();
    }
    uint32_t token = token_;
    After(playing_ ? 1.0 / clip_.fps : 0.25, [this, token] { if (token == token_) Tick(); });
}

void Tour::Layout()
{
    POINT at = CursorPos();
    Mon mon = MonitorOf(at);
    scale_ = ScaleAt(at);
    double maxW = (mon.work.right - mon.work.left) / scale_ - 2 * kShadow - 32;
    double maxH = (mon.work.bottom - mon.work.top) / scale_ - 2 * kShadow - 32;
    double videoW = std::min({ 960.0, maxW - 2 * kPad, (maxH - 148) * 16 / 9 });
    videoW = std::max(240.0, videoW);
    width_ = videoW + 2 * kPad;
    height_ = videoW * 9 / 16 + 148;
    video_ = RectF(kShadow + kPad, kShadow + 66, videoW, videoW * 9 / 16);
    track_ = RectF(video_.left, video_.bottom + 12, videoW, 16);
    double y = video_.bottom + 37;
    bool narrow = videoW < 300;
    double playW = narrow ? 76 : 92, replayW = narrow ? 72 : 84, doneW = narrow ? 64 : 80;
    buttons_[1] = RectF(video_.left, y, playW, 36);
    buttons_[2] = RectF(video_.left + playW + 10, y, replayW, 36);
    buttons_[3] = RectF(video_.right - doneW, y, doneW, 36);
    int w = int(std::lround((width_ + 2 * kShadow) * scale_));
    int h = int(std::lround((height_ + 2 * kShadow) * scale_));
    int x = mon.work.left + (mon.work.right - mon.work.left - w) / 2;
    int top = mon.work.top + (mon.work.bottom - mon.work.top - h) / 2;
    frame_ = { x, top, x + w, top + h };
    bitmap_.Reset();
    fresh_ = true;
    surf_.SetScale(scale_);
    surf_.Resize(w, h);
    SetWindowPos(hwnd_, HWND_TOP, x, top, w, h, SWP_NOACTIVATE);
}

LRESULT CALLBACK Tour::WndProc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    if (m == WM_NCCREATE) SetWindowLongPtrW(h, GWLP_USERDATA, LONG_PTR(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams));
    auto* self = reinterpret_cast<Tour*>(GetWindowLongPtrW(h, GWLP_USERDATA));
    if (self && self->hwnd_ == h) return self->Handle(m, w, l);
    return DefWindowProcW(h, m, w, l);
}

int Tour::Hit(double x, double y) const
{
    for (int i = 1; i <= 3; ++i) if (Inside(buttons_[i], x, y)) return i;
    return Inside(track_, x, y) ? 4 : 0;
}

LRESULT Tour::Handle(UINT m, WPARAM w, LPARAM l)
{
    switch (m) {
        case WM_MOUSEMOVE: {
            if (!tracking_) { TRACKMOUSEEVENT t{ sizeof t, TME_LEAVE, hwnd_, 0 }; tracking_ = TrackMouseEvent(&t) != FALSE; }
            int hit = Hit(GET_X_LPARAM(l) / scale_, GET_Y_LPARAM(l) / scale_);
            if (hit != hover_) { hover_ = hit; Changed(); }
            return 0;
        }
        case WM_MOUSELEAVE: tracking_ = false; hover_ = 0; Changed(); return 0;
        case WM_SETCURSOR: SetCursor(LoadCursorW(nullptr, hover_ ? IDC_HAND : IDC_ARROW)); return TRUE;
        case WM_LBUTTONDOWN:
            pressed_ = Hit(GET_X_LPARAM(l) / scale_, GET_Y_LPARAM(l) / scale_);
            if (pressed_) SetCapture(hwnd_);
            else if (GET_Y_LPARAM(l) / scale_ < video_.top) {
                POINT p{ GET_X_LPARAM(l), GET_Y_LPARAM(l) };
                ClientToScreen(hwnd_, &p);
                ReleaseCapture();
                SendMessageW(hwnd_, WM_NCLBUTTONDOWN, HTCAPTION, MAKELPARAM(p.x, p.y));
            }
            return 0;
        case WM_LBUTTONUP: {
            int hit = Hit(GET_X_LPARAM(l) / scale_, GET_Y_LPARAM(l) / scale_);
            int pressed = pressed_;
            pressed_ = 0;
            if (GetCapture() == hwnd_) ReleaseCapture();
            if (hit != pressed) return 0;
            if (hit == 1) PlayPause();
            else if (hit == 2) { Seek(0); playing_ = !failed_; Changed(); }
            else if (hit == 3) End();
            else if (hit == 4 && !clip_.frames.empty()) {
                double fraction = std::clamp((GET_X_LPARAM(l) / scale_ - track_.left) / (track_.right - track_.left), 0.0, 1.0);
                Seek(size_t(fraction * (clip_.frames.size() - 1)));
            }
            return 0;
        }
        case WM_CAPTURECHANGED: pressed_ = 0; return 0;
        case WM_KEYDOWN:
            if (w == VK_ESCAPE) End();
            else if (w == VK_SPACE && !(l & (1LL << 30))) PlayPause();
            else if (w == VK_HOME) Seek(0);
            else if (w == VK_LEFT) Seek(current_ > clip_.fps * 3 ? current_ - clip_.fps * 3 : 0);
            else if (w == VK_RIGHT) Seek(current_ + clip_.fps * 3);
            return 0;
        case WM_DPICHANGED: Layout(); Changed(); return 0;
        case WM_MOVE: GetWindowRect(hwnd_, &frame_); return 0;
        case WM_CLOSE: End(); return 0;
    }
    return DefWindowProcW(hwnd_, m, w, l);
}

void Tour::Button(int id, const wchar_t* label, bool primary)
{
    const Theme& th = CurrentTheme();
    auto r = buttons_[id];
    auto* rt = surf_.Target();
    rt->FillRoundedRectangle(D2D1::RoundedRect(r, 8, 8), surf_.Solid(primary ? th.accent : hover_ == id ? th.hub : th.button));
    if (hover_ == id) rt->DrawRoundedRectangle(D2D1::RoundedRect(r, 8, 8), surf_.Solid(th.accent), 1.5f);
    float tw = surf_.MeasureText(label, 12, DWRITE_FONT_WEIGHT_SEMI_BOLD);
    surf_.DrawText(label, 12, DWRITE_FONT_WEIGHT_SEMI_BOLD, RectF((r.left + r.right - tw) / 2, r.top + 9, tw + 4, 20), primary ? th.accentText : th.text);
}

void Tour::Draw()
{
    if (!dirty_ || !surf_.ready()) return;
    dirty_ = false;
    auto* rt = surf_.Begin();
    if (!rt) return;
    const Theme& th = CurrentTheme();
    surf_.DrawShadow(RectF(kShadow, kShadow, width_, height_), 14, 14, 0, 4, th.shadow);
    rt->FillRoundedRectangle(D2D1::RoundedRect(RectF(kShadow, kShadow, width_, height_), 14, 14), surf_.Solid(th.glass | 0xFF000000));
    surf_.DrawText(L"See how Roda works", 20, DWRITE_FONT_WEIGHT_SEMI_BOLD, RectF(video_.left, kShadow + 17, width_ - 2 * kPad, 28), th.text);
    surf_.DrawText(L"Watch the guide — no file needed", 12, DWRITE_FONT_WEIGHT_NORMAL, RectF(video_.left, kShadow + 44, width_ - 2 * kPad, 19), th.dim);
    if (!failed_) {
        if (!bitmap_) {
            auto props = D2D1::BitmapProperties(D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_IGNORE), 96, 96);
            failed_ = FAILED(rt->CreateBitmap(D2D1::SizeU(clip_.width, clip_.height), pixels_.data(), clip_.width * 4, props, bitmap_.Put()));
        } else if (fresh_) {
            failed_ = FAILED(bitmap_->CopyFromMemory(nullptr, pixels_.data(), clip_.width * 4));
        }
        fresh_ = false;
        if (bitmap_ && !failed_) rt->DrawBitmap(bitmap_.Get(), video_);
    }
    if (failed_) {
        playing_ = false;
        surf_.DrawWrapped(L"The video could not be loaded.\n\nTo use Roda: hold a file and move it a little, press Space, switch to Convert, then release on a format.",
                          16, DWRITE_FONT_WEIGHT_NORMAL, RectF(video_.left + 24, video_.top + 24, video_.right - video_.left - 48, video_.bottom - video_.top - 48), th.text);
    }
    float y = (track_.top + track_.bottom) / 2;
    rt->FillRoundedRectangle(D2D1::RoundedRect(RectF(track_.left, y - 2, track_.right - track_.left, 4), 2, 2), surf_.Solid(th.sep));
    double progress = clip_.frames.size() > 1 ? double(current_) / (clip_.frames.size() - 1) : 0;
    float end = track_.left + float(progress) * (track_.right - track_.left);
    rt->FillRoundedRectangle(D2D1::RoundedRect(RectF(track_.left, y - 2, end - track_.left, 4), 2, 2), surf_.Solid(th.accent));
    rt->FillEllipse(D2D1::Ellipse(D2D1::Point2F(end, y), 5, 5), surf_.Solid(th.accent));
    Button(1, playing_ ? L"Pause" : current_ + 1 == clip_.frames.size() ? L"Play again" : L"Play", true);
    Button(2, L"Replay");
    Button(3, L"Done");
    if (width_ > 560) {
        wchar_t time[80];
        int seconds = clip_.fps ? int(current_ / clip_.fps) : 0;
        if (!playing_ && current_ + 1 == clip_.frames.size()) seconds = int(clip_.duration());
        swprintf_s(time, L"0:%02d / 0:%02d   ·   Space: pause / play", seconds, int(clip_.duration()));
        surf_.DrawText(time, 11.5f, DWRITE_FONT_WEIGHT_NORMAL, RectF(buttons_[2].right + 20, buttons_[2].top + 10, buttons_[3].left - buttons_[2].right - 30, 20), th.dim);
    }
    surf_.End();
    surf_.Present(hwnd_, frame_.left, frame_.top, 255);
}
}  // namespace rd
