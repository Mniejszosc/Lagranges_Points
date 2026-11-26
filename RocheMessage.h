#pragma once
// Buduje komunikat o cialach lezacych za blisko srodka ukladu (granica Roche'a).
#include <QLocale>
#include <QString>
#include <QStringList>
#include <cmath>
#include <vector>
#include "SpaceModel.h"     // RocheViolation
#include "Translations.h"

// Zwykla liczba z odstepami (243 018 258), a dla ogromnych wartosci zapis naukowy (3.168e+28)
inline QString formatKm(double km) {
    const double rounded = std::ceil(km);
    if (rounded < 1e12) return QLocale().toString(qulonglong(rounded));
    return QString::number(rounded, 'e', 3);
}

inline QString rocheMessage(const std::vector<RocheViolation>& violations) {
    QStringList lines;
    for (const RocheViolation& v : violations) {
        lines << Tr::text(Tr::Key::RocheTooClose)
        .arg(QString::fromStdString(v.body))
            .arg(formatKm(v.minDistanceKm));
    }
    return lines.join("\n");
}