#include "SecondFrame.h"
#include "RocheMessage.h"
#include "SettingsFile.h"
#include "Style.h"
#include "Translations.h"

#include <QComboBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QDebug>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QTableWidget>
#include <QVBoxLayout>
#include <QWidget>

namespace {
constexpr double kDefaultDistanceKm = 1.0e8;
constexpr double kDefaultMassKg = 1.0e24;
constexpr double kMinMassKg = 1.0e20;   // ponizej tego LagrangeSystem odrzuca cialo

enum Column { ColName = 0, ColMass = 1, ColDist = 2 };

const glm::vec3 kPalette[8] = {
    {1.0f, 0.85f, 0.35f}, {0.25f, 0.55f, 1.0f}, {0.9f, 0.6f, 0.35f}, {0.85f, 0.3f, 0.6f},
    {0.4f, 0.9f, 0.5f},   {0.75f, 0.75f, 0.78f}, {0.6f, 0.5f, 1.0f},  {1.0f, 0.5f, 0.4f},
    };

std::vector<BodyConfig> defaultBodies() {
    return {
             {Tr::text(Tr::Key::DefaultBody1).toStdString(), 1.989e30, 0.0, kPalette[0]},
             {Tr::text(Tr::Key::DefaultBody2).toStdString(), 5.972e24, 1.496e8, kPalette[1]},
             };
}

// Przyjmuje "5.972e24" oraz "5,972e24"
double parseNumber(QString text, bool* ok) {
    text = text.trimmed();
    text.replace(',', '.');
    return text.toDouble(ok);
}
}

SecondFrame::SecondFrame(Preset* settings, QWidget *parent)
    : QMainWindow(parent), m_settings(settings)
{
    resize(620, 640);

    QWidget* centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);

    titleLabel = new QLabel;
    titleLabel->setFont(Style::getGlobalFont());
    titleLabel->setAlignment(Qt::AlignCenter);

    // --- jezyk ---
    languageLabel = new QLabel;
    languageLabel->setFont(Style::getGlobalFont());

    choiceBox = new QComboBox;
    choiceBox->addItems({"Polski", "English", "Deutsch"});   // kolejnosc = enum Tr::Language
    choiceBox->setCurrentIndex(int(Tr::Manager::instance().language()));
    choiceBox->setFont(Style::getGlobalFont());

    QHBoxLayout* languageRow = new QHBoxLayout;
    languageRow->addStretch(1);
    languageRow->addWidget(languageLabel, 0, Qt::AlignVCenter);
    languageRow->addSpacing(20);
    languageRow->addWidget(choiceBox, 0, Qt::AlignVCenter);
    languageRow->addStretch(1);

    // --- liczba cial ---
    countLabel = new QLabel;
    bodyCountBox = new QSpinBox;
    bodyCountBox->setRange(2, 8);

    QHBoxLayout* countRow = new QHBoxLayout;
    countRow->addWidget(countLabel);
    countRow->addWidget(bodyCountBox);
    countRow->addStretch(1);

    // --- tabela: nazwa / masa / odleglosc od srodka ---
    table = new QTableWidget(0, 3);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);

    centerLabel = new QLabel;
    statusLabel = new QLabel;
    statusLabel->setWordWrap(true);

    applyButton = new QPushButton;
    applyButton->setFont(Style::getButtonFont());
    applyButton->setFixedSize(170, 50);

    saveButton = new QPushButton;
    saveButton->setFont(Style::getButtonFont());
    saveButton->setFixedSize(170, 50);

    loadButton = new QPushButton;
    loadButton->setFont(Style::getButtonFont());
    loadButton->setFixedSize(170, 50);

    exitButton = new QPushButton;
    exitButton->setFont(Style::getButtonFont());
    exitButton->setFixedSize(200, 50);

    QHBoxLayout* buttonRow = new QHBoxLayout;
    buttonRow->addStretch(1);
    buttonRow->addWidget(applyButton);
    buttonRow->addWidget(saveButton);
    buttonRow->addWidget(loadButton);
    buttonRow->addStretch(1);

    QHBoxLayout* exitRow = new QHBoxLayout;
    exitRow->addStretch(1);
    exitRow->addWidget(exitButton);
    exitRow->addStretch(1);

    QVBoxLayout* mainSizer = new QVBoxLayout(centralWidget);
    mainSizer->setContentsMargins(20, 20, 20, 20);
    mainSizer->addWidget(titleLabel);
    mainSizer->addLayout(languageRow);
    mainSizer->addSpacing(10);
    mainSizer->addLayout(countRow);
    mainSizer->addWidget(table, 1);
    mainSizer->addWidget(centerLabel);
    mainSizer->addWidget(statusLabel);
    mainSizer->addLayout(buttonRow);
    mainSizer->addLayout(exitRow);

    // --- wypelnienie tabeli: zapisany uklad albo domyslny (Slonce - Ziemia) ---
    const std::vector<BodyConfig> bodies =
        m_settings->bodies.empty() ? defaultBodies() : m_settings->bodies;
    m_updating = true;
    bodyCountBox->setValue(int(bodies.size()));
    table->setRowCount(int(bodies.size()));
    for (int r = 0; r < int(bodies.size()); ++r) fillRow(r, bodies[size_t(r)]);
    m_updating = false;
    updateCenter(false);

    retranslateUi();   // ustawia wszystkie napisy w biezacym jezyku

    // --- polaczenia (dopiero po wypelnieniu, zeby nie wywolywac slotow) ---
    connect(choiceBox, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &SecondFrame::OnChoiceSelected);
    connect(bodyCountBox, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &SecondFrame::OnBodyCountChanged);
    connect(table, &QTableWidget::cellChanged, this, &SecondFrame::OnCellChanged);
    connect(applyButton, &QPushButton::clicked, this, &SecondFrame::OnApplyClicked);
    connect(saveButton, &QPushButton::clicked, this, &SecondFrame::OnSaveClicked);
    connect(loadButton, &QPushButton::clicked, this, &SecondFrame::OnLoadClicked);
    connect(exitButton, &QPushButton::clicked, this, &SecondFrame::OnExitButtonClicked);
    connect(&Tr::Manager::instance(), &Tr::Manager::languageChanged, this, &SecondFrame::retranslateUi);
}

