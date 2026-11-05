#include "tour.h"

#include "dragdrop.h"
#include "ui.h"
#include <climits>

namespace rd {
namespace {
constexpr UINT kMsgDragDone = WM_APP + 1;
constexpr double kShadow = 20, kPad = 24;
constexpr int kFileHit = 10;

bool Inside(D2D1_RECT_F r, double x, double y)
{
    return r.right > r.left && x >= r.left && x <= r.right && y >= r.top && y <= r.bottom;
}

void Reveal(const wstring& path)
{
    PIDLIST_ABSOLUTE pidl = ILCreateFromPathW(path.c_str());
    if (pidl) { SHOpenFolderAndSelectItems(pidl, 0, nullptr, 0); ILFree(pidl); }
}
}  // namespace

Tour::~Tour() { if (hwnd_) DestroyWindow(hwnd_); }

void Tour::Start(TourSignals signals, const wstring& practice, bool pdf)
{
    // A second request must not replace the file while its OLE drag is still in flight.
    if (draggingFile_) return;
    sig_ = std::move(signals);
    practice_ = practice;
    pdf_ = pdf;
    flow_.Reset();
    output_.clear();
    error_.clear();
    clickedFile_ = spaceEarly_ = resultOpened_ = false;
    hover_ = 0;
    if (!hwnd_) {
        WNDCLASSW wc{};
        wc.lpfnWndProc = WndProc;
        wc.hInstance = GetModuleHandleW(nullptr);
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        wc.lpszClassName = L"RodaTour";
        RegisterClassW(&wc);
        // Never take keyboard focus away from Explorer or the file drag.
        hwnd_ = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
                               wc.lpszClassName, L"Roda tour", WS_POPUP, 0, 0, 1, 1,
                               nullptr, nullptr, wc.hInstance, this);
        if (!hwnd_) return;
    }
    home_ = CursorPos();
    Layout(false);
    if (ReducedMotion()) fade_.Set(1);
    else { fade_.Set(0); fade_.Ease(1, 0.2, Curve::EaseOut); }
    Draw();
    ShowWindow(hwnd_, SW_SHOWNOACTIVATE);
    ++token_;
    Changed();
    Poll();
    Log(L"tour: practice %s to DOCX", pdf ? L"PDF" : L"text file");
}

void Tour::End()
{
    if (!active()) return;
    ++token_;
    pressFile_ = false;
    if (GetCapture() == hwnd_) ReleaseCapture();
    ShowWindow(hwnd_, SW_HIDE);
    surf_.Release();
    if (onGuide) onGuide(nullptr, false);
    Log(L"tour: %s", flow_.step == Step::Success ? L"practice completed" : L"closed before completion");
    if (onFinished) onFinished();
}

bool Tour::IsPractice(const std::vector<wstring>& paths) const
{
    return active() && paths.size() == 1 && SamePath(paths[0], practice_);
}

void Tour::JobStarted(int id, const Job& job)
{
    if (!IsPractice(job.inputs) || job.op != L"to.docx" || !flow_.Started(id)) return;
    error_.clear();
    Changed();
}

void Tour::JobChanged(const JobState& job)
{
    if (!active()) return;
    TourFlow::Result result;
    if (job.phase == JobState::Done) result = TourFlow::Result::Done;
    else if (job.phase == JobState::Failed) result = TourFlow::Result::Failed;
    else if (job.phase == JobState::Cancelled) result = TourFlow::Result::Cancelled;
    else return;
    if (!flow_.Finished(job.id, result)) return;
    output_ = job.out;
    error_ = job.phase == JobState::Cancelled ? L"The conversion was cancelled. Your original file is still safe." : job.error;
    if (flow_.step == Step::Success && output_.empty()) {
        flow_.step = Step::Failed;
        error_ = L"The conversion did not return a file. Please try again.";
    }
    Changed();
}

bool Tour::HasFile() const { return flow_.step == Step::PickUp || flow_.step == Step::Space; }

