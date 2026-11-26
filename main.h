#ifndef MAIN_H
#define MAIN_H

#include <QMainWindow>
#include "SpaceModel.h"   // Preset

class QPushButton;

class MainFrame : public QMainWindow {
    Q_OBJECT

public:
    explicit MainFrame(QWidget *parent = nullptr);

private slots:
    void OnStartClicked();
    void OnSettingsClicked();
    void OnExitButtonClicked();
    void retranslateUi();   // odswieza napisy po zmianie jezyka

private:
    QPushButton* open_window_button;
    QPushButton* settings_program_button;
    QPushButton* exit_button;

    // Uklad cial ustawiony w oknie Settings. Ustawienia go zapisuja, okno Start odczytuje.
    // Dopoki uzytkownik nie kliknie "Zastosuj", jest pusty (wtedy Start pokazuje same presety).
    Preset m_customPreset;
};

#endif // MAIN_H