#include "portselectiondialog.h"
#include "common.hpp"
#include "ui_portselectiondialog.h"

#include <QDebug>
#include <QPushButton>
#include <QSerialPortInfo>
#include <QSettings>
#include <QTimer>
#include <format>
#include <stdexcept>

PortSelectionDialog::PortSelectionDialog(QWidget* parent)
    : QDialog(parent)
    , ui(new Ui::PortSelectionDialog)
{
    ui->setupUi(this);

    const QSettings settings;
    const auto previouslyUsedPortInfo = settings.value(SETTINGS_LAST_USED_PORT).toStringList();

    if (previouslyUsedPortInfo.size() == 2) {
        previouslyUsedPort = previouslyUsedPortInfo[0];
        previouslyUsedBaud = previouslyUsedPortInfo[1];
    }

    connect(ui->portsComboBox, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &PortSelectionDialog::onCurrentIdxChanged);
    connect(ui->refreshButton, &QPushButton::pressed, this, &PortSelectionDialog::onRefreshButtonPressed);
    connect(ui->baudRateLineEdit, &QLineEdit::textChanged, this, &PortSelectionDialog::updateOkButtonState);

    // set focus so that enter works
    ui->portsComboBox->setFocus();
    ui->baudRateLineEdit->setValidator(new QIntValidator(1, BAUD_MAX_VALUE, this)); // NOLINT(cppcoreguidelines-owning-memory)

    onRefreshButtonPressed();
}

PortSelectionDialog::~PortSelectionDialog()
{
    delete ui;
}

std::pair<QString, int> PortSelectionDialog::getSelectedPortInfo() const
{
    const auto curIdx = ui->portsComboBox->currentIndex();
    if (curIdx < 0 || curIdx >= availablePorts.size()) {
        throw std::runtime_error(std::format("Out of bounds {} {}", curIdx, availablePorts.size()));
    }

    const auto& port = availablePorts.at(curIdx);
    return { port.systemLocation(), getSelectedBaud() };
}

void PortSelectionDialog::onRefreshButtonPressed()
{
    ui->portsComboBox->clear();
    availablePorts = QSerialPortInfo::availablePorts();
    updateOkButtonState();

    int idx = 0;
    int highlightIndex = -1;
    qInfo() << "Ports: " << availablePorts.size();

    bool anyPortHasInfo = false;

    for (const auto& i : std::as_const(availablePorts)) {
        qInfo() << i.description() << i.productIdentifier() << i.vendorIdentifier() << i.portName() << i.serialNumber() << i.manufacturer();
        if (!anyPortHasInfo) {
            if (!i.description().isEmpty() || !i.manufacturer().isEmpty() || i.productIdentifier() != 0 || i.vendorIdentifier() != 0) {
                anyPortHasInfo = true;
            }
        }
        ui->portsComboBox->addItem(i.systemLocation());
        if (i.portName() == previouslyUsedPort) {
            highlightIndex = idx;
        }
        idx++;
    }

    // When running as flatpak application, fields like description, manufacturer, PID, VID will be empty.
    // in such a case we will hide these empty labels.
    if (!anyPortHasInfo) {
        ui->descriptionLabel->setVisible(false);
        ui->manufacturerLabel->setVisible(false);
        ui->pidvidLabel->setVisible(false);
        ui->serialLabel->setVisible(false);

        ui->fixedTextPIDVIDLabel->setVisible(false);
        ui->fixedTextManufacturerLabel->setVisible(false);
        ui->fixedTextDescriptionLabel->setVisible(false);
        ui->fixedTextSerialLabel->setVisible(false);

        // Relayout
        this->layout()->setSizeConstraint(QLayout::SetFixedSize);
    }

    if (highlightIndex >= 0) {
        ui->portsComboBox->setCurrentIndex(highlightIndex);

        bool ok = false;
        const auto baudInt = previouslyUsedBaud.toInt(&ok);
        if (ok && baudInt > 0 && baudInt < BAUD_MAX_VALUE) {
            ui->baudRateLineEdit->setText(previouslyUsedBaud);
        }
    }
    if (ui->baudRateLineEdit->text().isEmpty()) {
        ui->baudRateLineEdit->setText(QStringLiteral("115200"));
    }
}

void PortSelectionDialog::onCurrentIdxChanged(int idx)
{
    if (idx < 0) {
        ui->descriptionLabel->clear();
        ui->manufacturerLabel->clear();
        ui->pidvidLabel->clear();
        ui->serialLabel->clear();
        return;
    }

    if (idx >= availablePorts.size()) {
        qWarning() << "Out of bounds" << idx << availablePorts.size();
        return;
    }
    const auto& port = availablePorts.at(idx);

    ui->descriptionLabel->setText(port.description());
    ui->manufacturerLabel->setText(port.manufacturer());
    ui->pidvidLabel->setText(QString::asprintf("%04X:%04X", port.productIdentifier(), port.vendorIdentifier()));
    ui->serialLabel->setText(port.serialNumber());
}

int PortSelectionDialog::getSelectedBaud() const
{
    bool ok {};
    const auto baudInt = ui->baudRateLineEdit->text().toInt(&ok);
    if (!ok) {
        throw std::runtime_error("Invalid baud rate");
    }

    return baudInt;
}

void PortSelectionDialog::updateOkButtonState()
{
    const auto portsEmpty = availablePorts.isEmpty();
    ui->buttonBox->button(QDialogButtonBox::StandardButton::Ok)->setEnabled(!portsEmpty && ui->baudRateLineEdit->hasAcceptableInput());
}
