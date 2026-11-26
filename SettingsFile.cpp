#include "SettingsFile.h"

#include <QDataStream>
#include <QDir>
#include <QFile>
#include <QSaveFile>
#include <QStandardPaths>

namespace {
constexpr quint32 kMagic = 0x4C475054;   // "LGPT" - rozpoznaje, ze to nasz plik
constexpr quint32 kVersion = 1;          // zwieksz, gdy zmienisz format pliku
constexpr qint32 kMaxBodies = 64;

void configure(QDataStream& s) {
    s.setVersion(QDataStream::Qt_6_0);
    s.setFloatingPointPrecision(QDataStream::DoublePrecision);
}
}

namespace SettingsFile {

QString dataDir() {
    // Najpierw folder projektu (sciezka wkompilowana przez CMake). Jesli go nie ma
    // (np. program skopiowany na inny komputer), uzywamy katalogu danych aplikacji.
#ifdef LAGRANGE_PROJECT_DIR
    const QString projectDir = QString::fromUtf8(LAGRANGE_PROJECT_DIR);
    if (QDir(projectDir).exists()) return projectDir;
#endif
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dir);
    return dir;
}

QString profilesDir() {
    const QString dir = dataDir() + "/profiles";
    QDir().mkpath(dir);
    return dir;
}

QString lastPath() {
    return dataDir() + "/last.bin";
}

bool save(const QString& file, const Preset& custom, Tr::Language language) {
    QSaveFile out_file(file);   // zapis atomowy: stary plik nie zostanie uszkodzony przy bledzie
    if (!out_file.open(QIODevice::WriteOnly)) return false;

    QDataStream out(&out_file);
    configure(out);
    out << kMagic << kVersion << qint32(language) << qint32(custom.bodies.size());
    for (const BodyConfig& b : custom.bodies) {
        out << QString::fromStdString(b.name) << b.mass << b.distanceKm
            << double(b.color.r) << double(b.color.g) << double(b.color.b);
    }
    if (out.status() != QDataStream::Ok) return false;
    return out_file.commit();
}

bool load(const QString& file, Preset& custom, Tr::Language& language) {
    QFile in_file(file);
    if (!in_file.open(QIODevice::ReadOnly)) return false;   // brak pliku

    QDataStream in(&in_file);
    configure(in);

    quint32 magic = 0, version = 0;
    qint32 lang = 0, count = 0;
    in >> magic >> version;
    if (in.status() != QDataStream::Ok || magic != kMagic || version != kVersion) return false;
    in >> lang >> count;
    if (in.status() != QDataStream::Ok || lang < 0 || lang > 2 || count < 0 || count > kMaxBodies)
        return false;

    std::vector<BodyConfig> bodies;
    for (qint32 i = 0; i < count; ++i) {
        QString name;
        double mass = 0, dist = 0, r = 0, g = 0, b = 0;
        in >> name >> mass >> dist >> r >> g >> b;
        if (in.status() != QDataStream::Ok || !(mass > 0) || dist < 0) return false;
        bodies.push_back({name.toStdString(), mass, dist, glm::vec3(float(r), float(g), float(b))});
    }

    custom.name = "custom";
    custom.bodies = bodies;
    language = Tr::Language(lang);
    return true;
}

}  // namespace SettingsFile