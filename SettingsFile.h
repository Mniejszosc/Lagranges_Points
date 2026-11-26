#pragma once
// Zapis i odczyt ustawien do plikow binarnych (QDataStream).
// Uzytkownik sam wybiera nazwe i miejsce pliku (okno "Zapisz jako" / "Wczytaj"),
// wiec moze miec ile chce roznych ustawien. Rozszerzenie plikow: .lgp
// Zapisywane: wybrany jezyk + uklad cial ustawiony w oknie Settings.
//
// Dodatkowo przy kazdym udanym zapisie/wczytaniu program zapamietuje ostatnio uzyte
// ustawienia w pliku last.bin i wczytuje je automatycznie przy starcie.
#include <QString>
#include "SpaceModel.h"     // Preset
#include "Translations.h"   // Tr::Language

namespace SettingsFile {

QString dataDir();        // folder projektu (a gdy go nie ma: katalog danych aplikacji)
QString profilesDir();    // domyslny katalog zapisywanych plikow: <folder projektu>/profiles
QString lastPath();       // <folder projektu>/last.bin - ostatnio uzyte ustawienia (wczytywane przy starcie)

// Zwraca true, gdy zapis sie udal.
bool save(const QString& file, const Preset& custom, Tr::Language language);

// Zwraca true, gdy plik istnieje i jest poprawny. Przy false nic nie jest zmieniane.
bool load(const QString& file, Preset& custom, Tr::Language& language);

}  // namespace SettingsFile