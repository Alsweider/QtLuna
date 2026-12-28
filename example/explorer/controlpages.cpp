// SPDX-License-Identifier: BSD-3-Clause
// Copyright (c) 2026 Alsweider
#include "pagebuilders.h"

#include <QAbstractButton>
#include <QAbstractSlider>
#include <QAbstractSpinBox>
#include <QAction>
#include <QCalendarWidget>
#include <QCheckBox>
#include <QComboBox>
#include <QCommandLinkButton>
#include <QDate>
#include <QDateEdit>
#include <QDateTime>
#include <QDateTimeEdit>
#include <QDial>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFontComboBox>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QKeySequenceEdit>
#include <QLCDNumber>
#include <QLabel>
#include <QLineEdit>
#include <QListView>
#include <QMenu>
#include <QPainter>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QRadioButton>
#include <QScrollBar>
#include <QSlider>
#include <QSpinBox>
#include <QSplitter>
#include <QStringList>
#include <QStyle>
#include <QStyledItemDelegate>
#include <QStyleOptionButton>
#include <QTextBrowser>
#include <QTextEdit>
#include <QTime>
#include <QTimeEdit>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWidget>

namespace ExplorerPages {

// Frozen samples complement the real controls below. The same QStyle paints both.
class ButtonStates : public QWidget
{
public:
    QSize sizeHint() const override { return {480, 28}; }
    void paintEvent(QPaintEvent *) override
    {
        QPainter paint(this);
        const QStringList labels{"Normal", "Hover", "Pressed", "Focused", "Disabled"};
        for (int i = 0; i < labels.size(); ++i) {
            QStyleOptionButton opt;
            opt.initFrom(this);
            opt.rect =
                style()->visualRect(layoutDirection(), rect(),
                                    QRect(i * width() / 5 + 2, 1, width() / 5 - 4, height() - 2));
            opt.text = labels[i];
            opt.state = QStyle::State_Raised;
            if (isEnabled() && i != 4) {
                opt.state |= QStyle::State_Enabled;
                if (i == 1)
                    opt.state |= QStyle::State_MouseOver;
                if (i == 2)
                    opt.state = QStyle::State_Enabled | QStyle::State_Sunken;
                if (i == 3) {
                    opt.state |= QStyle::State_HasFocus | QStyle::State_KeyboardFocusChange;
                    opt.features |= QStyleOptionButton::DefaultButton;
                }
            } else {
                opt.palette.setCurrentColorGroup(QPalette::Disabled);
            }
            style()->drawControl(QStyle::CE_PushButton, &opt, &paint, this);
        }
    }
};

void buttons(QVBoxLayout *page)
{
    auto *top = section(page, "Push button states");
    auto *states = new ButtonStates;
    states->setFixedHeight(states->sizeHint().height());
    top->addWidget(states, 0, 0, 1, 4);
    auto *normal = new QPushButton("&Default");
    normal->setDefault(true);
    auto *toggle = new QPushButton("Toggle");
    toggle->setCheckable(true);
    toggle->setChecked(true);
    auto *menu = new QPushButton("Options");
    menu->setMenu(sampleMenu(menu));
    auto *flat = new QPushButton("Flat");
    flat->setFlat(true);
    top->addWidget(normal, 1, 0);
    top->addWidget(toggle, 1, 1);
    top->addWidget(menu, 1, 2);
    top->addWidget(flat, 1, 3);
    auto *choices = section(page, "Check boxes and radio buttons");
    for (int i = 0; i < 4; ++i) {
        auto *check = new QCheckBox(QStringList{"Unchecked", "Checked", "Mixed", "Disabled"}[i]);
        check->setCheckState(i == 2 ? Qt::PartiallyChecked : i ? Qt::Checked : Qt::Unchecked);
        check->setEnabled(i != 3);
        choices->addWidget(check, 0, i);
        auto *radio = new QRadioButton(QStringList{"Stereo", "Mono", "Surround", "Unavailable"}[i]);
        radio->setChecked(i == 0);
        radio->setEnabled(i != 3);
        choices->addWidget(radio, 1, i);
    }
    auto *tools = section(page, "Tool buttons and command links");
    for (int i = 0; i < 3; ++i) {
        auto *tool = new QToolButton;
        tool->setText(QStringList{"Open", "Pinned", "More"}[i]);
        tool->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        tool->setIcon(
            tool->style()->standardIcon(i == 0 ? QStyle::SP_DirOpenIcon : QStyle::SP_FileIcon));
        tool->setAutoRaise(i == 1);
        tool->setCheckable(i == 1);
        tool->setChecked(i == 1);
        if (i == 2) {
            tool->setPopupMode(QToolButton::MenuButtonPopup);
            tool->setMenu(sampleMenu(tool));
        }
        tools->addWidget(tool, 0, i);
    }
    tools->addWidget(new QCommandLinkButton("Command link", "A Qt control with a secondary label."),
                     0, 3);
    auto *result = new QLabel("Choose a button to try it.");
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel |
                                         QDialogButtonBox::Apply);
    tools->addWidget(result, 1, 0, 1, 3);
    tools->addWidget(buttons, 1, 3);
    for (auto *b : page->parentWidget()->findChildren<QAbstractButton *>())
        QObject::connect(b, &QAbstractButton::clicked, result,
                         [result, b] { result->setText("Last choice: " + b->text().remove('&')); });
    page->addStretch();
}

