#pragma once

#include <array>
#include <cstdint>
#include <vector>

namespace dc::game {
class CTexture;
} // namespace dc::game

namespace dc::render {
struct PortDecodedTexture;
} // namespace dc::render

namespace expanded {

// Glows in a colour of a feature's own, drawn as the torches' glow is: the floor's torch picture (lightling) recoloured
// as a radial gradient, built as the floor enters it.

enum class GlowLook {
    kGold,  // a pale gold core out to a deeper gold edge
    kBlue,  // a cyan core out to a deep blue edge
    kFire,  // a warm core out to a deep red-orange edge
    kRing,  // nothing at the core out to a deep red edge: a red ring
    kWhite, // a white core out to a cool white edge
    // The elements' (Fire's is kFire): a cyan core out to a deep blue, a pale yellow core out to a deep gold, a pale green
    // core out to a deep teal, a violet core out to a deep indigo; and none, a dim core out to a pale grey edge.
    kIce,
    kThunder,
    kWind,
    kHoly,
    kNoElement,
    kSerpent, // a periwinkle core out to a dull fuchsia edge (the Serpent Sword's snake)
    kThorn,   // a soft green core out to a dim deep green edge (the Thorn Armlet's)
    kPrickly, // a deep purple core out to a teal edge (Super Steve's Pricklys)
    kCount,
};

// The torch's straight-alpha RGBA (width x height) recoloured: each pixel keeps its alpha and its share of the peak
// luminance, its colour going from core at the centre to outer at the glow's edge.
std::vector<uint8_t> RecolourGlow(const uint8_t *rgba, int width, int height, std::array<int, 3> core, std::array<int, 3> outer);

// The texture of a look on this floor, or null before the floor entered the torch picture.
CTexture *GlowTexture(GlowLook look);

// Draws a look's glow as a steady disc diameter units across, centred nearer units from at toward the camera and facing
// it, added to what is behind it, tested against depth from pull units nearer still (so a weapon's own mesh does not
// cut it).
void DrawGlowDisc(GlowLook look, const float *at, float diameter, float pull, float nearer = 0.0f);

// A disc in a colour of its own (kWhite's glow drawn in red, green, blue, 0 to 255, in place of white) behind units past
// at along the line of sight to it, so that it shows centred on at wherever that is on the screen,
// tested against depth from pull units nearer.
void DrawGlowDiscBehind(std::array<std::uint8_t, 3> colour, const float *at, float diameter, float behind, float pull = 0.0f);

// Hook: the texture manager decoded a picture, before it creates it.
void GlowPictureEntered(const char *name, const PortDecodedTexture &decoded);

} // namespace expanded
