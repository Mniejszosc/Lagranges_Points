#include "Translations.h"

namespace Tr {

Manager& Manager::instance() {
    static Manager m;
    return m;
}

void Manager::setLanguage(Language lang) {
    if (lang == m_language) return;
    m_language = lang;
    emit languageChanged();
}

namespace {
// Kolumny: polski, angielski, niemiecki. Kolejnosc wierszy = kolejnosc enum Key.
const char* const kTexts[][3] = {
    /* MainStart */      {"Start", "Start", "Start"},
    /* MainSettings */   {"Ustawienia", "Settings", "Einstellungen"},
    /* Exit */           {"Wyjście", "Exit", "Beenden"},
    /* SettingsTitle */  {"Ustawienia", "Settings", "Einstellungen"},
    /* LanguageLabel */  {"Język:", "Language:", "Sprache:"},
    /* BodyCount */      {"Liczba ciał:", "Number of bodies:", "Anzahl der Körper:"},
    /* ColName */        {"Nazwa", "Name", "Name"},
    /* ColMass */        {"Masa [kg]", "Mass [kg]", "Masse [kg]"},
    /* ColDistance */    {"Odległość od środka [km]", "Distance from center [km]", "Abstand vom Zentrum [km]"},
    /* CenterLabel */    {"Środek układu (0,0): ", "System center (0,0): ", "Zentrum des Systems (0,0): "},
    /* Apply */          {"Zastosuj", "Apply", "Übernehmen"},
    /* ErrorTitle */     {"Błąd", "Error", "Fehler"},
    /* ErrMass */        {"Wiersz %1: masa musi być liczbą dodatnią.",
                   "Row %1: mass must be a positive number.",
                   "Zeile %1: Die Masse muss eine positive Zahl sein."},
    /* ErrDistance */    {"Wiersz %1: odległość musi być liczbą dodatnią.",
                       "Row %1: distance must be a positive number.",
                       "Zeile %1: Der Abstand muss eine positive Zahl sein."},
    /* CenterChanged */  {"Zmienił się środek układu - odległości pozostałych ciał zresetowano do 1e+08 km. Ustaw je ponownie.",
                         "The system center changed - the distances of the other bodies were reset to 1e+08 km. Set them again.",
                         "Das Zentrum hat sich geändert - die Abstände der übrigen Körper wurden auf 1e+08 km zurückgesetzt. Bitte neu einstellen."},
    /* Applied */        {"Zastosowano. Kliknij Start w oknie głównym, aby zobaczyć układ. Kliknij Zapisz, aby zachować ustawienia na później.",
                   "Applied. Click Start in the main window to see the system. Click Save to keep the settings for next time.",
                   "Übernommen. Klicke im Hauptfenster auf Start, um das System zu sehen. Mit Speichern bleiben die Einstellungen erhalten."},
    /* TooLight */       {"Uwaga: ciało z masą < 1e20 kg nie dostanie punktów Lagrange'a: ",
                    "Note: a body with mass < 1e20 kg gets no Lagrange points: ",
                    "Hinweis: Ein Körper mit Masse < 1e20 kg erhält keine Lagrange-Punkte: "},
    /* BodyName */       {"Ciało %1", "Body %1", "Körper %1"},
    /* DefaultBody1 */   {"Słońce", "Sun", "Sonne"},
    /* DefaultBody2 */   {"Ziemia", "Earth", "Erde"},
    /* CustomPreset */   {"Własny układ", "Custom system", "Eigenes System"},
    /* SystemLabel */    {"Układ:", "System:", "System:"},
    /* HelpText */       {"Sterowanie:\nLPM + ruch - obrót kamery\nkółko myszy - zoom\nSPACJA - pauza\n+ / - - szybkość czasu\nR - czas od zera\n1..9 - wybór układu\nL - znaczniki L1..L5\nO - orbity\nT - trójkąty i oś L3-L2",
                    "Controls:\nLMB + drag - rotate camera\nmouse wheel - zoom\nSPACE - pause\n+ / - - time speed\nR - restart time\n1..9 - choose system\nL - L1..L5 markers\nO - orbits\nT - triangles and L3-L2 axis",
                    "Steuerung:\nLMT + Ziehen - Kamera drehen\nMausrad - Zoom\nLEERTASTE - Pause\n+ / - - Zeitgeschwindigkeit\nR - Zeit zurücksetzen\n1..9 - System wählen\nL - Markierungen L1..L5\nO - Umlaufbahnen\nT - Dreiecke und L3-L2-Achse"},
    /* InfoCenter */     {"Środek układu: ", "System center: ", "Zentrum des Systems: "},
    /* InfoStable */     {"stabilne (m1/m2 > 24.96)", "stable (m1/m2 > 24.96)", "stabil (m1/m2 > 24.96)"},
    /* InfoUnstable */   {"NIESTABILNE", "UNSTABLE", "INSTABIL"},
    /* StatusFormat */   {"%1 | t = %2 dni | 1 s = %3 dni%4",
                        "%1 | t = %2 days | 1 s = %3 days%4",
                        "%1 | t = %2 Tage | 1 s = %3 Tage%4"},
    /* StatusPaused */   {" | PAUZA", " | PAUSED", " | PAUSE"},
    /* PresetSunEarth */ {"Słońce - Ziemia", "Sun - Earth", "Sonne - Erde"},
    /* PresetEarthMoon */{"Ziemia - Księżyc", "Earth - Moon", "Erde - Mond"},
    /* PresetSunJupiter*/{"Słońce - Jowisz (trojańczycy)", "Sun - Jupiter (Trojans)", "Sonne - Jupiter (Trojaner)"},
    /* PresetSunEarthJupiter */ {"Słońce - Ziemia - Jowisz", "Sun - Earth - Jupiter", "Sonne - Erde - Jupiter"},
    /* PresetBigPlanet */{"Demo: duża planeta (mu~0.02)", "Demo: large planet (mu~0.02)", "Demo: großer Planet (mu~0.02)"},
    /* Save */          {"Zapisz jako...", "Save as...", "Speichern unter..."},
    /* Load */          {"Wczytaj...", "Load...", "Laden..."},
    /* SavedToFile */   {"Ustawienia zapisano w pliku:\n%1",
                       "Settings saved to file:\n%1",
                       "Einstellungen gespeichert in Datei:\n%1"},
    /* SaveFailed */    {"Nie udało się zapisać ustawień do pliku:\n%1",
                      "Could not save the settings to file:\n%1",
                      "Die Einstellungen konnten nicht in die Datei gespeichert werden:\n%1"},
    /* LoadedOk */      {"Wczytano zapisane ustawienia.",
                    "Saved settings loaded.",
                    "Gespeicherte Einstellungen geladen."},
    /* LoadFailed */    {"Brak zapisanego pliku ustawień albo plik jest uszkodzony.",
                      "No saved settings file found, or the file is damaged.",
                      "Keine gespeicherte Einstellungsdatei gefunden oder die Datei ist beschädigt."},
    /* InfoTitle */     {"Informacja", "Information", "Information"},
    /* SaveDialogTitle */ {"Zapisz ustawienia jako", "Save settings as", "Einstellungen speichern unter"},
    /* LoadDialogTitle */ {"Wczytaj ustawienia", "Load settings", "Einstellungen laden"},
    /* FileFilter */    {"Ustawienia Lagrange (*.lgp)", "Lagrange settings (*.lgp)", "Lagrange-Einstellungen (*.lgp)"},
    /* RocheTooClose */ {"Ciało „%1” leży za blisko środka układu (granica Roche'a). Podaj większą odległość niż %2 km.",
                         "Body “%1” is too close to the system center (Roche limit). Enter a distance greater than %2 km.",
                         "Der Körper „%1“ liegt zu nah am Zentrum des Systems (Roche-Grenze). Gib einen Abstand größer als %2 km an."},
    };
static_assert(sizeof(kTexts) / sizeof(kTexts[0]) == size_t(Key::Count),
              "Liczba wierszy w kTexts musi zgadzac sie z enum Key");
}  // namespace

QString text(Key key) {
    const int lang = int(Manager::instance().language());
    return QString::fromUtf8(kTexts[int(key)][lang]);
}

}  // namespace Tr