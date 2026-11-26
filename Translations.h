#pragma once
// Prosty system tlumaczen (polski / angielski / niemiecki) bez plikow .ts.
// Uzycie:   Tr::text(Tr::Key::Apply)
// Zmiana:   Tr::Manager::instance().setLanguage(Tr::Language::German);
// Kazde okno laczy sie z sygnalem languageChanged() i odswieza swoje napisy.
#include <QObject>
#include <QString>

namespace Tr {

enum class Language { Polish = 0, English = 1, German = 2 };

// UWAGA: kolejnosc musi byc taka sama jak wiersze tabeli w Translations.cpp
enum class Key {
    MainStart, MainSettings, Exit,
    SettingsTitle, LanguageLabel, BodyCount, ColName, ColMass, ColDistance, CenterLabel, Apply,
    ErrorTitle, ErrMass, ErrDistance, CenterChanged, Applied, TooLight, BodyName,
    DefaultBody1, DefaultBody2, CustomPreset,
    SystemLabel, HelpText,
    InfoCenter, InfoStable, InfoUnstable, StatusFormat, StatusPaused,
    PresetSunEarth, PresetEarthMoon, PresetSunJupiter, PresetSunEarthJupiter, PresetBigPlanet,
    Save, Load, SavedToFile, SaveFailed, LoadedOk, LoadFailed, InfoTitle,
    SaveDialogTitle, LoadDialogTitle, FileFilter, RocheTooClose,
    Count
};

class Manager : public QObject {
    Q_OBJECT
public:
    static Manager& instance();
    Language language() const { return m_language; }
    void setLanguage(Language lang);

signals:
    void languageChanged();

private:
    Manager() = default;
    Language m_language = Language::Polish;
};

QString text(Key key);

}  // namespace Tr