#include "expanded/weapons/homing.hpp"

#include <cmath>
#include <numbers>

namespace expanded {

bool TurnToward(float *heading, const float *at, const float *aim, float degrees) {
    const float angle = degrees * std::numbers::pi_v<float> / 180.0f;
    const float sine = std::sin(angle);
    const float cosine = std::cos(angle);
    float       to[3] = {aim[0] - at[0], aim[1] - at[1], aim[2] - at[2]};
    float       along = heading[0] * to[0] + heading[1] * to[1] + heading[2] * to[2];
    float       across[3] = {to[0] - along * heading[0], to[1] - along * heading[1], to[2] - along * heading[2]};
    float       gap = std::sqrt(across[0] * across[0] + across[1] * across[1] + across[2] * across[2]);
    if (gap == 0.0f || sine * along - cosine * gap >= 0.0f) {
        return false;
    }
    for (int i = 0; i < 3; i++) {
        heading[i] = heading[i] * cosine + across[i] / gap * sine;
    }
    return true;
}

} // namespace expanded
