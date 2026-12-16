#pragma once
namespace rmgxr {
// The overscan intermediate belongs to the game. Only its final placement
// tracks the desktop, whereas direct presentation also uses drawable pixels.
template<class Window, class Offset, class Size>
void UpdateDesktopDestination(const Window& window, bool overscan,
    Offset& x, Offset& y, Size& drawingWidth, Size& width, Size& height)
{
    x = (window.getScreenWidth() - window.getWidth()) / 2;
    y = (window.getScreenHeight() - window.getHeight()) / 2;
    if (!overscan) {
        drawingWidth = window.getWidth();
        width = window.getScreenWidth();
        height = window.getScreenHeight() + window.getHeightOffset();
    }
}
}
