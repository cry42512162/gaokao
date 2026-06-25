#pragma once

#include <QDialog>
#include <QComboBox>
#include <QLabel>

class SubjectDialog : public QDialog {
    Q_OBJECT
public:
    explicit SubjectDialog(QWidget* parent = nullptr);

    QString primarySubject() const;
    QString secondarySubject1() const;
    QString secondarySubject2() const;

private:
    void setupUi();

    QComboBox* m_primaryCombo = nullptr;
    QComboBox* m_secCombo1 = nullptr;
    QComboBox* m_secCombo2 = nullptr;
};
