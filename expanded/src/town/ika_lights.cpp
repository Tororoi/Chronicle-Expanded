#include "expanded/town/ika_lights.hpp"

#include "character.hpp"
#include "editloop3.hpp"
#include "frame.hpp"
#include "savedata.hpp"

namespace expanded {

void IkaLightsStep(CCharacter &model) {
    if (model.frame == nullptr || SaveData == nullptr) {
        return;
    }
    if (CFrame *lights = model.frame->SearchFrame(const_cast<char *>(kIkaLights))) {
        const bool lit = EdGetTime(SaveData->GetNowTime()) == ED_TIME_NIGHT;
        lights->attr.draw_on = lit ? 1 : 2; // CFrameAttr's: drawn, or not
        // Its light faded as the ground fades a character's (CCharacter::Step), at once and held there.
        model.fade_out = lit ? 1 : 0;
        model.fade[3] = kIkaLitSkin;
        model.fade[0] = lit ? kIkaLitSkin : 1.0f;
    }
}

} // namespace expanded
