// Hands-on onboarding: drag a practice PDF, open the real wheel, and save a Word document.
// The coach reacts to that file and its job only. It never advances just because Next was clicked.
#pragma once
#include "anim.h"
#include "gfx.h"
#include "jobs.h"
#include "tour_flow.h"

namespace rd {

struct TourSignals {
    std::function<bool()> dragging;      // this practice file is being dragged
    std::function<bool()> wheelOpen;     // the real wheel holds this practice file
    std::function<bool()> converting;    // its Convert tab is selected
    std::function<RECT()> wheelBounds;   // screen pixels; keep the coach away from the drop targets
};

class Tour {
public:
    Tour() = default;
    ~Tour();
    void Start(TourSignals signals, const wstring& practice, bool pdf);
    void End();
    bool active() const { return hwnd_ && IsWindowVisible(hwnd_); }
    bool IsPractice(const std::vector<wstring>& paths) const;
    void JobStarted(int id, const Job& job);
    void JobChanged(const JobState& job);
    std::function<void()> onFinished;
    std::function<void(const wchar_t* id, bool convertTab)> onGuide;
    std::function<void()> onChooseFiles;

    bool dirty() const { return dirty_; }
    void Draw();

private:
    using Step = TourFlow::Step;

    static LRESULT CALLBACK WndProc(HWND h, UINT m, WPARAM w, LPARAM l);
    LRESULT Handle(UINT m, WPARAM w, LPARAM l);
    void Poll();
    void Changed();
    void Layout(bool compact);
    int HitTest(double x, double y) const;
    void Activate(int hit);
    void DrawFile(float x, float y, bool result);
    void DrawButton(int id, const wchar_t* text, bool primary = false);
    bool HasFile() const;
    wstring Title() const;
    wstring Instruction() const;
    wstring Hint() const;

    HWND hwnd_ = nullptr;
    Surface surf_;
    TourSignals sig_;
    TourFlow flow_;
    wstring practice_, output_, error_;
    bool pdf_ = true, compact_ = false, dirty_ = false, tracking_ = false;
    bool pressFile_ = false, draggingFile_ = false, clickedFile_ = false, spaceEarly_ = false;
    bool resultOpened_ = false;
    POINT pressAt_{}, home_{};
    RECT frame_{};
    D2D1_RECT_F fileBox_{}, buttons_[6]{};
    double scale_ = 1;
    double width_ = 540, height_ = 326;
    int hover_ = 0;
    uint32_t token_ = 0;
    Anim fade_;
};

}  // namespace rd