void inputs(QVBoxLayout *page)
{
    auto *text = section(page, "Text and keyboard input");
    for (int i = 0; i < 4; ++i) {
        auto *line =
            new QLineEdit(QStringList{"Edit this text", "Example", "Read only", "Unavailable"}[i]);
        line->setClearButtonEnabled(i == 0);
        if (i == 1)
            line->setEchoMode(QLineEdit::Password);
        line->setReadOnly(i == 2);
        line->setDisabled(i == 3);
        text->addWidget(line, i / 2, i % 2);
    }
    text->addWidget(new QLabel("Keyboard shortcut"), 2, 0);
    text->addWidget(new QKeySequenceEdit(QKeySequence("Ctrl+Shift+L")), 2, 1);
    auto *fields = section(page, "Lists, fonts and numeric fields");
    for (int i = 0; i < 2; ++i) {
        auto *combo = new QComboBox;
        combo->setEditable(i);
        combo->addItems({"Luna Blue", "Windows Classic", "High Contrast"});
        fields->addWidget(combo, 0, i);
        auto *spin = new QSpinBox;
        spin->setValue(i ? 99 : 0);
        spin->setSuffix(" %");
        if (i)
            spin->setButtonSymbols(QAbstractSpinBox::PlusMinus);
        fields->addWidget(spin, 1, i);
    }
    // Loading every installed typeface while scrolling can stall the GUI.
    // Keep family names readable and render only the selected font below.
    auto *fonts = new QFontComboBox;
    fonts->setItemDelegate(new QStyledItemDelegate(fonts));
    if (auto *list = qobject_cast<QListView *>(fonts->view()))
        list->setUniformItemSizes(true);
    fields->addWidget(fonts, 2, 0);
    auto *number = new QDoubleSpinBox;
    number->setValue(12.75);
    number->setSingleStep(.25);
    fields->addWidget(number, 2, 1);
    auto *sample = new QLabel("The quick brown fox jumps over the lazy dog. 0123456789");
    sample->setObjectName("fontSample");
    sample->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    sample->setFont(fonts->currentFont());
    // The mouse wheel can also change the selection with the list closed.
    auto *preview = new QTimer(sample);
    preview->setSingleShot(true);
    preview->setInterval(120);
    QObject::connect(fonts, &QFontComboBox::currentFontChanged, preview, [preview] { preview->start(); });
    QObject::connect(preview, &QTimer::timeout, fonts, [fonts, sample] {
        sample->setFont(fonts->currentFont());
    });
    fields->addWidget(sample, 3, 0, 1, 2);
    page->addStretch();
}

void ranges(QVBoxLayout *page)
{
    auto *grid = section(page, "Volume");
    auto *dial = new QDial;
    dial->setRange(0, 100);
    dial->setNotchesVisible(true);
    dial->setFixedSize(94, 94);
    auto *lcd = new QLCDNumber(3);
    lcd->setMinimumSize(86, 42);
    auto *slider = new QSlider(Qt::Horizontal);
    slider->setRange(0, 100);
    slider->setTickPosition(QSlider::TicksBelow);
    slider->setTickInterval(10);
    auto *scroll = new QScrollBar(Qt::Horizontal);
    scroll->setRange(0, 100);
    auto *bar = new QProgressBar;
    bar->setAlignment(Qt::AlignCenter);
    auto *level = new QProgressBar;
    level->setOrientation(Qt::Vertical);
    level->setTextVisible(false);
    grid->addWidget(dial, 0, 0, 3, 1);
    grid->addWidget(lcd, 0, 1, 3, 1);
    grid->addWidget(slider, 0, 2);
    grid->addWidget(scroll, 1, 2);
    grid->addWidget(bar, 2, 2);
    grid->addWidget(level, 0, 3, 3, 1);
    grid->setColumnStretch(2, 1);
    QObject::connect(dial, &QDial::valueChanged, lcd, qOverload<int>(&QLCDNumber::display));
    for (auto *item : {bar, level})
        QObject::connect(dial, &QDial::valueChanged, item, &QProgressBar::setValue);
    for (QAbstractSlider *item : QList<QAbstractSlider *>{slider, scroll}) {
        QObject::connect(item, &QAbstractSlider::valueChanged, dial, &QDial::setValue);
        QObject::connect(dial, &QDial::valueChanged, item, &QAbstractSlider::setValue);
    }
    dial->setValue(68);
    auto *variants = section(page, "Limits, reverse direction and busy state");
    for (int i = 0; i < 4; ++i) {
        auto *progress = new QProgressBar;
        progress->setRange(0, i == 3 ? 0 : 100);
        progress->setInvertedAppearance(i == 1);
        progress->setValue(i == 2 ? 100 : i == 1 ? 35 : 0);
        progress->setTextVisible(false);
        variants->addWidget(new QLabel(QStringList{"Empty", "Inverted", "Complete", "Busy"}[i]), i,
                            0);
        variants->addWidget(progress, i, 1);
    }
    variants->setColumnStretch(1, 1);
    auto *wrap = new QDial;
    wrap->setWrapping(true);
    wrap->setNotchesVisible(true);
    wrap->setValue(24);
    variants->addWidget(wrap, 0, 2, 4, 1);
    variants->addWidget(new QSlider(Qt::Vertical), 0, 3, 4, 1);
    variants->addWidget(new QScrollBar(Qt::Vertical), 0, 4, 4, 1);
    auto *styles = new QHBoxLayout;
    variants->addLayout(styles, 4, 0, 1, 5);
    for (int i = 0; i < 3; ++i) {
        auto *digits = new QLCDNumber(5);
        digits->setSegmentStyle(QLCDNumber::SegmentStyle(i));
        digits->display("12:34");
        digits->setMinimumHeight(36);
        styles->addWidget(digits);
    }
    page->addStretch();
}

