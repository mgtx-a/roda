#include "../src/tutorial_clip.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <webp/decode.h>
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

int main(int argc, char** argv)
{
    std::ifstream file("res/tutorial.rdv", std::ios::binary);
    std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(file)), {});
    rd::TutorialClip clip;
    assert(clip.Load(bytes));
    assert(clip.width == 960 && clip.height == 540 && clip.fps == 12);
    assert(clip.duration() == 26 && clip.frames.size() == 312);
    for (size_t i = 0; i < clip.frames.size(); ++i) {
        assert(clip.KeyFrame(i) <= i);
        assert(clip.Full(clip.KeyFrame(i)));
    }
    // Use the same decoder and strided canvas as the native player, including edge rectangles.
    size_t canvasSize = size_t(clip.width) * clip.height * 4;
    std::vector<uint8_t> canvas(canvasSize + 64, 0xA5);
    for (const auto& f : clip.frames) {
        if (f.data.empty()) continue;
        int w = 0, h = 0;
        assert(WebPGetInfo(f.data.data(), f.data.size(), &w, &h));
        assert(w == int(f.w) && h == int(f.h));
        size_t offset = (size_t(f.y) * clip.width + f.x) * 4;
        assert(WebPDecodeBGRAInto(f.data.data(), f.data.size(), canvas.data() + offset, canvasSize - offset, clip.width * 4));
        for (size_t j = canvasSize; j < canvas.size(); ++j) assert(canvas[j] == 0xA5);
    }
    for (size_t n : { size_t(0), size_t(7), size_t(23), size_t(24), size_t(43), size_t(44), bytes.size() - 1 }) {
        assert(!clip.Load(std::span(bytes).first(n)));
        assert(clip.frames.empty());
    }
    for (size_t offset : { size_t(0), size_t(8), size_t(12), size_t(16), size_t(20), size_t(24), size_t(28), size_t(32), size_t(36), size_t(40) }) {
        auto broken = bytes;
        for (size_t i = offset; i < offset + 4; ++i) broken[i] = 255;
        assert(!clip.Load(broken));
        assert(clip.frames.empty());
    }
    auto trailing = bytes;
    trailing.push_back(0);
    assert(!clip.Load(trailing));
    assert(clip.Load(bytes)); // a failed load must not poison a later replay
    for (int i = 1; i < argc; ++i) {
        // Read resources without starting an app or changing its settings.
        HMODULE module = LoadLibraryExA(argv[i], nullptr, LOAD_LIBRARY_AS_DATAFILE | LOAD_LIBRARY_AS_IMAGE_RESOURCE);
        assert(module);
        HRSRC resource = FindResourceW(module, L"TUTORIAL_CLIP", MAKEINTRESOURCEW(10));
        assert(resource && SizeofResource(module, resource) == bytes.size());
        const auto* embedded = static_cast<const uint8_t*>(LockResource(LoadResource(module, resource)));
        assert(embedded && std::equal(bytes.begin(), bytes.end(), embedded));
        assert(clip.Load({ embedded, bytes.size() }));
        clip.Clear();
        FreeLibrary(module);
    }
    std::puts("Tutorial clip: 312 frames decoded; bounds, truncation, key frames and reload passed.");
}
