// A bounded index into the bundled recording. Frames are small WebP rectangles.
#pragma once
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace rd {
class TutorialClip {
public:
    struct Frame {
        uint32_t x, y, w, h;
        std::span<const uint8_t> data;
    };
    uint32_t width = 0, height = 0, fps = 0;
    std::vector<Frame> frames;
    void Clear() { width = height = fps = 0; frames.clear(); }
    double duration() const { return fps ? double(frames.size()) / fps : 0; }
    bool Full(size_t i) const {
        const auto& f = frames[i];
        return f.x == 0 && f.y == 0 && f.w == width && f.h == height;
    }
    size_t KeyFrame(size_t i) const {
        while (i && !Full(i)) --i;
        return i;
    }
    bool Load(std::span<const uint8_t> bytes)
    {
        Clear();
        auto fail = [this] { Clear(); return false; };
        constexpr uint8_t magic[] = { 'R','D','C','L','I','P','1',0 };
        if (bytes.size() < 24) return false;
        for (int i = 0; i < 8; ++i) if (bytes[i] != magic[i]) return false;
        size_t at = 8;
        auto read = [&] {
            uint32_t n = 0;
            for (int i = 0; i < 4; ++i) n |= uint32_t(bytes[at++]) << (8 * i);
            return n;
        };
        width = read(); height = read(); fps = read();
        uint32_t count = read();
        if (!width || width > 1280 || !height || height > 720 || !fps || fps > 30 || !count || count > 1800) return fail();
        for (uint32_t i = 0; i < count; ++i) {
            if (bytes.size() - at < 20) return fail();
            Frame f{ read(), read(), read(), read(), {} };
            uint32_t size = read();
            if (f.x > width || f.y > height || f.w > width - f.x || f.h > height - f.y || size > bytes.size() - at) return fail();
            if (size ? !f.w || !f.h : f.x || f.y || f.w || f.h) return fail();
            f.data = bytes.subspan(at, size);
            frames.push_back(f);
            at += size;
        }
        if (at != bytes.size() || !Full(0)) return fail();
        return true;
    }
};
}  // namespace rd