void SecondFrame::retranslateUi() {
    using Tr::Key;
    setWindowTitle(Tr::text(Key::SettingsTitle));
    titleLabel->setText(Tr::text(Key::SettingsTitle));
    languageLabel->setText(Tr::text(Key::LanguageLabel));
    countLabel->setText(Tr::text(Key::BodyCount));
    table->setHorizontalHeaderLabels({Tr::text(Key::ColName), Tr::text(Key::ColMass), Tr::text(Key::ColDistance)});
    applyButton->setText(Tr::text(Key::Apply));
    saveButton->setText(Tr::text(Key::Save));
    loadButton->setText(Tr::text(Key::Load));
    exitButton->setText(Tr::text(Key::Exit));
    statusLabel->clear();
    updateCenter(false);   // odswieza podpis srodka ukladu

    // lista jezykow moze sie zmienic z zewnatrz - ustaw biezacy bez wywolywania slotu
    QSignalBlocker block(choiceBox);
    choiceBox->setCurrentIndex(int(Tr::Manager::instance().language()));
}

void SecondFrame::fillRow(int row, const BodyConfig& body) {
    table->setItem(row, ColName, new QTableWidgetItem(QString::fromStdString(body.name)));
    table->setItem(row, ColMass, new QTableWidgetItem(QString::number(body.mass, 'g', 6)));
    table->setItem(row, ColDist, new QTableWidgetItem(QString::number(body.distanceKm, 'g', 6)));
}

double SecondFrame::cellNumber(int row, int column, bool* ok) const {
    QTableWidgetItem* item = table->item(row, column);
    if (!item) {
        if (ok) *ok = false;
        return 0.0;
    }
    return parseNumber(item->text(), ok);
}

