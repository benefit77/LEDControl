#ifndef MODEDIALOG_H
#define MODEDIALOG_H

#include <QDialog>

class QLineEdit;
class QRadioButton;

class ModeDialog : public QDialog
{
    Q_OBJECT

public:
    explicit ModeDialog(int channel, int currentMode, int currentFlashMs,
                        QWidget *parent = nullptr);

    int selectedMode() const;
    int flashDurationMs() const;

private slots:
    void updateFlashControl();

private:
    QRadioButton *m_normalRadio;
    QRadioButton *m_triggerRadio;
    QRadioButton *m_flashRadio;
    QLineEdit *m_flashEdit;
};

#endif // MODEDIALOG_H
