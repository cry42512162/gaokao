#include "ui/SubjectDialog.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QFormLayout>
#include <QLabel>

SubjectDialog::SubjectDialog(QWidget* parent)
    : QDialog(parent)
{
    setupUi();
    setWindowTitle("选科设置");
    setFixedSize(340, 260);
}

void SubjectDialog::setupUi() {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 20, 24, 20);
    layout->setSpacing(10);

    auto* title = new QLabel("请选择你的高考选科");
    title->setStyleSheet("font-size: 16px; font-weight: bold; color: #2c3e50;");
    layout->addWidget(title);

    auto* desc = new QLabel("用于筛选符合选科要求的专业");
    desc->setStyleSheet("color: #888; font-size: 12px;");
    layout->addWidget(desc);

    auto* form = new QFormLayout;
    form->setSpacing(8);

    m_primaryCombo = new QComboBox;
    m_primaryCombo->addItems({"物理", "历史"});
    form->addRow("首选科目:", m_primaryCombo);

    m_secCombo1 = new QComboBox;
    m_secCombo1->addItems({"化学", "生物", "政治", "地理"});
    m_secCombo1->setCurrentIndex(0);
    form->addRow("再选科目1:", m_secCombo1);

    m_secCombo2 = new QComboBox;
    m_secCombo2->addItems({"生物", "化学", "政治", "地理"});
    m_secCombo2->setCurrentIndex(0);
    form->addRow("再选科目2:", m_secCombo2);

    layout->addLayout(form);
    layout->addStretch();

    auto* btnLayout = new QHBoxLayout;
    btnLayout->addStretch();
    auto* okBtn = new QPushButton("确定");
    okBtn->setDefault(true);
    okBtn->setStyleSheet("QPushButton { background: #3377cc; color: white; "
                         "padding: 8px 30px; border-radius: 4px; font-weight: bold; }");
    btnLayout->addWidget(okBtn);
    layout->addLayout(btnLayout);

    connect(okBtn, &QPushButton::clicked, this, &QDialog::accept);
}

QString SubjectDialog::primarySubject() const {
    return m_primaryCombo->currentText();
}

QString SubjectDialog::secondarySubject1() const {
    return m_secCombo1->currentText();
}

QString SubjectDialog::secondarySubject2() const {
    return m_secCombo2->currentText();
}
