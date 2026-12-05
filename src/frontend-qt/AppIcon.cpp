#include "frontend-qt/AppIcon.h"

QIcon AppIcon::forPalette(const QPalette& palette)
{
    const bool dark = palette.color(QPalette::Window).lightness() < 128;
    return QIcon(dark ? ":/icons/nesktop-white.png" : ":/icons/nesktop-black.png");
}