void Tour::Changed()
{
    bool compact = flow_.step == Step::Convert || flow_.step == Step::Choose || flow_.step == Step::Working;
    Layout(compact);
    if (onGuide) onGuide(flow_.step == Step::Choose ? L"to.docx" : nullptr, flow_.step == Step::Convert);
    dirty_ = true;
    RequestFrame();
    Log(L"tour: instruction %d", int(flow_.step));
}

void Tour::Poll()
{
    if (!active()) return;
    Step before = flow_.step;
    bool early = spaceEarly_;
    bool dragging = draggingFile_ || (sig_.dragging && sig_.dragging());
    bool open = sig_.wheelOpen && sig_.wheelOpen();
    flow_.Observe(dragging, open, sig_.converting && sig_.converting());
    // Space is checked only on the first instruction, never outside the tour.
    spaceEarly_ = flow_.step == Step::PickUp && (GetAsyncKeyState(VK_SPACE) & 0x8000);
    if (flow_.step != before) { clickedFile_ = false; Changed(); }
    else if (early != spaceEarly_) { dirty_ = true; RequestFrame(); }
    // Released early? The next instruction changes from "drop" to "click" without resetting progress.
    if (open) { dirty_ = true; RequestFrame(); }
    uint32_t token = token_;
    After(0.15, [this, token] { if (token == token_) Poll(); });
}

void Tour::Layout(bool compact)
{
    compact_ = compact;
    RECT wheel{};
    bool avoid = compact && sig_.wheelOpen && sig_.wheelOpen() && sig_.wheelBounds;
    if (avoid) wheel = sig_.wheelBounds();
    POINT at = avoid ? POINT{ (wheel.left + wheel.right) / 2, (wheel.top + wheel.bottom) / 2 } : home_;
    Mon mon = MonitorOf(at);
    scale_ = ScaleAt(at);
    double available = (mon.work.right - mon.work.left) / scale_;
    width_ = std::min(compact ? (available < 800 ? 280.0 : 360.0) : 540.0, available - 2 * kShadow - 16);
    height_ = compact ? 242 : (flow_.step == Step::Success && width_ < 500 ? 374 : 326);
    int w = int(std::lround((width_ + 2 * kShadow) * scale_));
    int h = int(std::lround((height_ + 2 * kShadow) * scale_));
    int gap = int(8 * scale_);
    int x = mon.work.left + gap, y = mon.work.top + (mon.work.bottom - mon.work.top - h) / 2;
    if (avoid) {
        POINT candidates[] = {
            { wheel.left - w - gap, (wheel.top + wheel.bottom - h) / 2 },
            { wheel.right + gap, (wheel.top + wheel.bottom - h) / 2 },
            { (wheel.left + wheel.right - w) / 2, wheel.top - h - gap },
            { (wheel.left + wheel.right - w) / 2, wheel.bottom + gap }
        };
        long long best = LLONG_MAX;
        for (POINT p : candidates) {
            p.x = std::clamp<LONG>(p.x, mon.work.left, std::max<LONG>(mon.work.left, mon.work.right - w));
            p.y = std::clamp<LONG>(p.y, mon.work.top, std::max<LONG>(mon.work.top, mon.work.bottom - h));
            long long overlap = std::max<LONG>(0, std::min<LONG>(p.x + w, wheel.right) - std::max(p.x, wheel.left)) *
                                (long long)std::max<LONG>(0, std::min<LONG>(p.y + h, wheel.bottom) - std::max(p.y, wheel.top));
            if (overlap < best) { best = overlap; x = p.x; y = p.y; }
        }
    }
    x = std::clamp(x, int(mon.work.left), std::max(int(mon.work.left), int(mon.work.right) - w));
    y = std::clamp(y, int(mon.work.top), std::max(int(mon.work.top), int(mon.work.bottom) - h));
    frame_ = { x, y, x + w, y + h };
    surf_.SetScale(scale_);
    surf_.Resize(w, h);
    SetWindowPos(hwnd_, HWND_TOPMOST, x, y, w, h, SWP_NOACTIVATE);
}

