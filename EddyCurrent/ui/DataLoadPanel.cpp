// DataLoadPanel.cpp
#include "DataLoadPanel.h"
#include "AppStyle.h"
#include "StoragePathManager.h"
#include "ElaDoubleSpinBox.h"
#include "ElaToggleSwitch.h"

#include <QFileInfo>
#include <QFileDialog>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>
#include <QFormLayout>
#include <QAbstractSpinBox>
#include <QSignalBlocker>

namespace {
void applyDataLoadTheme(QWidget *root)
{
    if (!root) {
        return;
    }

    const auto frames = root->findChildren<QFrame *>();
    for (QFrame *frame : frames) {
        if (!frame) {
            continue;
        }
        const QString role = frame->property("appStyleRole").toString();
        if (role == QLatin1String("transparentFrame")) {
            frame->setStyleSheet(AppStyle::transparentFrame());
        } else if (role == QLatin1String("card")) {
            frame->setStyleSheet(AppStyle::card());
        }
    }

    const auto labels = root->findChildren<QLabel *>();
    for (QLabel *label : labels) {
        if (!label) {
            continue;
        }
        const QString role = label->property("appStyleRole").toString();
        if (role == QLatin1String("pageTitle")) {
            label->setStyleSheet(AppStyle::pageTitle());
        } else if (role == QLatin1String("sectionTitle")) {
            label->setStyleSheet(AppStyle::sectionTitle());
        } else if (role == QLatin1String("formLabel")) {
            label->setStyleSheet(AppStyle::formLabel());
        } else if (role == QLatin1String("formLabelProminent")) {
            label->setStyleSheet(AppStyle::formLabel(true));
        }
    }

    const auto widgets = root->findChildren<QWidget *>();
    for (QWidget *widget : widgets) {
        if (!widget) {
            continue;
        }
        const QString role = widget->property("appStyleRole").toString();
        if (role == QLatin1String("optionCard")) {
            widget->setStyleSheet(AppStyle::optionCard());
        } else if (role == QLatin1String("insetCard")) {
            widget->setStyleSheet(AppStyle::insetCard());
        }
    }

    const auto edits = root->findChildren<QLineEdit *>();
    for (QLineEdit *edit : edits) {
        if (edit && edit->property("appStyleRole").toString() == QLatin1String("inputField")) {
            edit->setStyleSheet(AppStyle::inputField());
        }
    }

    const auto buttons = root->findChildren<QPushButton *>();
    for (QPushButton *button : buttons) {
        if (button && button->property("appStyleRole").toString() == QLatin1String("chipButton")) {
            button->setStyleSheet(AppStyle::chipButton());
        }
    }
}
}

DataLoadPanel::DataLoadPanel(QWidget *parent)
    : QWidget(parent)
{
    buildUi();
}

void DataLoadPanel::setImportFilterEnabled(bool enabled)
{
    if (!m_importFilterSwitch) {
        return;
    }
    const QSignalBlocker blocker(m_importFilterSwitch);
    m_importFilterSwitch->setIsToggled(enabled);
}

bool DataLoadPanel::importFilterEnabled() const
{
    return m_importFilterSwitch && m_importFilterSwitch->getIsToggled();
}

void DataLoadPanel::setImportFilterCutoff(double value)
{
    if (!m_importFilterCutoff) {
        return;
    }
    const QSignalBlocker blocker(m_importFilterCutoff);
    m_importFilterCutoff->setValue(value);
}

double DataLoadPanel::importFilterCutoff() const
{
    return m_importFilterCutoff ? m_importFilterCutoff->value() : 20.0;
}

