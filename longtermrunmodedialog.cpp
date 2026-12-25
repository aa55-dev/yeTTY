#include "longtermrunmodedialog.h"
#include "ui_longtermrunmodedialog.h"

#include <QDebug>
#include <QDialog>
#include <QDir>
#include <QFileDialog>
#include <QFontMetrics>
#include <QIntValidator>
#include <QMessageBox>
#include <QPushButton>
#include <QStandardPaths>
#include <QStringLiteral>
#include <QToolButton>
#include <QUuid>
#include <QWidget>

LongTermRunModeDialog::LongTermRunModeDialog(const bool enabledInit,
    const std::chrono::minutes timeInit,
    const int memoryInMiBInit,
    const QString& directoryPathInit,
    QWidget* parent)
    : QDialog(parent)
    , ui(new Ui::LongTermRunModeDialog)
    , time(timeInit.count() > 0 ? timeInit : std::chrono::minutes(15))
    , memoryInMiB(memoryInMiBInit > 0 ? memoryInMiBInit : 8)
{
    ui->setupUi(this);

    const auto dirs = QStandardPaths::standardLocations(QStandardPaths::DocumentsLocation);
    if (dirs.empty()) {
        qFatal("Failed to get dir location");
    }
    directory = QUrl::fromLocalFile(directoryPathInit.isEmpty() ? dirs.at(0) : directoryPathInit);
    const auto directoryStr = directory.toLocalFile();

    ui->groupBox->setChecked(enabledInit);
    ui->timeLineEdit->setText(QString::number(time.count()));
    ui->memoryLineEdit->setText(QString::number(memoryInMiB));

    // If we are running as a flatpak application `~/Documents` directory will not be readable.
    // In such case we cannot set the `~/Documents` directory as default. we expect user to manually select
    // the required directory by clicking on the tool button.
    if (const QDir d(directoryStr); d.isReadable()) {
        ui->directoryLineEdit->setText(directoryStr);
    }

    // resize the lineedit so that the default path can fit in comfortably.
    const QFontMetrics fontMetrics(ui->directoryLineEdit->font());
    ui->directoryLineEdit->setMinimumWidth(fontMetrics.boundingRect(directoryStr + QStringLiteral("     ")).width());

    connect(ui->groupBox, &QGroupBox::toggled, this, &LongTermRunModeDialog::onInputChanged);
    connect(ui->timeLineEdit, &QLineEdit::textChanged, this, &LongTermRunModeDialog::onInputChanged);
    connect(ui->memoryLineEdit, &QLineEdit::textChanged, this, &LongTermRunModeDialog::onInputChanged);
    connect(ui->directoryLineEdit, &QLineEdit::textChanged, this, &LongTermRunModeDialog::onInputChanged);
    connect(ui->toolButton, &QToolButton::clicked, this, &LongTermRunModeDialog::onToolButton);

    ui->memoryLineEdit->setValidator(new QIntValidator(1, 512, this)); // NOLINT(cppcoreguidelines-owning-memory)
    ui->timeLineEdit->setValidator(new QIntValidator(1, 60, this)); // NOLINT(cppcoreguidelines-owning-memory)

    onInputChanged();
}

LongTermRunModeDialog::~LongTermRunModeDialog()
{
    delete ui;
}

// NOLINTNEXTLINE(google-runtime-int)
long LongTermRunModeDialog::getMinutes() const
{
    return time.count();
}

int LongTermRunModeDialog::getMemory() const
{
    return memoryInMiB;
}

bool LongTermRunModeDialog::isEnabled() const
{
    return ui->groupBox->isChecked();
}

void LongTermRunModeDialog::onInputChanged()
{
    if (!ui->groupBox->isChecked()) {
        ui->buttonBox->button(QDialogButtonBox::StandardButton::Ok)->setEnabled(true);
        return;
    }

    bool timeOk {};
    bool memoryOk {};

    const auto tmpTime = std::chrono::minutes(ui->timeLineEdit->text().toInt(&timeOk));
    const auto tmpMemoryInMiB = ui->memoryLineEdit->text().toInt(&memoryOk);
    const auto tmpDirectory = QUrl::fromLocalFile(ui->directoryLineEdit->text());

    if (!timeOk || !memoryOk || ui->directoryLineEdit->text().isEmpty()
        || !ui->timeLineEdit->hasAcceptableInput()
        || !ui->memoryLineEdit->hasAcceptableInput()) {
        ui->buttonBox->button(QDialogButtonBox::StandardButton::Ok)->setEnabled(false);
        return;
    }

    time = tmpTime;
    memoryInMiB = tmpMemoryInMiB;
    directory = tmpDirectory;

    ui->buttonBox->button(QDialogButtonBox::StandardButton::Ok)->setEnabled(true);

    ui->msgLabel->setText(QStringLiteral("yeTTY will save the serial data every %1 minutes or %2 MiB"
                                         " (whichever is earlier) and clear the contents from memory(and view)")
            .arg(QString::number(time.count()), QString::number(memoryInMiB)));
}

void LongTermRunModeDialog::onToolButton()
{
    const auto tmp = QFileDialog::getExistingDirectory();
    if (!tmp.isEmpty()) {
        directory = QUrl::fromLocalFile(tmp);
        qInfo() << "New directory to save files" << directory;
        ui->directoryLineEdit->setText(directory.toLocalFile());
    }
}

std::pair<bool, QString> LongTermRunModeDialog::isDirectoryWritable(const QString& directory)
{
    const QUuid uid = QUuid::createUuid();
    const auto filename = QStringLiteral("/.yetty-test-") + uid.toString(QUuid::StringFormat::Id128);

    QFile testFile(directory + filename);

    if (testFile.open(QIODevice::WriteOnly)) {

        const auto result = testFile.write("Hello") > 0;
        const auto errMsg = testFile.errorString();

        testFile.close();
        testFile.remove();

        return { result, errMsg };
    }

    return { false, testFile.errorString() };
}

void LongTermRunModeDialog::accept()
{
    if (!isEnabled()) {
        QDialog::accept();
        return;
    }
    const auto [result, errStr] = isDirectoryWritable(directory.toLocalFile());
    if (result) {
        QDialog::accept();
    } else {
        QMessageBox::warning(this, QStringLiteral("Write error"),
            QStringLiteral("Failed to write to %1: %2").arg(directory.toLocalFile(), errStr), QMessageBox::Ok);
    }
}

QUrl LongTermRunModeDialog::getDirectory() const
{
    return directory;
}