LRESULT CALLBACK Tour::WndProc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    if (m == WM_NCCREATE) SetWindowLongPtrW(h, GWLP_USERDATA, LONG_PTR(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams));
    auto* self = reinterpret_cast<Tour*>(GetWindowLongPtrW(h, GWLP_USERDATA));
    if (self && self->hwnd_ == h) return self->Handle(m, w, l);
    return DefWindowProcW(h, m, w, l);
}

int Tour::HitTest(double x, double y) const
{
    if (HasFile() && Inside(fileBox_, x, y)) return kFileHit;
    for (int i = 1; i <= 5; ++i) if (Inside(buttons_[i], x, y)) return i;
    return 0;
}

LRESULT Tour::Handle(UINT m, WPARAM w, LPARAM l)
{
    switch (m) {
        case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
        case WM_MOUSEMOVE: {
            if (!tracking_) { TRACKMOUSEEVENT t{ sizeof t, TME_LEAVE, hwnd_, 0 }; tracking_ = TrackMouseEvent(&t) != FALSE; }
            if (pressFile_) {
                POINT p = CursorPos();
                if (std::abs(p.x - pressAt_.x) > GetSystemMetrics(SM_CXDRAG) || std::abs(p.y - pressAt_.y) > GetSystemMetrics(SM_CYDRAG)) {
                    pressFile_ = false;
                    ReleaseCapture();
                    if (!draggingFile_) {
                        draggingFile_ = true;
                        DragFileAsync(practice_, hwnd_, kMsgDragDone);
                        Log(L"tour: practice file picked up");
                    }
                }
                return 0;
            }
            int hit = HitTest(GET_X_LPARAM(l) / scale_, GET_Y_LPARAM(l) / scale_);
            if (hover_ != hit) { hover_ = hit; dirty_ = true; RequestFrame(); }
            return 0;
        }
        case WM_MOUSELEAVE: tracking_ = false; hover_ = 0; dirty_ = true; RequestFrame(); return 0;
        case WM_SETCURSOR: SetCursor(LoadCursorW(nullptr, hover_ == kFileHit ? IDC_SIZEALL : hover_ ? IDC_HAND : IDC_ARROW)); return TRUE;
        case WM_LBUTTONDOWN:
            if (HitTest(GET_X_LPARAM(l) / scale_, GET_Y_LPARAM(l) / scale_) == kFileHit && !draggingFile_) {
                pressFile_ = true; pressAt_ = CursorPos(); SetCapture(hwnd_);
            }
            return 0;
        case WM_LBUTTONUP:
            if (pressFile_) {
                pressFile_ = false; ReleaseCapture(); clickedFile_ = true; dirty_ = true; RequestFrame();
            } else Activate(HitTest(GET_X_LPARAM(l) / scale_, GET_Y_LPARAM(l) / scale_));
            return 0;
        case WM_CAPTURECHANGED: pressFile_ = false; return 0;
        case kMsgDragDone:
            draggingFile_ = false;
            if (FAILED(HRESULT(w)) && active()) {
                flow_.step = Step::Failed;
                error_ = L"Could not pick up the practice file. Choose Show file and drag it from Explorer, or try again.";
                Changed();
            }
            dirty_ = true; RequestFrame();
            return 0;
        case WM_CLOSE: End(); return 0;
    }
    return DefWindowProcW(hwnd_, m, w, l);
}

