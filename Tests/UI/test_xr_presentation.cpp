/* RMG XR UI compatibility regressions. GPL-3.0-only. */
#include "UserInterface/XRPresentation.hpp"
#include <QApplication>
#include <iostream>
#include <stdexcept>

using namespace UserInterface::XRPresentation;

void require(bool value, const char* message)
{
    if (!value) throw std::runtime_error(message);
}

void nativeEnvironment(bool enabled)
{
    for (const char* name : {"RMG_XR_NATIVE_SBS_PROBE", "RMG_XR_DIRECT_EYES",
                             "RMG_XR_NATIVE_CAMERA"})
        qputenv(name, enabled ? "1" : "0");
}

int main(int argc, char** argv)
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication app(argc, argv);
    QComboBox modes;
    try
    {
        nativeEnvironment(false);
        qunsetenv("RMG_XR_DEVELOPER_MODE");
        require(!DeveloperToolsEnabled(), "Developer tools must default off");
        PopulateModes(&modes, 1);
        require(modes.count() == 2 && SelectedMode(&modes, 99) == 1,
                "Normal mode list must offer only Off and 2D screen");
        for (int saved : {2, 3, 4, 5, 6, 42})
        {
            PopulateModes(&modes, saved);
            require(modes.currentIndex() == -1 && SelectedMode(&modes, saved) == saved,
                    "Unrelated settings save must preserve a hidden/unknown mode");
        }
        PopulateModes(&modes, 6);
        modes.setCurrentIndex(modes.findData(1));
        require(SelectedMode(&modes, 6) == 1,
                "An explicit new selection must replace a hidden mode");

        nativeEnvironment(true);
        PopulateModes(&modes, 2);
        require(modes.count() == 3 && modes.currentText() == "Native VR (experimental)"
                && SelectedMode(&modes, 0) == 2, "Native VR must retain persisted value 2");
        qputenv("RMG_XR_NATIVE_CAMERA", "0");
        PopulateModes(&modes, 2);
        require(modes.findData(2) == -1, "Partial native configuration must not advertise Native VR");
        nativeEnvironment(true);
        qputenv("RMG_XR_DIRECT_EYES", "0");
        PopulateModes(&modes, 2);
        require(modes.findData(2) == -1, "Native VR requires the direct-eye path");

        for (const char* invalid : {"0", "true", "01", "10", ""})
        {
            qputenv("RMG_XR_DEVELOPER_MODE", invalid);
            require(!DeveloperToolsEnabled(), "Only explicit developer opt-in may expose diagnostics");
        }
        qputenv("RMG_XR_DEVELOPER_MODE", "1");
        nativeEnvironment(false);
        PopulateModes(&modes, 4);
        require(modes.count() == 7 && SelectedMode(&modes, 0) == 4,
                "Developer depth preview must keep its original saved value");
        for (int saved = 0; saved <= 6; ++saved)
        {
            PopulateModes(&modes, saved);
            require(SelectedMode(&modes, 99) == saved,
                    "All legacy developer mode values must round trip");
        }
        nativeEnvironment(true);
        PopulateModes(&modes, 2);
        require(modes.count() == 7 && modes.currentText() == "Native VR (experimental)",
                "Developer tools must not duplicate native mode value 2");

        qunsetenv("RMG_XR_DEVELOPER_MODE");
        PopulateModes(&modes, 6);
        require(modes.count() == 3 && SelectedMode(&modes, 6) == 6,
                "Returning to normal UI must preserve saved experimental modes");
        PopulateModes(&modes, 0);
        require(SelectedMode(&modes, 6) == 0, "Restoring default Off must remain explicit");
        std::cout << "PASS: normal/native/developer choices, legacy values 0..6, hidden settings preservation, explicit selection and default reset\n";
    }
    catch (const std::exception& error)
    {
        std::cerr << "FAIL: " << error.what() << '\n';
        return 1;
    }
}
