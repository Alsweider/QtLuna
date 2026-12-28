// SPDX-License-Identifier: BSD-3-Clause
// Copyright (c) 2026 Alsweider
#include "localstyle.h"
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDial>
#include <QFormLayout>
#include <QGroupBox>
#include <QLabel>
#include <QLCDNumber>
#include <QLineEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QRadioButton>
#include <QScrollBar>
#include <QSlider>
#include <QSpinBox>
#include <QTabWidget>
#include <QTimer>
#include <QTreeWidget>
#include <QVBoxLayout>

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    if (!useLocalStyle("luna-frame"))
        return 2;

    QDialog dialog(nullptr, Qt::Dialog | Qt::WindowTitleHint | Qt::WindowSystemMenuHint
                           | Qt::WindowContextHelpButtonHint | Qt::WindowCloseButtonHint);
    dialog.setWindowTitle("Luna Blue Properties");
    auto *layout = new QVBoxLayout(&dialog);
    auto *tabs = new QTabWidget;
    layout->addWidget(tabs);
    auto *page = new QWidget;
    auto *controls = new QVBoxLayout(page);
    auto *level = new QGroupBox("Volume");
    auto *grid = new QGridLayout(level);
    auto *dial = new QDial;
    dial->setRange(0, 100);
    dial->setNotchesVisible(true);
    dial->setFixedSize(86,86);
    dial->setWhatsThis("Turn the dial or use the arrow keys to change the volume from 0 to 100.");
    auto *lcd = new QLCDNumber(3);
    lcd->setFixedSize(66,32);
    lcd->setWhatsThis("This display shows the current volume as a percentage.");
    auto *slider = new QSlider(Qt::Horizontal);
    slider->setRange(0,100);
    slider->setTickPosition(QSlider::TicksBelow);
    slider->setTickInterval(10);
    slider->setWhatsThis("Drag the slider to adjust the same value as the dial.");
    auto *value = new QSpinBox;
    value->setRange(0,100);
    value->setSuffix(" %");
    value->setWhatsThis("Type a percentage or use the arrows to change it one step at a time.");
    auto *bar = new QProgressBar;
    bar->setTextVisible(false);
    bar->setFixedHeight(15);
    bar->setWhatsThis("The green blocks show the selected volume.");
    QObject::connect(dial, &QDial::valueChanged, lcd, qOverload<int>(&QLCDNumber::display));
    QObject::connect(dial, &QDial::valueChanged, slider, &QSlider::setValue);
    QObject::connect(dial, &QDial::valueChanged, value, &QSpinBox::setValue);
    QObject::connect(dial, &QDial::valueChanged, bar, &QProgressBar::setValue);
    QObject::connect(slider, &QSlider::valueChanged, dial, &QDial::setValue);
    QObject::connect(value, &QSpinBox::valueChanged, dial, &QDial::setValue);
    dial->setValue(68);
    grid->addWidget(dial, 0, 0, 3, 1);
    grid->addWidget(lcd, 0, 1);
    grid->addWidget(value, 0, 2, Qt::AlignRight);
    grid->addWidget(slider, 1, 1, 1, 2);
    grid->addWidget(bar, 2, 1, 1, 2);
    controls->addWidget(level);

    auto *options = new QGroupBox("Playback");
    auto *fields = new QFormLayout(options);
    auto *device = new QComboBox;
    device->addItems({"Desktop speakers", "Headphones", "Line out"});
    device->setWhatsThis("Select a sample audio output. This example does not change system settings.");
    fields->addRow("Output device", device);
    auto *balance = new QScrollBar(Qt::Horizontal);
    balance->setRange(-50, 50);
    balance->setPageStep(30);
    balance->setWhatsThis("Adjust the balance between the left and right channels.");
    fields->addRow("Balance", balance);
    auto *mode = new QHBoxLayout;
    auto *stereo = new QRadioButton("Stereo");
    stereo->setChecked(true);
    mode->addWidget(stereo);
    mode->addWidget(new QRadioButton("Mono"));
    fields->addRow("Channels", mode);
    auto *mute = new QCheckBox("Mute");
    QObject::connect(mute, &QCheckBox::toggled, level, &QGroupBox::setDisabled);
    mute->setWhatsThis("Disable the volume controls in this example.");
    fields->addRow("", mute);
    controls->addWidget(options);
    tabs->addTab(page, "Audio");

    auto *listPage = new QWidget;
    auto *listLayout = new QVBoxLayout(listPage);
    auto *filter = new QLineEdit;
    filter->setPlaceholderText("Find a sound");
    listLayout->addWidget(filter);
    auto *tree = new QTreeWidget;
    tree->setHeaderLabels({"Event", "Sound"});
    tree->setColumnWidth(0, 167);
    tree->setWhatsThis("Select a sample sound event. No files are played.");
    for (const auto &name : {"Windows", "Mail", "Explorer", "Messenger"}) {
        auto *root = new QTreeWidgetItem(tree, {name, ""});
        for (const auto &event : {"Notification", "Warning", "Error", "Question"})
            new QTreeWidgetItem(root, {event, QString(event) + ".wav"});
        root->setExpanded(true);
    }
    QObject::connect(filter, &QLineEdit::textChanged, tree, [tree](const QString &text) {
        for (int i = 0; i < tree->topLevelItemCount(); ++i) {
            auto *root = tree->topLevelItem(i);
            for (int j = 0; j < root->childCount(); ++j) {
                auto *child = root->child(j);
                child->setHidden(!child->text(0).contains(text, Qt::CaseInsensitive));
            }
        }
    });
    listLayout->addWidget(tree);
    tabs->addTab(listPage, "Sounds");

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel
                                        | QDialogButtonBox::Reset);
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    auto *reset = buttons->button(QDialogButtonBox::Reset);
    auto changed = [=] {
        reset->setEnabled(mute->isChecked() || !stereo->isChecked() || dial->value() != 68
                          || balance->value() || device->currentIndex() || !filter->text().isEmpty());
    };
    QObject::connect(dial, &QDial::valueChanged, &dialog, changed);
    QObject::connect(stereo, &QRadioButton::toggled, &dialog, changed);
    QObject::connect(mute, &QCheckBox::toggled, &dialog, changed);
    QObject::connect(balance, &QScrollBar::valueChanged, &dialog, changed);
    QObject::connect(device, &QComboBox::currentIndexChanged, &dialog, changed);
    QObject::connect(filter, &QLineEdit::textChanged, &dialog, changed);
    QObject::connect(reset, &QPushButton::clicked, &dialog, [=] {
        dial->setValue(68);
        balance->setValue(0);
        stereo->setChecked(true);
        mute->setChecked(false);
        device->setCurrentIndex(0);
        filter->clear();
    });
    changed();
    layout->addWidget(buttons);
    dialog.resize(391, 354);
    dialog.show();
    if (app.arguments().contains("--screenshots")) {
        QTimer::singleShot(350, &dialog, [&] {
            const bool audioSaved = dialog.grab().save("Audio.png");
            tabs->setCurrentIndex(1);
            const bool soundsSaved = dialog.grab().save("Sounds.png");
            app.exit(audioSaved && soundsSaved ? 0 : 1);
        });
    }
    return app.exec();
}
