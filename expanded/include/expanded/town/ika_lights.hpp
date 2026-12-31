#pragma once

namespace dc::game {
class CCharacter;
} // namespace dc::game

namespace expanded {

// The Ika, a firefly squid, lights up at night: its pack has its lights as a part of their own over its skin, unlit and
// added to it, which is hidden as the pack loads.
inline constexpr const char *kIkaLights = "lights";

// The share of the light its skin takes while they are on, for them to stand out blue on it.
inline constexpr float kIkaLitSkin = 0.5f;

// Shows them on model, an Ika's, by the save's clock at night and at no other time; nothing on a model without them.
void IkaLightsStep(dc::game::CCharacter &model);

} // namespace expanded