void Tour::Activate(int hit)
{
    if (hit == 1) End();
    else if (hit == 2 && flow_.step == Step::Success) {
        auto result = INT_PTR(ShellExecuteW(nullptr, L"open", output_.c_str(), nullptr, nullptr, SW_SHOWNORMAL));
        resultOpened_ = result > 32;
        if (!resultOpened_) error_ = L"No app could open this Word file. Use Show file to find it.";
        dirty_ = true; RequestFrame();
    } else if (hit == 3) Reveal(flow_.step == Step::Success ? output_ : practice_);
    else if (hit == 4 && flow_.step == Step::Success) { End(); if (onChooseFiles) onChooseFiles(); }
    else if (hit == 5 && flow_.step == Step::Failed) {
        flow_.Reset(); error_.clear(); clickedFile_ = spaceEarly_ = false; Changed();
    }
}

wstring Tour::Title() const
{
    switch (flow_.step) {
        case Step::PickUp: return pdf_ ? L"Turn this PDF into a Word file" : L"Turn this text file into a Word file";
        case Step::Space: return L"Keep holding. Tap Space.";
        case Step::Convert: return L"Switch to Convert";
        case Step::Choose: return draggingFile_ || (sig_.dragging && sig_.dragging()) ? L"Drop the file on DOCX" : L"Click DOCX on the wheel";
        case Step::Working: return L"Creating your Word file…";
        case Step::Success: return L"Your Word file is ready";
        default: return L"Let's try that again";
    }
}

wstring Tour::Instruction() const
{
    bool dragging = draggingFile_ || (sig_.dragging && sig_.dragging());
    switch (flow_.step) {
        case Step::PickUp: return L"Hold the left mouse button on the file below. Drag it out of this card and keep holding.";
        case Step::Space: return L"With the mouse button still held, press Space once. The wheel opens beside your pointer.";
        case Step::Convert: return dragging ? L"Press Space once more to see the file formats. Keep holding the mouse button." : L"You can continue without dragging. Click the highlighted Convert tab.";
        case Step::Choose: return dragging ? L"Move onto the highlighted DOCX option, then release the mouse button." : L"DOCX is a Word document. Click the highlighted option to convert the practice file.";
        case Step::Working: return L"Wait for this practice conversion to finish. Your original file is kept.";
        case Step::Success: return L"You made a real document. Open it to check the text, or show it in its folder.";
        default: return error_.empty() ? L"The conversion did not finish. Your original file is kept." : error_;
    }
}

wstring Tour::Hint() const
{
    switch (flow_.step) {
        case Step::PickUp:
            if (spaceEarly_) return L"Pick up the file first, then press Space while holding it.";
            if (clickedFile_) return L"Hold and move the file, rather than clicking and releasing.";
            if (flow_.retry) return L"Nothing lost. Drag the file again to reopen the wheel.";
            return pdf_ ? L"A safe practice PDF is included. Your own files are not used." : L"Lite uses a text sample. The Full version also works with PDFs.";
        case Step::Space: return L"Keep the mouse button down until you reach DOCX.";
        case Step::Convert: return L"Tools edits a file. Convert saves it as another file type.";
        case Step::Choose: return L"DOCX = Word document. Your original stays unchanged.";
        case Step::Working: return L"The new file will be saved beside the practice document.";
        case Step::Success:
            if (!error_.empty()) return error_;
            return resultOpened_ ? L"Try your own file next: drag → Space → choose → release." : L"Drag → Space → Convert → DOCX. You can use the same steps with your files.";
        default: return L"Choose Try again, or Show file to drag it from Explorer.";
    }
}