int SecondFrame::heaviestRow() const {
    int best = 0;
    double bestMass = -1.0;
    for (int r = 0; r < table->rowCount(); ++r) {
        bool ok = false;
        double mass = cellNumber(r, ColMass, &ok);
        if (ok && mass > bestMass) { bestMass = mass; best = r; }
    }
    return best;
}

// Ustala, ktore cialo jest srodkiem ukladu (najciezsze). Jesli srodek sie zmienil,
// odleglosci pozostalych cial przestaja miec sens, wiec je resetujemy.
void SecondFrame::updateCenter(bool resetDistancesIfChanged) {
    const int h = heaviestRow();
    const bool changed = (m_heaviest != -1 && h != m_heaviest);

    m_updating = true;
    if (changed && resetDistancesIfChanged) {
        for (int r = 0; r < table->rowCount(); ++r)
            if (r != h) table->item(r, ColDist)->setText(QString::number(kDefaultDistanceKm, 'g', 6));
        statusLabel->setText(Tr::text(Tr::Key::CenterChanged));
    }
    for (int r = 0; r < table->rowCount(); ++r) {
        QTableWidgetItem* dist = table->item(r, ColDist);
        if (r == h) {
            dist->setText("0");
            dist->setFlags(dist->flags() & ~Qt::ItemIsEditable);   // srodek zawsze w (0,0)
        } else {
            dist->setFlags(dist->flags() | Qt::ItemIsEditable);
        }
    }
    m_updating = false;
    m_heaviest = h;

    QTableWidgetItem* name = table->item(h, ColName);
    centerLabel->setText(Tr::text(Tr::Key::CenterLabel) + (name ? name->text() : QString()));
}

void SecondFrame::OnBodyCountChanged(int count) {
    if (m_updating) return;
    const int oldCount = table->rowCount();
    m_updating = true;
    table->setRowCount(count);
    for (int r = oldCount; r < count; ++r)
        fillRow(r, {Tr::text(Tr::Key::BodyName).arg(r + 1).toStdString(),
                    kDefaultMassKg, kDefaultDistanceKm, kPalette[r % 8]});
    m_updating = false;
    updateCenter(true);
}

void SecondFrame::OnCellChanged(int, int column) {
    if (m_updating) return;
    if (column == ColMass) updateCenter(true);        // zmiana masy moze zmienic srodek
    else if (column == ColName) updateCenter(false);  // tylko odswiez podpis srodka
}

// Sprawdza tabele i przepisuje uklad do m_settings (z niego korzysta okno Start).
// Nie zapisuje do pliku - to robi przycisk "Zapisz".
bool SecondFrame::applyTable() {
    using Tr::Key;
    const int h = heaviestRow();
    std::vector<BodyConfig> bodies;
    QStringList tooLight;

    for (int r = 0; r < table->rowCount(); ++r) {
        bool okMass = false, okDist = false;
        const double mass = cellNumber(r, ColMass, &okMass);
        const double dist = cellNumber(r, ColDist, &okDist);
        QString name = table->item(r, ColName)->text().trimmed();
        if (name.isEmpty()) name = Tr::text(Key::BodyName).arg(r + 1);

        if (!okMass || mass <= 0) {
            QMessageBox::warning(this, Tr::text(Key::ErrorTitle), Tr::text(Key::ErrMass).arg(r + 1));
            return false;
        }
        if (r != h && (!okDist || dist <= 0)) {
            QMessageBox::warning(this, Tr::text(Key::ErrorTitle), Tr::text(Key::ErrDistance).arg(r + 1));
            return false;
        }
        if (mass < kMinMassKg) tooLight << name;
        bodies.push_back({name.toStdString(), mass, r == h ? 0.0 : dist, kPalette[r % 8]});
    }

    // Granica Roche'a: za blisko srodka -> nie stosujemy ukladu, prosimy o wieksza odleglosc
    const std::vector<RocheViolation> tooClose = SpaceModel::checkRoche(bodies);
    if (!tooClose.empty()) {
        const QString msg = rocheMessage(tooClose);
        statusLabel->setText(msg);
        QMessageBox::warning(this, Tr::text(Key::ErrorTitle), msg);
        return false;
    }

    m_settings->name = "custom";   // nazwa wyswietlana jest tlumaczona w GLWidget
    m_settings->bodies = bodies;

    QString msg = Tr::text(Key::Applied);
    if (!tooLight.isEmpty()) msg += "\n" + Tr::text(Key::TooLight) + tooLight.join(", ");
    statusLabel->setText(msg);
    return true;
}

