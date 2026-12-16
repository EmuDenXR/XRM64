#define NOMINMAX
#define RMG_XR
#define MAINDIALOG_HPP
class QWidget;
namespace UserInterface {
struct MainDialog { explicit MainDialog(QWidget*) {} void exec() {} };
}
#include "../../Source/RMG-Input-GCA/main.cpp"
#include "../../Source/RMG-Core/XRInput.cpp"
#include <iostream>

static bool netplay = false;
static bool quest = false;
bool CoreHasInitNetplay() { return netplay; }
bool CoreSettingsGetBoolValue(SettingsID id) {
    return id == SettingsID::GUI_XR_QuestControllers && quest;
}
int CoreSettingsGetIntValue(SettingsID id) {
    return id == SettingsID::GCAInput_Sensitivity ? 100 : 0;
}

int main() {
    using fake_usb::Mode;
    CONTROL ports[4]{};
    BUTTONS keys{};
    assert(PluginStartup(nullptr, nullptr, nullptr) == M64ERR_SUCCESS);
    for (auto mode : {Mode::DetachError, Mode::ClaimError, Mode::PollError, Mode::Timeout}) {
        fake_usb::mode = mode;
        const auto start = std::chrono::steady_clock::now();
        InitiateControllers({ports});
        assert(std::chrono::steady_clock::now() - start < std::chrono::seconds(4));
        assert(!ports[0].Present && !l_PollThread.joinable() && !fake_usb::open);
        RomClosed();
        assert(fake_usb::opens == fake_usb::closes);
    }

    // Without an adapter, local Touch input still uses the shared P1 bridge.
    fake_usb::mode = Mode::Missing;
    quest = true;
    InitiateControllers({ports});
    assert(ports[0].Present && !ports[1].Present);
    CoreXRInputPublish({true, 64, 0, 60});
    CoreXRInputSetCameraBasis(true, 0, 1, -1, 0);
    GetKeys(0, &keys);
    assert(keys.B_BUTTON && keys.X_AXIS == 60 && !keys.Y_AXIS);
    CoreXRInputSetEnabled(false);
    GetKeys(0, &keys);
    assert(!ports[0].Present && !keys.Value);
    RomClosed();

    // Only local P1 follows the tabletop, including when Quest input is off.
    quest = false;
    fake_usb::mode = Mode::Ready;
    InitiateControllers({ports});
    CoreXRInputSetCameraBasis(true, 0, 1, -1, 0);
    GetKeys(0, &keys);
    assert(ports[0].Present && keys.A_BUTTON && keys.X_AXIS == 85 && !keys.Y_AXIS);
    GetKeys(1, &keys);
    assert(ports[1].Present && keys.A_BUTTON && !keys.X_AXIS && keys.Y_AXIS == 85);
    l_Settings.SensitivityValue = 2;
    GetKeys(0, &keys);
    assert(keys.X_AXIS == 85 && !keys.Y_AXIS); // 170 would wrap before the orientation map.
    CoreXRInputSetEnabled(true);
    CoreXRInputPublish({true, 64, 0, 0});
    GetKeys(0, &keys);
    assert(keys.A_BUTTON && keys.B_BUTTON && keys.X_AXIS == 85 && !keys.Y_AXIS);
    netplay = true;
    GetKeys(0, &keys);
    assert(keys.A_BUTTON && !keys.B_BUTTON && !keys.X_AXIS && keys.Y_AXIS == 85);
    InitiateControllers({ports}); // Re-open while the previous worker is still running.
    assert(PluginShutdown() == M64ERR_SUCCESS);
    assert(!l_PollThread.joinable() && !fake_usb::open && fake_usb::opens == fake_usb::closes);
    std::cout << "GameCube adapter mock PASS: init failures, timeout, Quest fallback, rotation, P2, netplay and shutdown.\n";
}
