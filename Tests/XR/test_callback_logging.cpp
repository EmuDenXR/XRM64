#include "../../Source/RMG-Core/Callback.cpp"
#include <cassert>
#include <sstream>
#include <iostream>

// Encoding is unrelated to sink selection; retain its observable callback path.
std::string CoreConvertStringEncoding(std::string value, CoreStringEncoding) { return value; }

int main() {
    std::ostringstream stdoutLog;
    auto* previous = std::cout.rdbuf(stdoutLog.rdbuf());
    unsigned verbose = 0, info = 0, warnings = 0;
    CoreSetPrintDebugCallback(true);
    CoreAddCallbackMessage(CoreDebugMessageType::Verbose, "pending voice");
    CoreAddCallbackMessage(CoreDebugMessageType::Info, "pending info");
    CoreSetupCallbacks([&](CoreDebugMessageType type, std::string, std::string) {
        verbose += type == CoreDebugMessageType::Verbose;
        info += type == CoreDebugMessageType::Info;
        warnings += type == CoreDebugMessageType::Warning;
    }, [](CoreStateCallbackType, int) {});
    for (int i = 0; i < 50000; ++i)
        CoreAddCallbackMessage(CoreDebugMessageType::Verbose, "audio voice details");
    CoreAddCallbackMessage(CoreDebugMessageType::Warning, "warning retained");
    assert(verbose == 50001 && info == 1 && warnings == 1);
    assert(stdoutLog.str().find("voice") == std::string::npos);
    assert(stdoutLog.str().find("pending info") != std::string::npos);
    assert(stdoutLog.str().find("warning retained") != std::string::npos);
    CoreSetPrintVerboseDebugCallback(true);
    CoreAddCallbackMessage(CoreDebugMessageType::Verbose, "explicit verbose");
    assert(stdoutLog.str().find("explicit verbose") != std::string::npos);
    const auto before = stdoutLog.str();
    CoreSetPrintDebugCallback(false);
    CoreAddCallbackMessage(CoreDebugMessageType::Error, "stdout disabled");
    CoreAddCallbackMessage(CoreDebugMessageType::Verbose, "also disabled");
    assert(stdoutLog.str() == before);
    std::cout.rdbuf(previous);
    std::cout << "Callback logging PASS: verbose flood produces no default stdout; GUI callbacks, pending messages, warnings and explicit verbose opt-in preserved\n";
}
