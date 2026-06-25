#include "ui/DashboardWidget.h"
#include "utils/Constants.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QFrame>
#include <QLineEdit>
#include <QPushButton>

DashboardWidget::DashboardWidget(QWidget* parent)
    : QWidget(parent)
{
    setupUi();
}

void DashboardWidget::setupUi() {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(40, 30, 40, 30);
    layout->setSpacing(20);

    // Welcome
    m_welcomeLabel = new QLabel;
    m_welcomeLabel->setStyleSheet("font-size: 24px; font-weight: bold; color: #2c3e50;");
    layout->addWidget(m_welcomeLabel);

    auto* subtitle = new QLabel("快速查看数据概览，开始规划分析");
    subtitle->setStyleSheet("font-size: 14px; color: #7f8c8d; margin-bottom: 10px;");
    layout->addWidget(subtitle);

    // ─── Stats cards ─────────────────────────────────────────
    auto* cardsLayout = new QHBoxLayout;
    cardsLayout->setSpacing(20);

    // Card: college count
    auto* card1 = new QFrame;
    card1->setFrameStyle(QFrame::StyledPanel);
    card1->setStyleSheet("QFrame { background: white; border-radius: 8px; padding: 20px; "
                         "border: 1px solid #e0e0e0; }");
    auto* card1Layout = new QVBoxLayout(card1);
    auto* card1Title = new QLabel("收录院校");
    card1Title->setStyleSheet("color: #7f8c8d; font-size: 13px;");
    m_collegeCountLabel = new QLabel("—");
    m_collegeCountLabel->setStyleSheet("font-size: 36px; font-weight: bold; color: #3377cc;");
    card1Layout->addWidget(card1Title);
    card1Layout->addWidget(m_collegeCountLabel);
    cardsLayout->addWidget(card1);

    // Card: year range
    auto* card2 = new QFrame;
    card2->setFrameStyle(QFrame::StyledPanel);
    card2->setStyleSheet("QFrame { background: white; border-radius: 8px; padding: 20px; "
                         "border: 1px solid #e0e0e0; }");
    auto* card2Layout = new QVBoxLayout(card2);
    auto* card2Title = new QLabel("数据年份");
    card2Title->setStyleSheet("color: #7f8c8d; font-size: 13px;");
    m_yearRangeLabel = new QLabel("—");
    m_yearRangeLabel->setStyleSheet("font-size: 36px; font-weight: bold; color: #27ae60;");
    card2Layout->addWidget(card2Title);
    card2Layout->addWidget(m_yearRangeLabel);
    cardsLayout->addWidget(card2);

    // Card: province
    auto* card3 = new QFrame;
    card3->setFrameStyle(QFrame::StyledPanel);
    card3->setStyleSheet("QFrame { background: white; border-radius: 8px; padding: 20px; "
                         "border: 1px solid #e0e0e0; }");
    auto* card3Layout = new QVBoxLayout(card3);
    auto* card3Title = new QLabel("当前省份");
    card3Title->setStyleSheet("color: #7f8c8d; font-size: 13px;");
    auto* card3Value = new QLabel("广东省");
    card3Value->setStyleSheet("font-size: 36px; font-weight: bold; color: #e67e22;");
    card3Layout->addWidget(card3Title);
    card3Layout->addWidget(card3Value);
    cardsLayout->addWidget(card3);

    layout->addLayout(cardsLayout);

    // ─── Quick search ────────────────────────────────────────
    auto* searchGroup = new QGroupBox("快速查询");
    searchGroup->setStyleSheet("QGroupBox { font-size: 14px; font-weight: bold; "
                               "border: 1px solid #ddd; border-radius: 6px; "
                               "margin-top: 10px; padding-top: 20px; } "
                               "QGroupBox::title { subcontrol-origin: margin; "
                               "left: 12px; padding: 0 6px; }");
    auto* searchLayout = new QHBoxLayout(searchGroup);
    auto* searchInput = new QLineEdit;
    searchInput->setPlaceholderText("输入院校名称快速查询...");
    searchInput->setStyleSheet("padding: 12px; font-size: 15px; border: 1px solid #ccc; "
                               "border-radius: 6px;");
    auto* searchBtn = new QPushButton("查询");
    searchBtn->setStyleSheet("QPushButton { background: #3377cc; color: white; "
                             "padding: 12px 30px; border-radius: 6px; font-size: 14px; "
                             "font-weight: bold; } "
                             "QPushButton:hover { background: #2868b0; }");
    searchLayout->addWidget(searchInput);
    searchLayout->addWidget(searchBtn);
    layout->addWidget(searchGroup);

    connect(searchBtn, &QPushButton::clicked, this, [this, searchInput]() {
        emit quickSearchRequested(searchInput->text().trimmed());
    });
    connect(searchInput, &QLineEdit::returnPressed, this, [this, searchInput]() {
        emit quickSearchRequested(searchInput->text().trimmed());
    });

    layout->addStretch();
}

void DashboardWidget::refresh(int collegeCount, int minYear, int maxYear) {
    m_welcomeLabel->setText("欢迎使用高考志愿规划师助手");
    m_collegeCountLabel->setText(QString::number(collegeCount));
    if (minYear > 0 && maxYear > 0) {
        m_yearRangeLabel->setText(QString("%1-%2").arg(minYear).arg(maxYear));
    } else {
        m_yearRangeLabel->setText("—");
    }
}
