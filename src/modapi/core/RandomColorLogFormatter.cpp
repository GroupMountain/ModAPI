#include "modapi/core/RandomColorLogFormatter.h"
#include <fmt/color.h>
#include <ll/api/utils/StringUtils.h>

namespace modapi::inline core {
namespace {
std::string gradientText(std::string_view text, mce::Color start, mce::Color end) {
    auto const  isStart = [](unsigned char ch) { return (ch & 0xc0) != 0x80; };
    auto const  count   = std::ranges::count_if(text, isStart);
    auto const  first   = fmt::rgb(start.toARGB() & 0x00ffffff);
    auto const  last    = fmt::rgb(end.toARGB() & 0x00ffffff);
    std::string result;
    for (std::size_t offset = 0, index = 0; offset < text.size(); ++index) {
        auto next = offset + 1;
        while (next < text.size() && !isStart(text[next])) ++next;
        auto const ratio   = count > 1 ? static_cast<double>(index) / (count - 1) : 0.0;
        auto const channel = [ratio](unsigned char a, unsigned char b) {
            return static_cast<unsigned char>(a + (b - a) * ratio);
        };
        auto const color  = fmt::rgb(channel(first.r, last.r), channel(first.g, last.g), channel(first.b, last.b));
        result           += fmt::format(fmt::fg(color), "{}", text.substr(offset, next - offset));
        offset            = next;
    }
    return result;
}
} // namespace

void RandomColorLogFormatter::format(ll::io::LogMessageView const& view, std::string& buffer) const noexcept {
    if (view.lvl != ll::io::LogLevel::Info) return PatternFormatter::format(view, buffer);

    mce::Color start, end;
    do {
        start = generateRandomBrightColor();
        end   = generateRandomBrightColor();
    } while (start.distanceTo(end) < 35.0);

    ll::string_utils::splitByPattern(
        [&](std::string_view line) -> bool {
            PatternFormatter::format(
                ll::io::LogMessageView{
                    gradientText(std::string{line}, start, end),
                    gradientText(std::string{view.tit}, end, start),
                    view.lvl,
                    view.tm
                },
                buffer
            );
            return true;
        },
        view.msg,
        "\n",
        true
    );
}

mce::Color RandomColorLogFormatter::hslToRgb(double h, double s, double l) const noexcept {
    h = fmod(fmod(h, 360.0) + 360.0, 360.0);

    auto c = (1.0 - fabs(2.0 * l - 1.0)) * s;
    auto x = c * (1.0 - fabs(fmod(h / 60.0, 2.0) - 1.0));
    auto m = l - c / 2.0;

    struct {
        double r, g, b;
    } cases[6] = {
        {c, x, 0}, // 0-59度
        {x, c, 0}, // 60-119度
        {0, c, x}, // 120-179度
        {0, x, c}, // 180-239度
        {x, 0, c}, // 240-299度
        {c, 0, x}  // 300-359度
    };

    auto h_prime = static_cast<int>(h / 60.0) % 6;
    h_prime      = h_prime < 0 ? h_prime + 6 : h_prime;

    return {
        std::clamp(static_cast<int>((cases[h_prime].r + m) * 255.0), 0, 255),
        std::clamp(static_cast<int>((cases[h_prime].g + m) * 255.0), 0, 255),
        std::clamp(static_cast<int>((cases[h_prime].b + m) * 255.0), 0, 255)
    };
}
mce::Color RandomColorLogFormatter::generateRandomBrightColor() const noexcept {
    std::random_device rd;
    std::mt19937       gen(rd());
    return hslToRgb(
        std::uniform_real_distribution<double>(0.0, 360.0)(gen),
        std::uniform_real_distribution<double>(0.7, 1.0)(gen),
        std::uniform_real_distribution<double>(0.7, 0.85)(gen)
    );
}

} // namespace modapi::inline core