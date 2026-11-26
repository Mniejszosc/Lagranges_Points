#ifndef STYLE_H
#define STYLE_H

#include <QFont>

namespace Style {
inline QFont getGlobalFont() {
    QFont font("Helvetica", 14);
    font.setItalic(true);
    font.setWeight(QFont::ExtraBold);
    return font;
}

inline QFont getButtonFont() {
    QFont font("Swiss", 15);
    font.setItalic(true);
    font.setBold(true);
    return font;
}

inline QFont getHeaderFont() {
    QFont font("Decorative", 32);
    font.setWeight(QFont::ExtraBold);
    return font;
}
}

#endif // STYLE_H