#include "expanded/data/added_fish_models.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <span>

#include "expanded/data/added_fish_packs.hpp"
#include "expanded/data/chr_pack.hpp"
#include "expanded/data/model_parts.hpp"

namespace expanded {

namespace {

DataBuild AsItIs(const char *name, const char *file, std::span<const unsigned char> pack) {
    return DataBuild::FromSources(name, file, {}, [pack](const std::vector<Bytes> &) { return Bytes(pack.begin(), pack.end()); });
}

// The eye: kEyeBox texels square, its corner on the Hamahama's sheet and on the Flap Flap's, and on the Flap Flap's the
// ball's middle and radius in it.
constexpr int   kSheet = 256, kEyeBox = 64;
constexpr int   kFromX = 16, kFromY = 16, kToX = 126, kToY = 170;
constexpr float kBallX = 32.0f, kBallY = 31.5f, kBallRadius = 26.2f;

// A fish pack's sheet: its .img bank, where the one picture in it starts, and that picture.
struct Sheet {
    Bytes         bank;
    std::size_t   tim = 0;
    tim8::Picture picture;

    static Sheet Of(const ChrPack &pack, const char *img) {
        Sheet sheet{.bank = pack.Require(img).Payload()};
        sheet.tim = Get32(sheet.bank, 0x30);
        sheet.picture = tim8::Read(Slice(sheet.bank, sheet.tim, sheet.bank.size() - std::min(sheet.tim, sheet.bank.size()), "a fish's sheet"), true);
        if (sheet.picture.width != kSheet || sheet.picture.height != kSheet || sheet.picture.clut.size() != 256 * 4) {
            Bad("a fish's sheet is not 256 by 256 in 256 colours");
        }
        return sheet;
    }

    std::size_t PixelsAt() const { return tim + tim8::kPicture + Get16(bank, tim + tim8::kPicture + tim8::kHeaderSize); }
};

} // namespace

Bytes WithHamahamaEye(std::span<const unsigned char> flap_flap, std::span<const unsigned char> hamahama) {
    ChrPack     pack = ChrPack::Parse(flap_flap);
    Sheet       to = Sheet::Of(pack, "f21a.img");
    const Sheet from = Sheet::Of(ChrPack::Parse(hamahama), "f14a.img");

    std::array<int, 256> slots; // each of the Hamahama's colours: its place among the free ones
    slots.fill(-1);
    int used = 256 - kEyeColours;
    for (int y = 0; y < kEyeBox; y++) {
        for (int x = 0; x < kEyeBox; x++) {
            const float dx = static_cast<float>(x) + 0.5f - kBallX, dy = static_cast<float>(y) + 0.5f - kBallY;
            if (dx * dx + dy * dy > kBallRadius * kBallRadius) {
                continue;
            }
            const int colour = from.picture.pixels[(kFromY + kEyeBox - 1 - y) * kSheet + kFromX + kEyeBox - 1 - x];
            if (slots[colour] < 0) {
                if (used == 256) {
                    Bad("the Hamahama's eye has too many colours");
                }
                slots[colour] = used++;
                std::copy_n(from.picture.clut.begin() + tim8::Csm1(colour) * 4, 4, to.picture.clut.begin() + tim8::Csm1(slots[colour]) * 4);
            }
            to.picture.pixels[(kToY + y) * kSheet + kToX + x] = static_cast<unsigned char>(slots[colour]);
        }
    }
    const Bytes blocks = tim8::Swizzle(to.picture.pixels, kSheet, kSheet);
    auto        at = to.bank.begin() + static_cast<std::ptrdiff_t>(to.PixelsAt());
    std::ranges::copy(to.picture.clut, std::ranges::copy(blocks, at).out);
    pack.Require("f21a.img").ReplacePayload(to.bank);
    return pack.Rebuild();
}

std::vector<DataBuild> AddedFishBuilds() {
    return {AsItIs("manbo", kManboFile, kManboPack), AsItIs("opah", kOpahFile, kOpahPack),
            DataBuild::FromSources("flap flap", kFlapFlapFile, {kHamahamaModel},
                                   [](const std::vector<Bytes> &disc) { return WithHamahamaEye(kFlapFlapPack, disc[0]); }),
            AsItIs("pupfish", kPupfishFile, kPupfishPack), AsItIs("ika", kIkaFile, kIkaPack), AsItIs("tuna", kTunaFile, kTunaPack),
            AsItIs("moon ray", kMoonRayFile, kMoonRayPack)};
}

} // namespace expanded