void DataLoadPanel::buildUi()
{
    auto *pageLayout = new QVBoxLayout(this);
    pageLayout->setContentsMargins(0, 0, 0, 0);
    pageLayout->setSpacing(0);

    auto *scrollArea = new QScrollArea(this);
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scrollArea->setStyleSheet(AppStyle::scrollArea());
    pageLayout->addWidget(scrollArea);

    auto *content = new QWidget(scrollArea);
    content->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Minimum);
    scrollArea->setWidget(content);

    auto *layout = new QVBoxLayout(content);
    layout->setContentsMargins(18, 18, 18, 18);
    layout->setSpacing(12);

    // --- Page header ---
    auto *headerCard = new QFrame(content);
    headerCard->setProperty("appStyleRole", "transparentFrame");
    headerCard->setStyleSheet(AppStyle::transparentFrame());
    auto *headerLayout = new QVBoxLayout(headerCard);
    headerLayout->setContentsMargins(0, 0, 0, 4);
    headerLayout->setSpacing(6);
    auto *title = new QLabel(QStringLiteral("数据加载"), headerCard);
    title->setProperty("appStyleRole", "pageTitle");
    title->setStyleSheet(AppStyle::pageTitle());
    headerLayout->addWidget(title);
    layout->addWidget(headerCard);

    // --- File card ---
    auto *fileCard = new QFrame(content);
    fileCard->setProperty("card", true);
    fileCard->setProperty("appStyleRole", "card");
    fileCard->setStyleSheet(AppStyle::card());
    auto *fileLayout = new QVBoxLayout(fileCard);
    fileLayout->setContentsMargins(16, 16, 16, 16);
    fileLayout->setSpacing(12);

    auto *fileTitle = new QLabel(QStringLiteral("CSV 文件"), fileCard);
    fileTitle->setProperty("appStyleRole", "sectionTitle");
    fileTitle->setStyleSheet(AppStyle::sectionTitle());
    fileLayout->addWidget(fileTitle);

    m_csvPathEdit = new QLineEdit(fileCard);
    m_csvPathEdit->setProperty("appStyleRole", "inputField");
    m_csvPathEdit->setReadOnly(true);
    m_csvPathEdit->setPlaceholderText(QStringLiteral("请选择通道数据 CSV 文件"));
    m_csvPathEdit->setStyleSheet(AppStyle::inputField());
    fileLayout->addWidget(m_csvPathEdit);

    auto *buttonRow  = new QHBoxLayout();
    auto *browseBtn  = new QPushButton(QStringLiteral("选择 CSV"), fileCard);
    browseBtn->setProperty("appStyleRole", "chipButton");
    browseBtn->setStyleSheet(AppStyle::chipButton());
    buttonRow->addWidget(browseBtn);
    buttonRow->addStretch();
    fileLayout->addLayout(buttonRow);

    layout->addWidget(fileCard);

    auto *filterCard = new QFrame(content);
    filterCard->setProperty("card", true);
    filterCard->setProperty("appStyleRole", "card");
    filterCard->setStyleSheet(AppStyle::card());
    auto *filterCardLayout = new QVBoxLayout(filterCard);
    filterCardLayout->setContentsMargins(16, 16, 16, 16);
    filterCardLayout->setSpacing(12);

    auto *filterTitle = new QLabel(QStringLiteral("显示滤波"), filterCard);
    filterTitle->setProperty("appStyleRole", "sectionTitle");
    filterTitle->setStyleSheet(AppStyle::sectionTitle());
    filterCardLayout->addWidget(filterTitle);

    auto *filterRow = new QWidget(filterCard);
    filterRow->setProperty("appStyleRole", "optionCard");
    filterRow->setStyleSheet(AppStyle::optionCard());
    auto *filterRowLayout = new QHBoxLayout(filterRow);
    filterRowLayout->setContentsMargins(12, 12, 12, 12);
    filterRowLayout->setSpacing(12);

    auto *filterName = new QLabel(QStringLiteral("导入滤波器"), filterRow);
    filterName->setProperty("appStyleRole", "sectionTitle");
    filterName->setStyleSheet(AppStyle::sectionTitle());

    m_importFilterSwitch = new ElaToggleSwitch(filterRow);
    m_importFilterSwitch->setFixedSize(44, 24);
    m_importFilterSwitch->setIsToggled(false);

    filterRowLayout->addWidget(filterName, 1);
    filterRowLayout->addWidget(m_importFilterSwitch, 0, Qt::AlignVCenter | Qt::AlignRight);
    filterCardLayout->addWidget(filterRow);

    auto *cutoffCard = new QWidget(filterCard);
    cutoffCard->setProperty("appStyleRole", "insetCard");
    cutoffCard->setStyleSheet(AppStyle::insetCard());
    auto *cutoffForm = new QFormLayout(cutoffCard);
    cutoffForm->setContentsMargins(12, 12, 12, 12);
    cutoffForm->setHorizontalSpacing(12);
    cutoffForm->setVerticalSpacing(12);
    cutoffForm->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);

    m_importFilterCutoff = new ElaDoubleSpinBox(cutoffCard);
    m_importFilterCutoff->setRange(1.0, 95.0);
    m_importFilterCutoff->setDecimals(1);
    m_importFilterCutoff->setSingleStep(1.0);
    m_importFilterCutoff->setValue(20.0);
    m_importFilterCutoff->setSuffix(QStringLiteral(""));
    m_importFilterCutoff->setButtonSymbols(QAbstractSpinBox::NoButtons);
    m_importFilterCutoff->setFixedHeight(36);
    m_importFilterCutoff->setMinimumWidth(140);
    cutoffForm->addRow(QStringLiteral("滤波系数"), m_importFilterCutoff);
    if (auto *lbl = cutoffForm->labelForField(m_importFilterCutoff)) {
        lbl->setProperty("appStyleRole", "formLabelProminent");
        lbl->setStyleSheet(AppStyle::formLabel(true));
    }
    filterCardLayout->addWidget(cutoffCard);

    layout->addWidget(filterCard);
    layout->addStretch();

    connect(browseBtn, &QPushButton::clicked, this, [this]() {
        QString defaultPath = StoragePathManager::csvDirectory();
        const QString currentPath = selectedFilePath();
        if (!currentPath.isEmpty()) {
            const QFileInfo info(currentPath);
            if (info.exists()) {
                defaultPath = info.isDir() ? info.absoluteFilePath()
                                           : info.absolutePath();
            }
        }

        const QString path = QFileDialog::getOpenFileName(
            this,
            QStringLiteral("选择通道数据 CSV 文件"),
            defaultPath,
            QStringLiteral("CSV Files (*.csv);;All Files (*.*)"));
        if (path.isEmpty()) return;
        m_csvPathEdit->setText(path);
        emit csvFileSelected(path);
        emit loadCsvRequested(path);
    });
    connect(m_importFilterSwitch, &ElaToggleSwitch::toggled, this, [this](bool checked) {
        emit importFilterToggled(checked);
    });
    connect(m_importFilterCutoff,
            qOverload<double>(&ElaDoubleSpinBox::valueChanged),
            this,
            [this](double value) { emit importFilterCutoffChanged(value); });

    refreshTheme();
}

void DataLoadPanel::refreshTheme()
{
    applyDataLoadTheme(this);
}

QString DataLoadPanel::selectedFilePath() const
{
    return m_csvPathEdit ? m_csvPathEdit->text().trimmed() : QString();
}
