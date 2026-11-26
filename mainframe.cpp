#include "main.h"
#include "SecondFrame.h"
#include "StartFrame.h"
#include "RocheMessage.h"
#include "SettingsFile.h"
#include "SpaceBackground.h"
#include "Style.h"
#include "Translations.h"

#include <QWidget>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>
using namespace std;
MainFrame::MainFrame(QWidget *parent)
    : QMainWindow(parent)
{
    // Wczytaj zapisane ustawienia (jezyk + wlasny uklad), jesli plik istnieje
    Tr::Language lang = Tr::Manager::instance().language();
    if (SettingsFile::load(SettingsFile::lastPath(), m_customPreset, lang))
        Tr::Manager::instance().setLanguage(lang);

    setWindowTitle("Lagrange's Points");
    resize(800, 600);

    SpaceBackground* centralWidget = new SpaceBackground(this);   // tematyczne tlo (kosmos)
    setCentralWidget(centralWidget);

    QLabel* headerText = new QLabel("Lagrange's Points", centralWidget);
    headerText->setFont(Style::getHeaderFont());
    headerText->setStyleSheet("color: white;");
    headerText->setAlignment(Qt::AlignCenter);

    open_window_button = new QPushButton(centralWidget);
    open_window_button->setFont(Style::getButtonFont());
    open_window_button->setFixedSize(200, 50);
    open_window_button->setStyleSheet("color: white;");

    settings_program_button = new QPushButton(centralWidget);
    settings_program_button->setFont(Style::getButtonFont());
    settings_program_button->setFixedSize(200, 50);
    settings_program_button->setStyleSheet("color: white;");

    exit_button = new QPushButton(centralWidget);
    exit_button->setFont(Style::getButtonFont());
    exit_button->setFixedSize(200, 50);

    QVBoxLayout* sizer = new QVBoxLayout(centralWidget);
    sizer->setContentsMargins(0, 55, 0, 0);

    sizer->addStretch(1);
    sizer->addWidget(headerText, 0, Qt::AlignCenter);
    sizer->addStretch(2);
    sizer->addWidget(open_window_button, 0, Qt::AlignCenter);
    sizer->addWidget(settings_program_button, 0, Qt::AlignCenter);
    sizer->addWidget(exit_button, 0, Qt::AlignCenter);
    sizer->addStretch(1);

    connect(open_window_button, &QPushButton::clicked, this, &MainFrame::OnStartClicked);
    connect(settings_program_button, &QPushButton::clicked, this, &MainFrame::OnSettingsClicked);
    connect(exit_button, &QPushButton::clicked, this, &MainFrame::OnExitButtonClicked);
    connect(&Tr::Manager::instance(), &Tr::Manager::languageChanged, this, &MainFrame::retranslateUi);

    retranslateUi();
}

void MainFrame::retranslateUi() {
    open_window_button->setText(Tr::text(Tr::Key::MainStart));
    settings_program_button->setText(Tr::text(Tr::Key::MainSettings));
    exit_button->setText(Tr::text(Tr::Key::Exit));
}

void MainFrame::OnSettingsClicked() {
    SecondFrame* secondFrame = new SecondFrame(&m_customPreset, this);
    secondFrame->resize(620, 640);
    secondFrame->setAttribute(Qt::WA_DeleteOnClose);
    secondFrame->show();
}

void MainFrame::OnStartClicked() {
    // Wlasny uklad za blisko granicy Roche'a -> nie uruchamiamy symulacji, tylko piszemy co poprawic
    const vector<RocheViolation> tooClose = SpaceModel::checkRoche(m_customPreset.bodies);
    if (!tooClose.empty()) {
        QMessageBox::warning(this, Tr::text(Tr::Key::ErrorTitle), rocheMessage(tooClose));
        return;
    }
    StartFrame* startFrame = new StartFrame(&m_customPreset, this);
    startFrame->resize(1280, 720);   // viewer 3D potrzebuje duzego okna
    startFrame->setAttribute(Qt::WA_DeleteOnClose);
    startFrame->show();
}

void MainFrame::OnExitButtonClicked() {
    close();
}