void Tour::DrawFile(float x, float y, bool result)
{
    auto* rt = surf_.Target();
    const Theme& th = CurrentTheme();
    fileBox_ = RectF(x, y, 108, 112);
    auto tile = D2D1::RoundedRect(fileBox_, 10, 10);
    rt->FillRoundedRectangle(tile, surf_.Solid(th.button));
    rt->DrawRoundedRectangle(tile, surf_.Solid(hover_ == kFileHit ? th.accent : th.edge), hover_ == kFileHit ? 2 : 1);
    rt->FillRoundedRectangle(D2D1::RoundedRect(RectF(x + 34, y + 13, 40, 49), 4, 4), surf_.Solid(th.glass | 0xFF000000));
    DrawIcon(surf_, Icon::Form, D2D1::Point2F(x + 54, y + 38), 29, th.accent);
    const wchar_t* ext = result ? L"DOCX" : pdf_ ? L"PDF" : L"TXT";
    float tw = surf_.MeasureText(ext, 12, DWRITE_FONT_WEIGHT_SEMI_BOLD);
    surf_.DrawText(ext, 12, DWRITE_FONT_WEIGHT_SEMI_BOLD, RectF(x + 54 - tw / 2, y + 66, tw + 4, 19), th.text);
    const wchar_t* label = result ? L"Created by you" : draggingFile_ ? L"Holding file…" : L"Hold + drag";
    tw = surf_.MeasureText(label, 11, DWRITE_FONT_WEIGHT_NORMAL);
    surf_.DrawText(label, 11, DWRITE_FONT_WEIGHT_NORMAL, RectF(x + 54 - tw / 2, y + 88, tw + 4, 18), th.dim);
}

void Tour::DrawButton(int id, const wchar_t* text, bool primary)
{
    const Theme& th = CurrentTheme();
    auto box = buttons_[id];
    auto* rt = surf_.Target();
    rt->FillRoundedRectangle(D2D1::RoundedRect(box, 8, 8), surf_.Solid(primary ? th.accent : hover_ == id ? th.hub : th.button));
    if (hover_ == id) rt->DrawRoundedRectangle(D2D1::RoundedRect(box, 8, 8), surf_.Solid(th.accent), 1.5f);
    float tw = surf_.MeasureText(text, 12, DWRITE_FONT_WEIGHT_SEMI_BOLD);
    surf_.DrawText(text, 12, DWRITE_FONT_WEIGHT_SEMI_BOLD,
                   RectF((box.left + box.right - tw) / 2, box.top + 10, tw + 4, 20), primary ? th.accentText : th.text);
}

