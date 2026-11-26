#include "StartFrame.h"
#include "GLWidget.h"
#include "Style.h"
#include "Translations.h"

#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QVBoxLayout>
#include <QWidget>

StartFrame::StartFrame(const Preset* custom, QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("Lagrange Viewer 3D");
    resize(1280, 720);

    QWidget* centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);

    // --- viewer 3D ---
    m_view = new GLWidget;
    m_view->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    m_view->setMinimumSize(480, 360);

    // Uklad zapisany w Ustawieniach (po kliknieciu "Zastosuj") dopisujemy do listy ukladow
    int customIndex = -1;
    if (custom && custom->bodies.size() >= 2) customIndex = m_view->addPreset(*custom);

    // --- panel boczny (napisy ustawia retranslateUi) ---
    m_presetLabel = new QLabel;
    m_presetLabel->setFont(Style::getGlobalFont());

    m_presetBox = new QComboBox;
    m_presetBox->setFont(Style::getGlobalFont());

    m_status = new QLabel;
    m_status->setWordWrap(true);

    m_info = new QPlainTextEdit;
    m_info->setReadOnly(true);
    m_info->setLineWrapMode(QPlainTextEdit::NoWrap);

    m_help = new QLabel;

    m_exitButton = new QPushButton;
    m_exitButton->setFont(Style::getButtonFont());
    m_exitButton->setFixedHeight(50);

    QVBoxLayout* side = new QVBoxLayout;
    side->addWidget(m_presetLabel);
    side->addWidget(m_presetBox);
    side->addWidget(m_status);
    side->addWidget(m_info, 1);
    side->addWidget(m_help);
    side->addWidget(m_exitButton);

    QWidget* sidePanel = new QWidget;
    sidePanel->setLayout(side);
    sidePanel->setFixedWidth(340);

    QHBoxLayout* mainSizer = new QHBoxLayout(centralWidget);
    mainSizer->setContentsMargins(10, 10, 10, 10);
    mainSizer->addWidget(m_view, 1);
    mainSizer->addWidget(sidePanel);

    // --- polaczenia ---
    // Wybor z listy przez uzytkownika -> zaladuj uklad i oddaj fokus viewerowi (klawisze!)
    connect(m_presetBox, QOverload<int>::of(&QComboBox::activated), this, [this](int index) {
        m_view->loadPreset(index);
        m_view->setFocus();
    });
    // Zmiana ukladu klawiszami 1..9 -> zaktualizuj liste
    connect(m_view, &GLWidget::presetChanged, m_presetBox, &QComboBox::setCurrentIndex);
    connect(m_view, &GLWidget::infoChanged, m_info, &QPlainTextEdit::setPlainText);
    connect(m_view, &GLWidget::statusChanged, m_status, &QLabel::setText);
    connect(m_exitButton, &QPushButton::clicked, this, &QWidget::close);
    connect(&Tr::Manager::instance(), &Tr::Manager::languageChanged, this, &StartFrame::retranslateUi);

    retranslateUi();
    if (customIndex >= 0) m_view->loadPreset(customIndex);   // od razu pokaz uklad uzytkownika
    m_view->setFocus();
}

void StartFrame::retranslateUi() {
    m_presetLabel->setText(Tr::text(Tr::Key::SystemLabel));
    m_help->setText(Tr::text(Tr::Key::HelpText));
    m_exitButton->setText(Tr::text(Tr::Key::Exit));

    // Nazwy ukladow tez sa tlumaczone - odbuduj liste, zachowujac biezacy wybor
    QSignalBlocker block(m_presetBox);
    m_presetBox->clear();
    m_presetBox->addItems(m_view->presetNames());
    m_presetBox->setCurrentIndex(m_view->currentPreset());
}