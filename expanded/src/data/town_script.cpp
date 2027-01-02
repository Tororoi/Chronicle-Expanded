#include "expanded/data/town_script.hpp"

namespace expanded::town_script {

void Command(stb::Writer &w, int command, std::initializer_list<int> arguments) {
    w.PushInt(command);
    for (int argument : arguments) {
        w.PushInt(argument);
    }
    w.Ext(static_cast<int>(arguments.size()) + 1);
}

void End(stb::Writer &w) {
    w.PushInt(0);
    w.Return();
}

void SetLocal(stb::Writer &w, int local, const std::function<void()> &push) {
    w.PushAddress(local);
    push();
    w.Store();
    w.Pop();
}

void WaitFor(stb::Writer &w, int poll, bool done_when_set) {
    w.UseLocals(kGate + 1);
    int retry = w.Mark();
    w.PushInt(poll);
    w.PushAddress(kGate);
    w.Ext(2);
    w.PushLocal(kGate);
    int done = w.MarkForward();
    if (done_when_set) {
        w.JumpTrue(done);
    } else {
        w.JumpFalse(done);
    }
    w.Yield();
    w.Jump(retry);
    w.Place(done);
}

void WorldCoordinates(stb::Writer &w) {
    Command(w, kSetWorldCoord);
}

void CloseWindow(stb::Writer &w) {
    Command(w, kMesClose, {kWindow});
}

void ShowMessage(stb::Writer &w, int message, int pad) {
    w.UseLocals(pad + 1);
    Command(w, kSetMesShippo, {kWindow, 0});
    Command(w, kMesMake, {kWindow, message});
    Command(w, kSetMesPos, {kWindow, 8});
    Command(w, kSetMesAutoset, {kWindow, 0, 0, 0, 0});
    Command(w, kSetMesPos, {kWindow, 0});
    int loop = w.Mark();
    w.Yield();
    w.PushInt(kGetPadDown);
    w.PushAddress(pad);
    w.Ext(2);
    w.PushLocal(pad);
    w.PushInt(kPadCross);
    w.And();
    w.JumpFalse(loop);
    CloseWindow(w);
}

void FloatCommand(stb::Writer &w, int command, int chara, std::initializer_list<float> values) {
    w.PushInt(command);
    w.PushInt(chara);
    for (float value : values) {
        w.PushFloat(value);
    }
    w.Ext(static_cast<int>(values.size()) + 2);
}

} // namespace expanded::town_script