void Tour::Draw()
{
    dirty_ = false;
    if (!surf_.ready()) return;
    auto* rt = surf_.Begin();
    if (!rt) return;
    const Theme& th = CurrentTheme();
    float L = float(kShadow), T = float(kShadow), W = float(width_), H = float(height_);
    float x = L + kPad, textW = W - 2 * kPad;
    surf_.DrawShadow(RectF(L, T, W, H), 16, 16, 0, 5, th.shadow);
    rt->FillRoundedRectangle(D2D1::RoundedRect(RectF(L, T, W, H), 16, 16), surf_.Solid(th.glass | 0xFF000000));
    rt->DrawRoundedRectangle(D2D1::RoundedRect(RectF(L + .5, T + .5, W - 1, H - 1), 15.5f, 15.5f), surf_.Solid(th.edge), 1);

    int stage = flow_.step == Step::PickUp ? 0 : flow_.step == Step::Space ? 1 : flow_.step == Step::Convert ? 2 : 3;
    const wchar_t* stages[] = { L"1  Pick up", L"2  Space", L"3  Convert", L"4  Save" };
    if (compact_) {
        surf_.DrawText(stages[stage], 11.5f, DWRITE_FONT_WEIGHT_SEMI_BOLD, RectF(x, T + 18, textW, 20), th.accent);
    } else {
        for (int i = 0; i < 4; ++i) {
            float sx = x + i * (textW / 4);
            surf_.DrawText(stages[i], 11.5f, DWRITE_FONT_WEIGHT_SEMI_BOLD, RectF(sx, T + 18, textW / 4, 20), i == stage ? th.accent : th.dim);
            rt->FillRoundedRectangle(D2D1::RoundedRect(RectF(sx, T + 42, textW / 4 - 8, 3), 1.5f, 1.5f), surf_.Solid(i <= stage ? th.accent : th.sep));
        }
    }
    wstring title = Title(), instruction = Instruction(), hint = Hint();
    surf_.DrawWrapped(title.c_str(), compact_ ? 18 : 20, DWRITE_FONT_WEIGHT_SEMI_BOLD, RectF(x, T + 57, textW, 52), th.text);
    fileBox_ = {};
    for (auto& b : buttons_) b = {};
    float by = T + H - 58;
    buttons_[1] = RectF(x, by, 86, 36);
    if (HasFile() || flow_.step == Step::Success) {
        DrawFile(x, T + 114, flow_.step == Step::Success);
        float tx = x + 126, remaining = textW - 126;
        wstring name = FileName(flow_.step == Step::Success ? output_ : practice_);
        name = Ellipsize(surf_, name, 12.5f, DWRITE_FONT_WEIGHT_SEMI_BOLD, remaining);
        surf_.DrawText(name.c_str(), 12.5f, DWRITE_FONT_WEIGHT_SEMI_BOLD, RectF(tx, T + 112, remaining, 22), th.accent);
        surf_.DrawWrapped(instruction.c_str(), 13, DWRITE_FONT_WEIGHT_NORMAL, RectF(tx, T + 142, remaining, 64), th.text);
        if (flow_.step == Step::Success) {
            wstring where = Ellipsize(surf_, ParentDir(output_), 11.5f, DWRITE_FONT_WEIGHT_NORMAL, remaining);
            surf_.DrawText(where.c_str(), 11.5f, DWRITE_FONT_WEIGHT_NORMAL, RectF(tx, T + 211, remaining, 20), th.dim);
        }
        surf_.DrawWrapped(hint.c_str(), 12, DWRITE_FONT_WEIGHT_NORMAL, RectF(x, T + 237, textW, 30), th.dim);
    } else {
        surf_.DrawWrapped(instruction.c_str(), 13, DWRITE_FONT_WEIGHT_NORMAL, RectF(x, T + 111, textW, compact_ ? 58 : 100), th.text);
        if (!compact_) surf_.DrawWrapped(hint.c_str(), 12, DWRITE_FONT_WEIGHT_NORMAL, RectF(x, T + 225, textW, 36), th.dim);
    }
    if (flow_.step == Step::Success) {
        if (W < 500) {
            buttons_[2] = RectF(L + W - kPad - 111, by - 44, 111, 36);
            buttons_[3] = RectF(x, by - 44, 90, 36);
            buttons_[4] = RectF(L + W - kPad - 102, by, 102, 36);
        } else {
            buttons_[2] = RectF(L + W - kPad - 111, by, 111, 36);
            buttons_[3] = RectF(L + W - kPad - 209, by, 90, 36);
            buttons_[4] = RectF(L + W - kPad - 319, by, 102, 36);
        }
        DrawButton(2, L"Open Word file", true);
        DrawButton(3, L"Show file");
        DrawButton(4, L"Try your file");
    } else if (flow_.step == Step::Failed) {
        buttons_[5] = RectF(L + W - kPad - 102, by, 102, 36);
        buttons_[3] = RectF(L + W - kPad - 200, by, 90, 36);
        DrawButton(5, L"Try again", true);
        DrawButton(3, L"Show file");
    } else if (HasFile()) {
        buttons_[3] = RectF(L + W - kPad - 90, by, 90, 36);
        DrawButton(3, L"Show file");
    } else {
        const wchar_t* key = flow_.step == Step::Convert ? L"Space: next tab" : flow_.step == Step::Choose ? L"DOCX = Word" : L"Original kept";
        surf_.DrawText(key, 11.5f, DWRITE_FONT_WEIGHT_NORMAL, RectF(x + 100, by + 10, textW - 100, 30), th.dim);
    }
    DrawButton(1, flow_.step == Step::Success ? L"Done" : L"End tour");
    surf_.End();
    surf_.Present(hwnd_, frame_.left, frame_.top, BYTE(std::clamp(fade_.value, 0.0, 1.0) * 255));
    if (fade_.Active()) { dirty_ = true; RequestFrame(); }
}

}  // namespace rd
