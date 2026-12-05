#include "modedialog.h"

#include <QDialogButtonBox>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QIntValidator>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QVBoxLayout>

ModeDialog::ModeDialog(int channel, int currentMode, int currentFlashMs, QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(QStringLiteral("Set Mode"));
    setModal(true);
    setMinimumWidth(280);

    QGroupBox *modeGroup = new QGroupBox(QStringLiteral("通道 %1 的模式").arg(channel), this);
    m_normalRadio = new QRadioButton(QStringLiteral("常亮"), modeGroup);
    m_triggerRadio = new QRadioButton(QStringLiteral("外部触发"), modeGroup);
    m_flashRadio = new QRadioButton(QStringLiteral("频闪"), modeGroup);

    if (currentMode == 1)
        m_triggerRadio->setChecked(true);
    else if (currentMode == 2)
        m_flashRadio->setChecked(true);
    else
        m_normalRadio->setChecked(true);

    QVBoxLayout *modeLayout = new QVBoxLayout(modeGroup);
    modeLayout->addWidget(m_normalRadio);
    modeLayout->addWidget(m_triggerRadio);
    modeLayout->addWidget(m_flashRadio);

    m_flashEdit = new QLineEdit(QString::number(currentFlashMs), this);
    m_flashEdit->setValidator(new QIntValidator(0, 255, this));
    m_flashEdit->setFixedWidth(66);

    QHBoxLayout *timeRow = new QHBoxLayout();
    timeRow->addWidget(new QLabel(QStringLiteral("频闪时间:"), this));
    timeRow->addWidget(m_flashEdit);
    timeRow->addWidget(new QLabel(QStringLiteral("ms"), this));
    timeRow->addStretch(1);

    QDialogButtonBox *buttons = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    buttons->button(QDialogButtonBox::Ok)->setText(QStringLiteral("确定"));
    buttons->button(QDialogButtonBox::Cancel)->setText(QStringLiteral("取消"));

    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->addWidget(modeGroup);
    layout->addLayout(timeRow);
    layout->addStretch(1);
    layout->addWidget(buttons);

    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(m_normalRadio, &QRadioButton::toggled, this, &ModeDialog::updateFlashControl);
    connect(m_triggerRadio, &QRadioButton::toggled, this, &ModeDialog::updateFlashControl);
    connect(m_flashRadio, &QRadioButton::toggled, this, &ModeDialog::updateFlashControl);
    updateFlashControl();
}

int ModeDialog::selectedMode() const
{
    if (m_triggerRadio->isChecked())
        return 1;
    if (m_flashRadio->isChecked())
        return 2;
    return 0;
}

int ModeDialog::flashDurationMs() const
{
    return m_flashEdit->text().toInt();
}

void ModeDialog::updateFlashControl()
{
    m_flashEdit->setEnabled(m_flashRadio->isChecked());
}
