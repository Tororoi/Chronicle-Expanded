#pragma once

namespace expanded {

// A homing turn, as the Crystal Ring's arrows and the Mardan Eins's fish turn: heading (a unit vector) swings degrees
// toward aim from at, wherever aim lies, by the part of the way to aim that lies across it, so a miss comes round
// again. Within that angle of aim, or with aim dead ahead or behind, it is left as it points. Whether it turned.
bool TurnToward(float *heading, const float *at, const float *aim, float degrees);

} // namespace expanded
