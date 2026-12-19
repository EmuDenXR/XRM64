#pragma once
#include <windows.h>
#include <cstdint>

namespace rmgxr::async_xr {

// The render thread owns the hidden window for its entire lifetime. The
// presenter only makes its context current and releases it before joining.
// Textures and sync objects are shared. Each context needs its own FBOs.
class SharedContext {
    using MakeCurrent = BOOL (WINAPI *)(HDC, HGLRC);
    using GetCurrent = HGLRC (WINAPI *)();
    using DeleteContext = BOOL (WINAPI *)(HGLRC);
    using CreateAttribs = HGLRC (WINAPI *)(HDC, HGLRC, const int*);
    using GetInteger = void (WINAPI *)(unsigned, int*);

    HWND window_ = nullptr;
    HDC dc_ = nullptr, sourceDc_ = nullptr;
    HGLRC rc_ = nullptr, sourceRc_ = nullptr;
    MakeCurrent makeCurrent_ = nullptr;
    GetCurrent current_ = nullptr;
    DeleteContext delete_ = nullptr;

    // Qt loads desktop GL dynamically. Use the same modules as the active
    // context without introducing a static opengl32 or gdi32 dependency.
    template<class T> static T Proc(HMODULE library, const char* name) {
        return reinterpret_cast<T>(::GetProcAddress(library, name));
    }
    static ATOM WindowClass() {
        static const ATOM atom = [] {
            WNDCLASSW wc{};
            wc.style = CS_OWNDC;
            wc.lpfnWndProc = ::DefWindowProcW;
            wc.hInstance = ::GetModuleHandleW(nullptr);
            wc.lpszClassName = L"XRM64.OpenXR.Presenter";
            return ::RegisterClassW(&wc);
        }();
        return atom;
    }

public:
    SharedContext() = default;
    SharedContext(const SharedContext&) = delete;
    SharedContext& operator=(const SharedContext&) = delete;
    ~SharedContext() { Destroy(); }

    HDC Dc() const { return dc_; }
    HGLRC Rc() const { return rc_; }
    bool Bind() const { return rc_ && makeCurrent_(dc_, rc_) != FALSE; }
    bool Restore() const { return sourceRc_ && makeCurrent_(sourceDc_, sourceRc_) != FALSE; }
    void Unbind() const {
        if (rc_ && current_() == rc_) makeCurrent_(nullptr, nullptr);
    }

    bool Create(HDC sourceDc, HGLRC sourceRC) {
        if (window_ || !sourceDc || !sourceRC) return false;
        const HMODULE ogl = ::GetModuleHandleW(L"opengl32.dll");
        const HMODULE gdi = ::GetModuleHandleW(L"gdi32.dll");
        if (!ogl || !gdi) return false;
        makeCurrent_ = Proc<MakeCurrent>(ogl, "wglMakeCurrent");
        current_ = Proc<GetCurrent>(ogl, "wglGetCurrentContext");
        delete_ = Proc<DeleteContext>(ogl, "wglDeleteContext");
        const auto currentDc = Proc<HDC (WINAPI *)()>(ogl, "wglGetCurrentDC");
        const auto wglProc = Proc<PROC (WINAPI *)(LPCSTR)>(ogl, "wglGetProcAddress");
        const auto get = Proc<GetInteger>(ogl, "glGetIntegerv");
        const auto format = Proc<decltype(&::GetPixelFormat)>(gdi, "GetPixelFormat");
        const auto describe = Proc<decltype(&::DescribePixelFormat)>(gdi, "DescribePixelFormat");
        const auto set = Proc<decltype(&::SetPixelFormat)>(gdi, "SetPixelFormat");
        if (!makeCurrent_ || !current_ || !delete_ || !currentDc || !wglProc ||
            !get || !format || !describe || !set || current_() != sourceRC) return false;

        const HDC bound = currentDc();
        const int pf = format(sourceDc);
        PIXELFORMATDESCRIPTOR pfd{};
        if (!bound || !pf || format(bound) != pf ||
            !describe(sourceDc, pf, sizeof(pfd), &pfd)) return false;

        const auto proc = wglProc("wglCreateContextAttribsARB");
        const auto address = reinterpret_cast<std::uintptr_t>(proc);
        if (address <= 3 || address == ~std::uintptr_t{0}) return false;
        const auto create = reinterpret_cast<CreateAttribs>(proc);
        // Query the driver's actual context, which may be newer than the
        // requested Qt surface. Constants are local to avoid GL header clashes.
        int major = 0, minor = 0, profile = 0;
        get(0x821B, &major); // GL_MAJOR_VERSION
        get(0x821C, &minor); // GL_MINOR_VERSION
        if (major < 3 || (major == 3 && minor < 2)) return false;
        get(0x9126, &profile); // GL_CONTEXT_PROFILE_MASK
        // Legacy wglCreateContext on NVIDIA can expose GL 4.6 with no
        // explicit profile bit. Its entry points are compatibility GL.
        if (profile == 0) profile = 2;
        if (profile != 1 && profile != 2) return false;
        const int attributes[] = {
            0x2091, major,   // WGL_CONTEXT_MAJOR_VERSION_ARB
            0x2092, minor,   // WGL_CONTEXT_MINOR_VERSION_ARB
            0x9126, profile, // WGL_CONTEXT_PROFILE_MASK_ARB
            0
        };
        const ATOM atom = WindowClass();
        if (!atom) return false;
        RECT rect{};
        if (const HWND source = ::WindowFromDC(bound)) ::GetWindowRect(source, &rect);
        window_ = ::CreateWindowExW(WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW,
            MAKEINTRESOURCEW(atom), L"", WS_POPUP, rect.left, rect.top, 1, 1,
            nullptr, nullptr, ::GetModuleHandleW(nullptr), nullptr);
        if (!window_) return false;
        dc_ = ::GetDC(window_);
        if (!dc_ || !set(dc_, pf, &pfd) || format(dc_) != pf ||
            !(rc_ = create(dc_, sourceRC, attributes))) {
            Destroy();
            return false;
        }
        sourceDc_ = bound;
        sourceRc_ = sourceRC;
        return true;
    }

    // Owner only, after the worker unbound the context and terminated.
    void Destroy() {
        if (rc_) {
            Unbind();
            delete_(rc_);
            rc_ = nullptr;
        }
        if (dc_) ::ReleaseDC(window_, dc_);
        if (window_) ::DestroyWindow(window_);
        window_ = nullptr;
        dc_ = sourceDc_ = nullptr;
        sourceRc_ = nullptr;
    }
};

} // namespace rmgxr::async_xr
