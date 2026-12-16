#pragma once
#include <cassert>
#include <cstring>

// Only the USB calls made by RMG-Input-GCA are simulated.
struct libusb_device_handle {};
constexpr int LIBUSB_SUCCESS = 0;
constexpr int LIBUSB_ERROR_NO_DEVICE = -4;
namespace fake_usb {
enum class Mode { Missing, DetachError, ClaimError, PollError, Timeout, Ready };
inline Mode mode = Mode::Missing;
inline libusb_device_handle device;
inline bool open = false, claimed = false;
inline int opens = 0, closes = 0;
}
inline int libusb_init(void*) { return 0; }
inline void libusb_exit(void*) { assert(!fake_usb::open); }
inline const char* libusb_error_name(int) { return "mock error"; }
inline libusb_device_handle* libusb_open_device_with_vid_pid(void*, int, int) {
    using namespace fake_usb;
    assert(!fake_usb::open);
    if (mode == Mode::Missing) return nullptr;
    ++opens;
    fake_usb::open = true;
    return &device;
}
inline int libusb_control_transfer(libusb_device_handle*, int, int, int, int, void*, int, int) { return 0; }
inline int libusb_kernel_driver_active(libusb_device_handle*, int) {
    return fake_usb::mode == fake_usb::Mode::DetachError;
}
inline int libusb_detach_kernel_driver(libusb_device_handle*, int) { return -1; }
inline int libusb_claim_interface(libusb_device_handle*, int) {
    if (fake_usb::mode == fake_usb::Mode::ClaimError) return -1;
    fake_usb::claimed = true;
    return 0;
}
inline int libusb_interrupt_transfer(libusb_device_handle*, int endpoint, unsigned char* data,
                                     int length, int* transferred, int) {
    using namespace fake_usb;
    assert(claimed);
    if (endpoint == 0x02) return mode == Mode::PollError ? -1 : 0;
    if (mode == Mode::Timeout) return -7;
    assert(endpoint == 0x81 && length == 37);
    std::memset(data, 0, length);
    for (int offset : {0, 9}) {
        data[offset+1] = 0x10;
        data[offset+2] = 1; // A
        data[offset+4] = data[offset+6] = data[offset+7] = 128;
        data[offset+5] = 255; // Up
    }
    *transferred = length;
    return 0;
}
inline int libusb_release_interface(libusb_device_handle*, int) {
    assert(fake_usb::claimed);
    fake_usb::claimed = false;
    return 0;
}
inline void libusb_close(libusb_device_handle*) {
    assert(fake_usb::open && !fake_usb::claimed);
    fake_usb::open = false;
    ++fake_usb::closes;
}