void SecondFrame::OnApplyClicked() {
    applyTable();
}

// Zapisz jako: zastosuj uklad, zapytaj o nazwe pliku, zapisz i pokaz komunikat z wynikiem.
// Mozna zapisac dowolnie wiele plikow pod roznymi nazwami.
void SecondFrame::OnSaveClicked() {
    using Tr::Key;
    if (!applyTable()) return;

    QString file = QFileDialog::getSaveFileName(
        this, Tr::text(Key::SaveDialogTitle),
        SettingsFile::profilesDir() + "/settings.lgp", Tr::text(Key::FileFilter));
    if (file.isEmpty()) return;   // uzytkownik anulowal
    if (QFileInfo(file).suffix().isEmpty()) file += ".lgp";

    const Tr::Language lang = Tr::Manager::instance().language();
    if (SettingsFile::save(file, *m_settings, lang)) {
        // te ustawienia otworza sie tez automatycznie przy nastepnym starcie programu
        SettingsFile::save(SettingsFile::lastPath(), *m_settings, lang);
        const QString msg = Tr::text(Key::SavedToFile).arg(file);
        statusLabel->setText(msg);
        QMessageBox::information(this, Tr::text(Key::InfoTitle), msg);
    } else {
        QMessageBox::warning(this, Tr::text(Key::ErrorTitle), Tr::text(Key::SaveFailed).arg(file));
    }
}

// Wczytaj: wybierz plik z ustawieniami, wypelnij tabele i ustaw jezyk
void SecondFrame::OnLoadClicked() {
    using Tr::Key;
    const QString file = QFileDialog::getOpenFileName(
        this, Tr::text(Key::LoadDialogTitle), SettingsFile::profilesDir(), Tr::text(Key::FileFilter));
    if (file.isEmpty()) return;   // uzytkownik anulowal

    Preset loaded;
    Tr::Language lang = Tr::Manager::instance().language();
    if (!SettingsFile::load(file, loaded, lang)) {
        QMessageBox::warning(this, Tr::text(Key::ErrorTitle), Tr::text(Key::LoadFailed));
        return;
    }
    *m_settings = loaded;

    const std::vector<BodyConfig> bodies =
        m_settings->bodies.empty() ? defaultBodies() : m_settings->bodies;
    m_updating = true;
    bodyCountBox->setValue(int(bodies.size()));
    table->setRowCount(int(bodies.size()));
    for (int r = 0; r < int(bodies.size()); ++r) fillRow(r, bodies[size_t(r)]);
    m_updating = false;
    m_heaviest = -1;
    updateCenter(false);

    Tr::Manager::instance().setLanguage(lang);   // odswieza napisy we wszystkich oknach
    SettingsFile::save(SettingsFile::lastPath(), *m_settings, lang);   // zapamietaj jako ostatnie
    const std::vector<RocheViolation> tooClose = SpaceModel::checkRoche(m_settings->bodies);
    if (!tooClose.empty()) {
        const QString msg = rocheMessage(tooClose);
        statusLabel->setText(msg);
        QMessageBox::warning(this, Tr::text(Key::ErrorTitle), msg);
        return;
    }
    statusLabel->setText(Tr::text(Key::LoadedOk));
    QMessageBox::information(this, Tr::text(Key::InfoTitle), Tr::text(Key::LoadedOk));
}

void SecondFrame::OnChoiceSelected(int index) {
    Tr::Manager::instance().setLanguage(Tr::Language(index));   // odswieza wszystkie okna
}

void SecondFrame::OnExitButtonClicked() {
    close();
}