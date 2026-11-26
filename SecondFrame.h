#ifndef SECONDFRAME_H
#define SECONDFRAME_H

#include <QMainWindow>
#include "SpaceModel.h"   // Preset, BodyConfig

class QComboBox;
class QLabel;
class QPushButton;
class QSpinBox;
class QTableWidget;

// Okno ustawien: jezyk + edycja ukladu cial (liczba cial, masa, odleglosc od srodka).
// Zapisany uklad trafia do obiektu Preset, ktory nalezy do MainFrame (okno Start go odczytuje).
class SecondFrame : public QMainWindow {
    Q_OBJECT

public:
    explicit SecondFrame(Preset* settings, QWidget *parent = nullptr);

private slots:
    void OnChoiceSelected(int index);
    void OnExitButtonClicked();
    void OnBodyCountChanged(int count);
    void OnCellChanged(int row, int column);
    void OnApplyClicked();
    void OnSaveClicked();
    void OnLoadClicked();
    void retranslateUi();   // odswieza wszystkie napisy po zmianie jezyka

private:
    bool applyTable();   // sprawdza tabele i zapisuje uklad do m_settings; false przy bledzie
    void fillRow(int row, const BodyConfig& body);
    int heaviestRow() const;
    double cellNumber(int row, int column, bool* ok = nullptr) const;
    void updateCenter(bool resetDistancesIfChanged);

    Preset* m_settings;          // wskaznik na dane wspolne (wlasnosc MainFrame)
    QLabel* titleLabel;
    QLabel* languageLabel;
    QLabel* countLabel;
    QComboBox* choiceBox;
    QSpinBox* bodyCountBox;
    QTableWidget* table;
    QLabel* centerLabel;
    QLabel* statusLabel;
    QPushButton* applyButton;
    QPushButton* saveButton;
    QPushButton* loadButton;
    QPushButton* exitButton;
    int m_heaviest = -1;         // numer wiersza najciezszego ciala (= srodek ukladu)
    bool m_updating = false;     // blokada, gdy sami zmieniamy komorki tabeli
};

#endif // SECONDFRAME_H