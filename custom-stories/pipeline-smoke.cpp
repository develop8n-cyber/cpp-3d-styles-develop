// CI fixture only: verifies the custom-story renderer's native canvas, >6s frame clock and excerpt timeline contract.
// Do not use this abstract gradient as a production scene.
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <vector>

int main(int argc, char **argv) {
    if (argc != 6) return 2;
    const int width = std::atoi(argv[1]);
    const int height = std::atoi(argv[2]);
    const int first = std::atoi(argv[3]);
    const int count = std::atoi(argv[4]);
    const int total = std::atoi(argv[5]);
    if (width < 64 || height < 64 || first < 0 || count < 1 || total < 1 || first + count > total) return 3;

    std::vector<unsigned char> frame(static_cast<std::size_t>(width) * height * 3);
    for (int f = 0; f < count; ++f) {
        const float t = static_cast<float>(first + f) / 24.0f;
        const float cx = 0.5f + 0.22f * std::sin(t * 0.73f);
        const float cy = 0.50f + 0.18f * std::cos(t * 0.51f);
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                const float u = (static_cast<float>(x) + 0.5f) / static_cast<float>(width);
                const float v = (static_cast<float>(y) + 0.5f) / static_cast<float>(height);
                const float dx = u - cx;
                const float dy = v - cy;
                const float glow = std::exp(-220.0f * (dx * dx + dy * dy));
                const float grid = 0.5f + 0.5f * std::sin((u * 13.0f + v * 8.0f + t * 0.3f) * 3.14159265f);
                const std::size_t k = (static_cast<std::size_t>(y) * width + x) * 3;
                frame[k] = static_cast<unsigned char>(255.0f * std::clamp(0.025f + 0.16f * grid + 0.38f * glow, 0.0f, 1.0f));
                frame[k + 1] = static_cast<unsigned char>(255.0f * std::clamp(0.045f + 0.26f * grid + 0.62f * glow, 0.0f, 1.0f));
                frame[k + 2] = static_cast<unsigned char>(255.0f * std::clamp(0.10f + 0.36f * grid + 0.90f * glow, 0.0f, 1.0f));
            }
        }
        if (std::fwrite(frame.data(), 1, frame.size(), stdout) != frame.size()) return 4;
    }
    return 0;
}