void dates(QVBoxLayout *page)
{
    const QDate day(2001, 10, 25);
    auto *grid = section(page, "Date and time");
    auto *date = new QDateEdit(day);
    date->setCalendarPopup(true);
    auto *time = new QTimeEdit(QTime(12, 30, 0));
    time->setDisplayFormat("hh:mm:ss AP");
    auto *stamp = new QDateTimeEdit(QDateTime(day, time->time()));
    grid->addWidget(date, 0, 0);
    grid->addWidget(time, 0, 1);
    grid->addWidget(stamp, 0, 2);
    auto *cal = new QCalendarWidget;
    cal->setSelectedDate(day);
    cal->setVerticalHeaderFormat(QCalendarWidget::NoVerticalHeader);
    grid->addWidget(cal, 1, 0, 1, 2);
    auto *format = new QCheckBox("Week numbers");
    auto *lines = new QCheckBox("Grid lines");
    auto *navigation = new QCheckBox("Month navigation");
    navigation->setChecked(true);
    auto *options = new QVBoxLayout;
    options->addWidget(format);
    options->addWidget(lines);
    options->addWidget(navigation);
    options->addStretch();
    grid->addLayout(options, 1, 2);
    QObject::connect(lines, &QCheckBox::toggled, cal, &QCalendarWidget::setGridVisible);
    QObject::connect(navigation, &QCheckBox::toggled, cal,
                     &QCalendarWidget::setNavigationBarVisible);
    QObject::connect(format, &QCheckBox::toggled, cal, [cal](bool on) {
        cal->setVerticalHeaderFormat(on ? QCalendarWidget::ISOWeekNumbers
                                        : QCalendarWidget::NoVerticalHeader);
    });
    QObject::connect(cal, &QCalendarWidget::selectionChanged, date,
                     [=] { date->setDate(cal->selectedDate()); });
    QObject::connect(date, &QDateEdit::dateChanged, cal, &QCalendarWidget::setSelectedDate);
    QObject::connect(date, &QDateEdit::dateChanged, stamp, &QDateTimeEdit::setDate);
    QObject::connect(time, &QTimeEdit::timeChanged, stamp, &QDateTimeEdit::setTime);
    QObject::connect(stamp, &QDateTimeEdit::dateChanged, date, &QDateEdit::setDate);
    QObject::connect(stamp, &QDateTimeEdit::timeChanged, time, &QTimeEdit::setTime);
    page->addStretch();
}

void editors(QVBoxLayout *page)
{
    auto *split = new QSplitter(Qt::Vertical);
    auto *edit = new QTextEdit(
        "<h3>Windows XP</h3><p>Try <b>bold</b>, <i>italic</i> or <u>underlined</u> text.</p>");
    auto *plain = new QPlainTextEdit(edit->toPlainText());
    plain->setReadOnly(true);
    QObject::connect(edit, &QTextEdit::textChanged, plain,
                     [=] { plain->setPlainText(edit->toPlainText()); });
    auto *browser = new QTextBrowser;
    browser->setHtml("<b>Text browser</b><p>This is a read-only document. "
                     "<a href='#details'>Jump to details</a></p><p><a name='details'></a>Press Tab "
                     "to move focus.</p>");
    split->addWidget(edit);
    split->addWidget(plain);
    split->addWidget(browser);
    page->addWidget(split);
}

} // namespace ExplorerPages
