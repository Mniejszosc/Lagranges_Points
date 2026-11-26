#ifndef STARTFRAME_H
#define STARTFRAME_H

#include <QMainWindow>
#include "SpaceModel.h"   // Preset

class GLWidget;
class QComboBox;
class QLabel;
class QPlainTextEdit;
class QPushButton;

// Okno startowe: viewer 3D punktow Lagrange'a + panel boczny (wybor ukladu, info, sterowanie)
class StartFrame : public QMainWindow {
    Q_OBJECT

public:
    // custom = uklad zapisany w Ustawieniach (moze byc pusty - wtedy tylko presety)
    explicit StartFrame(const Preset* custom, QWidget *parent = nullptr);

private slots:
    void retranslateUi();   // odswieza napisy i liste ukladow po zmianie jezyka

private:
    GLWidget* m_view;
    QLabel* m_presetLabel;
    QComboBox* m_presetBox;
    QPlainTextEdit* m_info;
    QLabel* m_status;
    QLabel* m_help;
    QPushButton* m_exitButton;
};

#endif // STARTFRAME_H