// Watch-only onboarding, using an annotated edit of the owner's screen recording.
#pragma once
#include "gfx.h"
#include "tutorial_clip.h"

namespace rd {
class Tour {
public:
    ~Tour();
    void Start();
    void End();
    bool active() const { return hwnd_ && IsWindowVisible(hwnd_); }
    bool dirty() const { return dirty_; }
    void Draw();
    std::function<void()> onFinished;
private:
    static LRESULT CALLBACK WndProc(HWND h, UINT m, WPARAM w, LPARAM l);
    LRESULT Handle(UINT m, WPARAM w, LPARAM l);
    bool Load();
    bool Decode(size_t index);
    void Seek(size_t index);
    void PlayPause();
    void Tick();
    void Layout();
    void Button(int id, const wchar_t* label, bool primary = false);
    int Hit(double x, double y) const;
    void Changed();

    HWND hwnd_ = nullptr;
    Surface surf_;
    TutorialClip clip_;
    std::vector<uint8_t> pixels_;
    Com<ID2D1Bitmap> bitmap_;
    RECT frame_{};
    D2D1_RECT_F video_{}, track_{}, buttons_[4]{};
    double scale_ = 1, width_ = 1008, height_ = 690, next_ = 0;
    size_t current_ = 0;
    bool dirty_ = false, playing_ = false, fresh_ = false, failed_ = false, tracking_ = false;
    int hover_ = 0, pressed_ = 0;
    uint32_t token_ = 0;
};
}  // namespace rd
