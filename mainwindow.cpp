#include "mainwindow.h"
#include "databasemanager.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QTime>
#include <QDateTime>
#include <QMessageBox>
#include <QRandomGenerator>
#include <QtCharts/QValueAxis>
#include <QDebug>
#include <algorithm> // For std::max
#include <QStyleFactory> // For QStyleFactory
#include <QApplication> // Required for qApp

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_currentStep(1)
    , m_currentPressure(0)
    , m_maxPressure(0)
    , m_simulateData(false) // 默认不使用模拟数据
    , m_highestPressureInStep4(0)
{
    // 应用全局样式表
    QString styleSheet = R"(
        QMainWindow {
            background-color: #F4F4F4; /* Light grey background */
        }
        QWidget {
            font-family: "Segoe UI", Arial, sans-serif;
        }
        QLabel#pageTitleLabel {
            font-size: 20pt;
            font-weight: bold;
            color: #0078D4; /* Blue color for titles */
            padding-bottom: 15px;
            qproperty-alignment: 'AlignCenter';
        }
        QLabel {
            font-size: 11pt;
            color: #333333; /* Dark grey for text */
        }
        QLineEdit {
            font-size: 10pt;
            padding: 7px;
            border: 1px solid #BDBDBD;
            border-radius: 4px;
            background-color: #FFFFFF;
        }
        QLineEdit:read-only {
            background-color: #E9E9E9; /* Lighter grey for read-only */
            color: #555555;
        }
        QProgressBar {
            border: 1px solid #BDBDBD;
            border-radius: 4px;
            text-align: center;
            font-size: 10pt;
            color: #FFFFFF; /* White text on progress bar */
            background-color: #E0E0E0; /* Background of the bar track */
            min-height: 24px; /* Slightly taller progress bar */
        }
        QProgressBar::chunk {
            background-color: #0078D4; /* Blue progress chunk */
            border-radius: 3px;
            margin: 1px;
        }
        QPushButton {
            font-size: 11pt;
            font-weight: bold;
            padding: 10px 20px;
            background-color: #0078D4;
            color: white;
            border: none;
            border-radius: 4px;
            min-height: 32px;
        }
        QPushButton:hover {
            background-color: #005A9E; /* Darker blue on hover */
        }
        QPushButton:pressed {
            background-color: #004C87; /* Even darker blue when pressed */
        }
        QChartView {
            border: 1px solid #DCDCDC;
            border-radius: 4px;
        }
        QToolTip {
            font-size: 9pt;
            color: #ffffff;
            background-color: #555555;
            border: 1px solid #555555;
            border-radius: 3px;
        }
    )";
    qApp->setStyleSheet(styleSheet);

    // 获取新的ID和采集总ID
    m_currentId = DatabaseManager::instance().getNewId();
    m_currentCollectionId = DatabaseManager::instance().getCurrentCollectionId();
    
    // 创建计时器并启动 - 在创建UI之前初始化计时器
    m_startTime = QTime::currentTime();
    
    // 计时器更新定时器 - 修改更新频率为1秒
    m_timerUpdateTimer = new QTimer(this);
    m_timerUpdateTimer->setInterval(1000); // 设置为1秒
    connect(m_timerUpdateTimer, &QTimer::timeout, this, &MainWindow::updateTimer);
    
    // 数据记录定时器 (10s记录一次数据)
    m_dataRecordTimer = new QTimer(this);
    m_dataRecordTimer->setInterval(10000); // 确保每10秒记录一次
    connect(m_dataRecordTimer, &QTimer::timeout, this, &MainWindow::recordData);
    
    // 压力更新定时器 (仅用于模拟)
    if (m_simulateData) {
        m_pressureUpdateTimer = new QTimer(this);
        m_pressureUpdateTimer->setInterval(1000);
        connect(m_pressureUpdateTimer, &QTimer::timeout, this, &MainWindow::updatePressure);
    }
    
    // 创建堆叠部件
    m_stackedWidget = new QStackedWidget(this);
    setCentralWidget(m_stackedWidget);
    
    // 创建4个步骤的页面
    m_stackedWidget->addWidget(createStep1Widget());
    m_stackedWidget->addWidget(createStep2Widget());
    m_stackedWidget->addWidget(createStep3Widget());
    m_stackedWidget->addWidget(createStep4Widget());
    
    // 设置初始页面并初始化其控件 pointers and values
    setCurrentStep(1); // This will set m_currentStep and call findChilds
    
    // 设置窗口标题
    setWindowTitle("止血带数据采集软件");
    setMinimumSize(800, 700); // 设置窗口最小尺寸

    // 确保所有计时器开始
    m_timerUpdateTimer->start();
    m_dataRecordTimer->start();
    if (m_simulateData) {
        m_pressureUpdateTimer->start();
    }
    
    // 立即更新计时器显示 (setCurrentStep already updates it)
    // updateTimer(); 
    
    // 立即记录第一条数据
    recordData();
}

MainWindow::~MainWindow()
{
}

void MainWindow::updateTimer()
{
    // 计算从开始到现在的时间
    int elapsed = m_startTime.msecsTo(QTime::currentTime());
    QTime time(0, 0, 0);
    time = time.addMSecs(elapsed);
    QString timeText = time.toString("hh:mm:ss");
    
    // 更新显示 - 无条件更新，不再检查是否变化
    if (m_timerEdit) {
        m_timerEdit->setText(timeText);
        // m_timerEdit->repaint(); // Repaint is usually not needed, Qt handles it.
        // QApplication::processEvents(); // Avoid processEvents if possible.
    }
    
    // 检查是否需要切换步骤
    checkStepTransition();
}

// 添加一个辅助函数检查数据库连接
void MainWindow::checkDatabaseConnection()
{
    // 确保数据库连接有效
    if (!QSqlDatabase::database().isValid() || !QSqlDatabase::database().isOpen()) {
        // 尝试重新初始化数据库
        DatabaseManager::instance().initDatabase();
        qDebug() << "Database connection reestablished";
    }
}

void MainWindow::recordData()
{
    // 检查数据库连接
    checkDatabaseConnection();
    
    // 获取当前时间
    QString timeStr = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss");
    
    // 记录数据 - 添加采集总ID
    bool success = DatabaseManager::instance().recordData(
        m_currentId,
        m_currentCollectionId,
        timeStr,
        m_currentStep,
        m_currentPressure
    );
    
    if (success) {
        // 更新ID
        m_currentId = DatabaseManager::instance().getNewId();
        if (m_idEdit) {
            m_idEdit->setText(QString::number(m_currentId));
        }
        
        // 第四步更新图表
        if (m_currentStep == 4) {
            updatePressureChart();
        }
    } else {
        qDebug() << "Failed to record data at step:" << m_currentStep;
    }
}

void MainWindow::updatePressure()
{
    // 模拟压力变化
    if (m_simulateData) {
        if (m_currentStep == 1) {
            // 在第一步，压力缓慢增加
            m_currentPressure += QRandomGenerator::global()->bounded(50);
            if (m_currentPressure > 800) m_currentPressure = 800;
        } else if (m_currentStep == 2) {
            // 在第二步，压力增加到1000以上
            m_currentPressure += QRandomGenerator::global()->bounded(100);
            if (m_currentPressure > 1200) m_currentPressure = 1200;
        } else if (m_currentStep == 3) {
            // 在第三步，压力增加到2000以上
            m_currentPressure += QRandomGenerator::global()->bounded(150);
            if (m_currentPressure > 2200) m_currentPressure = 2200;
        } else if (m_currentStep == 4) {
            // 在第四步，压力开始下降
            if (m_currentPressure < 2300 && m_currentPressure < m_highestPressureInStep4 + 100 && QRandomGenerator::global()->bounded(100) > 30) { 
                 m_currentPressure += QRandomGenerator::global()->bounded(50);
            } else {
                 m_currentPressure -= QRandomGenerator::global()->bounded(100);
                 if (m_currentPressure < 0) m_currentPressure = 0;
            }

            if (m_currentPressure > m_highestPressureInStep4) {
                m_highestPressureInStep4 = m_currentPressure;
            } else if (m_highestPressureInStep4 > 0 && m_currentPressure <= m_highestPressureInStep4 * 0.5 && m_currentPressure > 0) {
                QMessageBox::information(this, "提示", "压力已减少50%，请检查止血效果!");
            }
        }
        
        // 更新压力显示
        if(m_pressureEdit)
            m_pressureEdit->setText(QString::number(m_currentPressure) + " mmHg");
        
        // 更新进度条 - 根据当前步骤设置不同的显示逻辑
        if (m_pressureBar) {
            if (m_currentStep == 3) { 
                m_pressureBar->setValue(std::max(1000, m_currentPressure));
            } else { 
                m_pressureBar->setValue(m_currentPressure);
            }
        }
        
        if (m_currentPressure > m_maxPressure) {
            m_maxPressure = m_currentPressure;
        }
    }
}

void MainWindow::step1Completed()
{
    // 第一步完成，进入第二步
    setCurrentStep(2);
}

void MainWindow::checkStepTransition()
{
    // 根据压力值检查是否需要进入下一步
    if (m_currentStep == 2 && m_currentPressure >= 1000) {
        setCurrentStep(3);
    } else if (m_currentStep == 3 && m_currentPressure >= 2000) {
        setCurrentStep(4);
    }
}

void MainWindow::manualUpdatePressure(const QString& pressureText)
{
    QString text = pressureText;
    text.remove(" mmHg");
    bool ok;
    int pressure = text.toInt(&ok);
    if (ok) {
        m_currentPressure = pressure;
        
        if (m_pressureEdit) { // Ensure m_pressureEdit is valid
             m_pressureEdit->setText(QString::number(m_currentPressure) + " mmHg"); // Update text field
        }

        if (m_pressureBar) {
            if (m_currentStep == 3) { 
                 m_pressureBar->setValue(std::max(1000, m_currentPressure));
            } else { 
                m_pressureBar->setValue(m_currentPressure);
            }
        }

        if (m_currentPressure > m_maxPressure) {
            m_maxPressure = m_currentPressure;
        }
        if (m_currentStep == 4) {
            if (m_currentPressure > m_highestPressureInStep4) {
                m_highestPressureInStep4 = m_currentPressure;
            } else if (m_highestPressureInStep4 > 0 && m_currentPressure <= m_highestPressureInStep4 * 0.5 && m_currentPressure > 0) {
                 QMessageBox::information(this, "提示", "压力已减少50%，请检查止血效果!");
            }
             if (m_currentStep == 4) updatePressureChart(); // Update chart if in step 4
        }
        
        checkStepTransition();
    }
}

void MainWindow::resetCollection()
{
    // 停止现有计时器
    if (m_timerUpdateTimer->isActive()) {
        m_timerUpdateTimer->stop();
    }
    
    // 重置计时器起始时间
    m_startTime = QTime::currentTime();
    
    // 重新启动计时器 - 设置为1秒步长
    m_timerUpdateTimer->start(1000); 
    
    // 重置压力
    m_currentPressure = 0;
    m_maxPressure = 0;
    m_highestPressureInStep4 = 0; 
    
    // 获取新ID
    m_currentId = DatabaseManager::instance().getNewId();
    
    // setCurrentStep(1) will be called by endCollection, which will refresh controls.
    // If resetCollection is called independently, ensure controls are updated.
    // For now, endCollection calls resetCollection then setCurrentStep(1).

    // 立即更新计时器显示 - 强制更新
    updateTimer(); // This will use m_timerEdit which should be set by subsequent setCurrentStep(1)
    
    // The following will be updated by setCurrentStep(1)
    // if (m_collectionIdEdit) {
    //     m_collectionIdEdit->setText(QString::number(m_currentCollectionId));
    // }
    // if (m_pressureEdit) {
    //     m_pressureEdit->setText(QString::number(m_currentPressure) + " mmHg");
    // }
    // if (m_pressureBar) { 
    //     m_pressureBar->setValue(m_currentPressure);
    // }
}

void MainWindow::updatePressureChart()
{
    // 在第四步更新图表
    if (m_currentStep == 4 && m_series) {
        static int timePoint = 0;
        m_series->append(timePoint++, m_currentPressure);
        
        // 动态调整坐标轴 - 使用非过时的API
        auto axes = m_chartView->chart()->axes(Qt::Vertical);
        if (!axes.isEmpty()) {
            QValueAxis *axisY = qobject_cast<QValueAxis*>(axes.first());
            if (axisY && m_currentPressure > axisY->max()) {
                axisY->setMax(m_currentPressure * 1.1);
            }
        }
        
        axes = m_chartView->chart()->axes(Qt::Horizontal);
        if (!axes.isEmpty()) {
            QValueAxis *axisX = qobject_cast<QValueAxis*>(axes.first());
            if (axisX && timePoint > axisX->max()) {
                axisX->setMax(timePoint + 10);
            }
        }
    }
}

QWidget* MainWindow::createStep1Widget()
{
    QWidget* widget = new QWidget();
    QVBoxLayout* layout = new QVBoxLayout(widget);
    layout->setSpacing(20); // 增加布局间距
    layout->setContentsMargins(25, 25, 25, 25); // 设置边距
    
    // 标题
    QLabel* titleLabel = new QLabel("固定止血带");
    titleLabel->setObjectName("pageTitleLabel"); // 应用样式表中的特定样式
    layout->addWidget(titleLabel);
    
    // 图片
    QLabel* imageLabel = new QLabel();
    imageLabel->setPixmap(QPixmap(":/images/step1.png").scaled(400, 300, Qt::KeepAspectRatio, Qt::SmoothTransformation)); // 使用平滑变换
    imageLabel->setAlignment(Qt::AlignCenter);
    layout->addWidget(imageLabel);
    
    // 输入区域
    QGridLayout* inputLayout = new QGridLayout();
    
    // 压力输入框
    QLabel* pressureLabelText = new QLabel("当前压力:");
    QLineEdit* pressureEdit = new QLineEdit("0 mmHg"); // Local variable
    pressureEdit->setObjectName("pressureEdit");
    pressureEdit->installEventFilter(this); 
    
    QFont labelFont;
    labelFont.setPointSize(11); // 统一标签字体大小
    pressureLabelText->setFont(labelFont);
    
    if (!m_simulateData) {
        pressureEdit->setReadOnly(false);
        connect(pressureEdit, &QLineEdit::editingFinished, [this]() {
            if (!m_pressureEdit) return;
            QString text = m_pressureEdit->text();
            text.remove(" mmHg");
            bool ok;
            int pressure = text.toInt(&ok);
            if (ok) {
                m_currentPressure = pressure;
                if (m_currentPressure > m_maxPressure) m_maxPressure = m_currentPressure;
                if(m_pressureBar) m_pressureBar->setValue(m_currentPressure);
            }
            if (!m_pressureEdit->text().contains("mmHg")) {
                m_pressureEdit->setText(text + " mmHg");
            }
        });
    } else {
        pressureEdit->setReadOnly(true);
    }
    
    // 压力进度条 - 设置固定范围0-1000
    QProgressBar* pressureBar = new QProgressBar();
    pressureBar->setObjectName("pressureBar");
    pressureBar->setMinimum(0);
    pressureBar->setMaximum(1000); 
    pressureBar->setValue(0);
    
    // 计时器
    QLabel* timerLabelText = new QLabel("计时器总时长:");
    QLineEdit* timerEdit = new QLineEdit("00:00:00"); // Local variable
    timerEdit->setObjectName("timerEdit");
    timerEdit->setReadOnly(true);
    
    // 采集总ID显示
    QLabel* collectionIdLabelText = new QLabel("采集总ID:");
    QLineEdit* collectionIdEdit = new QLineEdit(QString::number(m_currentCollectionId)); // Local
    collectionIdEdit->setObjectName("collectionIdEdit");
    collectionIdEdit->setReadOnly(true); 
    
    // ID显示
    QLabel* idLabelText = new QLabel("数据ID:");
    QLineEdit* idEdit = new QLineEdit(QString::number(m_currentId)); // Local
    idEdit->setObjectName("idEdit");
    idEdit->setReadOnly(true); 
    
    inputLayout->addWidget(pressureLabelText, 0, 0);
    inputLayout->addWidget(pressureEdit, 0, 1);
    inputLayout->addWidget(pressureBar, 1, 0, 1, 2);
    inputLayout->addWidget(timerLabelText, 2, 0);
    inputLayout->addWidget(timerEdit, 2, 1);
    inputLayout->addWidget(collectionIdLabelText, 3, 0);
    inputLayout->addWidget(collectionIdEdit, 3, 1);
    inputLayout->addWidget(idLabelText, 4, 0);
    inputLayout->addWidget(idEdit, 4, 1);
    
    layout->addLayout(inputLayout);
    
    if (!m_simulateData) {
        QPushButton* updateButton = new QPushButton("更新压力");
        connect(updateButton, &QPushButton::clicked, [this]() {
            if (!m_pressureEdit) return;
            QString text = m_pressureEdit->text();
            text.remove(" mmHg");
            bool ok;
            int pressure = text.toInt(&ok);
            if (ok) {
                m_currentPressure = pressure;
                if (m_currentPressure > m_maxPressure) m_maxPressure = m_currentPressure;
                if(m_pressureBar) m_pressureBar->setValue(m_currentPressure);
            }
        });
        layout->addWidget(updateButton);
    }
    
    QPushButton* completeButton = new QPushButton("已完成");
    connect(completeButton, &QPushButton::clicked, this, &MainWindow::step1Completed);
    layout->addWidget(completeButton);
    
    widget->setLayout(layout); // Set layout for the page widget
    return widget;
}

QWidget* MainWindow::createStep2Widget()
{
    QWidget* widget = new QWidget();
    QVBoxLayout* layout = new QVBoxLayout(widget);
    layout->setSpacing(20);
    layout->setContentsMargins(25, 25, 25, 25);
    
    QLabel* titleLabel = new QLabel("旋压止血");
    titleLabel->setObjectName("pageTitleLabel");
    layout->addWidget(titleLabel);
    
    QLabel* imageLabel = new QLabel();
    imageLabel->setPixmap(QPixmap(":/images/step2.png").scaled(400, 300, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    imageLabel->setAlignment(Qt::AlignCenter);
    layout->addWidget(imageLabel);
    
    QGridLayout* inputLayout = new QGridLayout();
    inputLayout->setSpacing(10);
    
    QLabel* pressureLabelText = new QLabel("当前压力:");
    QLineEdit* pressureEdit = new QLineEdit(QString::number(m_currentPressure) + " mmHg");
    pressureEdit->setObjectName("pressureEdit");
    pressureEdit->installEventFilter(this);

    if (!m_simulateData) {
        pressureEdit->setReadOnly(false);
        connect(pressureEdit, &QLineEdit::editingFinished, [this]() {
            if (!m_pressureEdit) return;
            QString text = m_pressureEdit->text();
            text.remove(" mmHg");
            bool ok;
            int pressure = text.toInt(&ok);
            if (ok) {
                m_currentPressure = pressure;
                if (m_currentPressure > m_maxPressure) m_maxPressure = m_currentPressure;
                if(m_pressureBar) m_pressureBar->setValue(m_currentPressure);
            }
            if (!m_pressureEdit->text().contains("mmHg")) {
                m_pressureEdit->setText(text + " mmHg");
            }
        });
    } else {
        pressureEdit->setReadOnly(true);
    }
    
    QProgressBar* pressureBar = new QProgressBar();
    pressureBar->setObjectName("pressureBar");
    pressureBar->setMinimum(0);
    pressureBar->setMaximum(1000); 
    pressureBar->setValue(m_currentPressure);
    
    QLabel* infoLabel = new QLabel("当压力达到1000 mmHg时自动进入下一步");
    
    inputLayout->addWidget(pressureLabelText, 0, 0);
    inputLayout->addWidget(pressureEdit, 0, 1);
    inputLayout->addWidget(pressureBar, 1, 0, 1, 2);
    inputLayout->addWidget(infoLabel, 2, 0, 1, 2);
    
    QLabel* timerLabelText = new QLabel("计时器总时长:");
    QLineEdit* timerEdit = new QLineEdit("00:00:00");
    timerEdit->setObjectName("timerEdit");
    timerEdit->setReadOnly(true);
    
    QLabel* collectionIdLabelText = new QLabel("采集总ID:");
    QLineEdit* collectionIdEdit = new QLineEdit(QString::number(m_currentCollectionId));
    collectionIdEdit->setObjectName("collectionIdEdit");
    collectionIdEdit->setReadOnly(true);
    
    QLabel* idLabelText = new QLabel("数据ID:");
    QLineEdit* idEdit = new QLineEdit(QString::number(m_currentId));
    idEdit->setObjectName("idEdit");
    idEdit->setReadOnly(true);
    
    inputLayout->addWidget(timerLabelText, 3, 0);
    inputLayout->addWidget(timerEdit, 3, 1);
    inputLayout->addWidget(collectionIdLabelText, 4, 0);
    inputLayout->addWidget(collectionIdEdit, 4, 1);
    inputLayout->addWidget(idLabelText, 5, 0);
    inputLayout->addWidget(idEdit, 5, 1);
    
    layout->addLayout(inputLayout);
    
    if (!m_simulateData) {
        QPushButton* updateButton = new QPushButton("更新压力");
        connect(updateButton, &QPushButton::clicked, [this]() {
            if (!m_pressureEdit) return;
            QString text = m_pressureEdit->text();
            text.remove(" mmHg");
            bool ok;
            int pressure = text.toInt(&ok);
            if (ok) {
                m_currentPressure = pressure;
                if (m_currentPressure > m_maxPressure) m_maxPressure = m_currentPressure;
                if(m_pressureBar) m_pressureBar->setValue(m_currentPressure);
            }
            checkStepTransition();
        });
        layout->addWidget(updateButton);
    }
    widget->setLayout(layout);
    return widget;
}

QWidget* MainWindow::createStep3Widget()
{
    QWidget* widget = new QWidget();
    QVBoxLayout* layout = new QVBoxLayout(widget);
    layout->setSpacing(20);
    layout->setContentsMargins(25, 25, 25, 25);
 
    QLabel* titleLabel = new QLabel("自动气压止血");
    titleLabel->setObjectName("pageTitleLabel");
    layout->addWidget(titleLabel);
 
    QLabel* imageLabel = new QLabel();
    imageLabel->setPixmap(QPixmap(":/images/step3.png").scaled(400, 300, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    imageLabel->setAlignment(Qt::AlignCenter);
    layout->addWidget(imageLabel);
 
    QGridLayout* inputLayout = new QGridLayout();
    inputLayout->setSpacing(10);
 
    QLabel* pressureLabelText = new QLabel("当前压力:");
    QLineEdit* pressureEdit = new QLineEdit(QString::number(m_currentPressure) + " mmHg");
    pressureEdit->setObjectName("pressureEdit");
    pressureEdit->installEventFilter(this);

    if (!m_simulateData) {
        pressureEdit->setReadOnly(false);
        connect(pressureEdit, &QLineEdit::editingFinished, [this]() {
            if (!m_pressureEdit) return;
            QString text = m_pressureEdit->text();
            text.remove(" mmHg");
            bool ok;
            int pressure = text.toInt(&ok);
            if (ok) {
                m_currentPressure = pressure;
                if (m_currentPressure > m_maxPressure) m_maxPressure = m_currentPressure;
                if(m_pressureBar) m_pressureBar->setValue(std::max(1000, m_currentPressure));
            }
            if (!m_pressureEdit->text().contains("mmHg")) {
                m_pressureEdit->setText(text + " mmHg");
            }
        });
    } else {
        pressureEdit->setReadOnly(true);
    }

    QProgressBar* pressureBar = new QProgressBar();
    pressureBar->setObjectName("pressureBar");
    pressureBar->setMinimum(1000); 
    pressureBar->setMaximum(2000); 
    pressureBar->setValue(std::max(1000, m_currentPressure));

    QLabel* infoLabel = new QLabel("当压力达到2000 mmHg时自动进入下一步");

    inputLayout->addWidget(pressureLabelText, 0, 0);
    inputLayout->addWidget(pressureEdit, 0, 1);
    inputLayout->addWidget(pressureBar, 1, 0, 1, 2);
    inputLayout->addWidget(infoLabel, 2, 0, 1, 2);

    QLabel* timerLabelText = new QLabel("计时器总时长:");
    QLineEdit* timerEdit = new QLineEdit("00:00:00");
    timerEdit->setObjectName("timerEdit");
    timerEdit->setReadOnly(true);

    QLabel* collectionIdLabelText = new QLabel("采集总ID:");
    QLineEdit* collectionIdEdit = new QLineEdit(QString::number(m_currentCollectionId));
    collectionIdEdit->setObjectName("collectionIdEdit");
    collectionIdEdit->setReadOnly(true);

    QLabel* idLabelText = new QLabel("数据ID:");
    QLineEdit* idEdit = new QLineEdit(QString::number(m_currentId));
    idEdit->setObjectName("idEdit");
    idEdit->setReadOnly(true);

    inputLayout->addWidget(timerLabelText, 3, 0);
    inputLayout->addWidget(timerEdit, 3, 1);
    inputLayout->addWidget(collectionIdLabelText, 4, 0);
    inputLayout->addWidget(collectionIdEdit, 4, 1);
    inputLayout->addWidget(idLabelText, 5, 0);
    inputLayout->addWidget(idEdit, 5, 1);

    layout->addLayout(inputLayout);

    if (!m_simulateData) {
        QPushButton* updateButton = new QPushButton("更新压力");
        connect(updateButton, &QPushButton::clicked, [this]() {
            if (!m_pressureEdit) return;
            QString text = m_pressureEdit->text();
            text.remove(" mmHg");
            bool ok;
            int pressure = text.toInt(&ok);
            if (ok) {
                m_currentPressure = pressure;
                if (m_currentPressure > m_maxPressure) m_maxPressure = m_currentPressure;
                if(m_pressureBar) m_pressureBar->setValue(std::max(1000, m_currentPressure));
            }
            checkStepTransition();
        });
        layout->addWidget(updateButton);
    }
    widget->setLayout(layout);
    return widget;
}

QWidget* MainWindow::createStep4Widget()
{
    QWidget* widget = new QWidget();
    QVBoxLayout* layout = new QVBoxLayout(widget);
    layout->setSpacing(15); // Adjusted spacing for this page
    layout->setContentsMargins(25, 25, 25, 25);
 
    QLabel* titleLabel = new QLabel("压力监测");
    titleLabel->setObjectName("pageTitleLabel");
    layout->addWidget(titleLabel);
 
    QLabel* imageLabel = new QLabel();
    imageLabel->setPixmap(QPixmap(":/images/step4.png").scaled(350, 250, Qt::KeepAspectRatio, Qt::SmoothTransformation)); // Slightly smaller image
    imageLabel->setAlignment(Qt::AlignCenter);
    layout->addWidget(imageLabel);
 
    QGridLayout* inputLayout = new QGridLayout();
    inputLayout->setSpacing(10);
 
    QLabel* pressureLabelText = new QLabel("当前压力:");
    QFont labelFont; // Declare labelFont
    labelFont.setPointSize(11); // Initialize labelFont
    pressureLabelText->setFont(labelFont);

    QLineEdit* pressureEdit = new QLineEdit(QString::number(m_currentPressure) + " mmHg");
    pressureEdit->setObjectName("pressureEdit");
    pressureEdit->installEventFilter(this);

    if (!m_simulateData) {
        pressureEdit->setReadOnly(false);
        connect(pressureEdit, &QLineEdit::editingFinished, [this]() {
            if (!m_pressureEdit) return;
            QString text = m_pressureEdit->text();
            text.remove(" mmHg");
            bool ok;
            int currentVal = text.toInt(&ok);
            if (ok) {
                m_currentPressure = currentVal;
                if (m_currentPressure > m_maxPressure) m_maxPressure = m_currentPressure;
                if (m_currentPressure > m_highestPressureInStep4) {
                    m_highestPressureInStep4 = m_currentPressure;
                } else if (m_highestPressureInStep4 > 0 && m_currentPressure <= m_highestPressureInStep4 * 0.5 && m_currentPressure > 0) {
                    QMessageBox::information(this, "提示", "压力已减少50%，请检查止血效果!");
                }
                updatePressureChart();
            }
            if (!m_pressureEdit->text().contains("mmHg")) {
                m_pressureEdit->setText(text + " mmHg");
            }
        });
    } else {
        pressureEdit->setReadOnly(true);
    }
    // m_pressureBar is not used in step 4, so no need to assign/find it.
 
    QLabel* timerLabelText = new QLabel("计时器总时长:");
    timerLabelText->setFont(labelFont);
    QLineEdit* timerEdit = new QLineEdit("00:00:00");
    timerEdit->setObjectName("timerEdit");
    timerEdit->setReadOnly(true);
 
    QLabel* collectionIdLabelText = new QLabel("采集总ID:");
    collectionIdLabelText->setFont(labelFont);
    QLineEdit* collectionIdEdit = new QLineEdit(QString::number(m_currentCollectionId));
    collectionIdEdit->setObjectName("collectionIdEdit");
    collectionIdEdit->setReadOnly(true);
 
    QLabel* idLabelText = new QLabel("数据ID:");
    idLabelText->setFont(labelFont);
    QLineEdit* idEdit = new QLineEdit(QString::number(m_currentId));
    idEdit->setObjectName("idEdit");
    idEdit->setReadOnly(true);
 
    inputLayout->addWidget(pressureLabelText, 0, 0);
    inputLayout->addWidget(pressureEdit, 0, 1);
    inputLayout->addWidget(timerLabelText, 1, 0);
    inputLayout->addWidget(timerEdit, 1, 1);
    inputLayout->addWidget(collectionIdLabelText, 2, 0);
    inputLayout->addWidget(collectionIdEdit, 2, 1);
    inputLayout->addWidget(idLabelText, 3, 0);
    inputLayout->addWidget(idEdit, 3, 1);

    layout->addLayout(inputLayout);

    if (!m_simulateData) {
        QPushButton* updateButton = new QPushButton("更新压力");
        connect(updateButton, &QPushButton::clicked, [this]() {
            if (!m_pressureEdit) return;
            QString text = m_pressureEdit->text();
            text.remove(" mmHg");
            bool ok;
            int currentVal = text.toInt(&ok);
            if (ok) {
                m_currentPressure = currentVal;
                if (m_currentPressure > m_maxPressure) m_maxPressure = m_currentPressure;
                if (m_currentPressure > m_highestPressureInStep4) {
                    m_highestPressureInStep4 = m_currentPressure;
                } else if (m_highestPressureInStep4 > 0 && m_currentPressure <= m_highestPressureInStep4 * 0.5 && m_currentPressure > 0) {
                    QMessageBox::information(this, "提示", "压力已减少50%，请检查止血效果!");
                }
                updatePressureChart();
            }
        });
        layout->addWidget(updateButton);
    }
    
    m_series = new QLineSeries();
    m_series->setName("压力曲线");
    
    QChart* chart = new QChart();
    chart->addSeries(m_series);
    chart->setTitle("压力监测图表");
    
    QValueAxis *axisX = new QValueAxis();
    axisX->setTitleText("时间点");
    axisX->setRange(0, 30);
    
    QValueAxis *axisY = new QValueAxis();
    axisY->setTitleText("压力 (mmHg)");
    axisY->setRange(0, std::max(2500, m_maxPressure + 500));
    
    chart->addAxis(axisX, Qt::AlignBottom);
    chart->addAxis(axisY, Qt::AlignLeft);
    m_series->attachAxis(axisX);
    m_series->attachAxis(axisY);
    
    m_chartView = new QChartView(chart);
    m_chartView->setRenderHint(QPainter::Antialiasing);
    m_chartView->setMinimumHeight(250); // Adjusted chart height
    
    layout->addWidget(m_chartView);
    
    QLabel* infoLabel = new QLabel("当压力减少50%时会提示检查止血效果");
    layout->addWidget(infoLabel);
    
    QPushButton* endButton = new QPushButton("结束采集");
    connect(endButton, &QPushButton::clicked, this, &MainWindow::endCollection);
    layout->addWidget(endButton);
    widget->setLayout(layout);
    return widget;
}

// 修改事件过滤器实现，使其对所有压力输入框有效
bool MainWindow::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::Wheel) 
    {
        // 检查是否是QLineEdit并且内容包含mmHg（表示这是压力输入框）
        QLineEdit* lineEdit = qobject_cast<QLineEdit*>(watched);
        if (lineEdit && lineEdit->text().contains("mmHg"))
        {
            QWheelEvent *wheelEvent = static_cast<QWheelEvent*>(event);
            int delta = wheelEvent->angleDelta().y();
            
            // 根据滚轮方向增加或减少压力值
            if (delta > 0) {
                // 向上滚动，增加值
                m_currentPressure += 50; // 每次增加50 mmHg
            } else if (delta < 0) {
                // 向下滚动，减少值
                m_currentPressure = std::max(0, m_currentPressure - 50); // 最小为0
            }
            
            // 更新显示
            lineEdit->setText(QString::number(m_currentPressure) + " mmHg");
            
            // 根据当前步骤更新进度条显示
            if (m_pressureBar) { // Check if m_pressureBar is valid (not in step 4)
                if (m_currentStep == 3) {
                    // 第3步时进度条范围为1000-2000
                    m_pressureBar->setValue(std::max(1000, m_currentPressure));
                } else {
                    // 第1、2步直接显示当前值
                    m_pressureBar->setValue(m_currentPressure);
                }
            }

            if (m_currentPressure > m_maxPressure) {
                m_maxPressure = m_currentPressure;
            }
            
            // 第四步更新图表和50%下降检测
            if (m_currentStep == 4) {
                if (m_currentPressure > m_highestPressureInStep4) {
                    m_highestPressureInStep4 = m_currentPressure;
                } else if (m_highestPressureInStep4 > 0 && m_currentPressure <= m_highestPressureInStep4 * 0.5 && m_currentPressure > 0) {
                     QMessageBox::information(this, "提示", "压力已减少50%，请检查止血效果!");
                }
                updatePressureChart();
            }
            
            // 检查是否需要切换步骤
            checkStepTransition();
            
            return true; // 事件已处理
        }
    }
    
    return QMainWindow::eventFilter(watched, event);
}

void MainWindow::setCurrentStep(int step)
{
    if (step >= 1 && step <= 4) {
        m_currentStep = step;
        m_stackedWidget->setCurrentIndex(step - 1);
        
        QWidget* currentPage = m_stackedWidget->currentWidget();
        if (currentPage) {
            m_pressureEdit = currentPage->findChild<QLineEdit*>("pressureEdit");
            // Step 4 does not have a "pressureBar" with that object name, so m_pressureBar might become null.
            // This is fine as step 4 doesn't use m_pressureBar for display.
            // For steps 1, 2, 3, it will find the respective progress bar.
            m_pressureBar = currentPage->findChild<QProgressBar*>("pressureBar"); 
            m_timerEdit = currentPage->findChild<QLineEdit*>("timerEdit");
            m_collectionIdEdit = currentPage->findChild<QLineEdit*>("collectionIdEdit");
            m_idEdit = currentPage->findChild<QLineEdit*>("idEdit");

            // Refresh control values
            if (m_pressureEdit) {
                m_pressureEdit->setText(QString::number(m_currentPressure) + " mmHg");
            }
            if (m_pressureBar) { // Found a progress bar
                if (m_currentStep == 3) {
                    m_pressureBar->setValue(std::max(1000, m_currentPressure));
                } else { // Steps 1, 2
                    m_pressureBar->setValue(m_currentPressure);
                }
            }
            updateTimer(); // Refreshes m_timerEdit if found
            if (m_collectionIdEdit) {
                m_collectionIdEdit->setText(QString::number(m_currentCollectionId));
            }
            if (m_idEdit) {
                m_idEdit->setText(QString::number(m_currentId));
            }
        }

        if (m_currentStep == 4) {
            m_highestPressureInStep4 = m_currentPressure; 
            if (m_series) m_series->clear(); // Clear previous chart data for step 4
            if (m_chartView) { // Reset chart axes if needed
                QList<QAbstractAxis*> axes = m_chartView->chart()->axes();
                for(QAbstractAxis* axis : axes) {
                    if(axis->orientation() == Qt::Horizontal) axis->setRange(0,30);
                    // Y axis range might need dynamic adjustment or reset based on m_maxPressure
                    // For now, it's set in createStep4Widget, could be updated here too.
                }
            }
        }
        
        // 更新窗口标题
        QString stepTitle;
        switch (step) {
            case 1: stepTitle = "固定止血带"; break;
            case 2: stepTitle = "旋压止血"; break;
            case 3: stepTitle = "自动气压止血"; break;
            case 4: stepTitle = "压力监测"; break;
        }
        setWindowTitle("止血带数据采集程序 - " + stepTitle);
        
        // 记录步骤切换数据
        recordData();
        
        // 确保计时器在切换页面后立即更新 - 使用更长延迟确保UI先更新
        // updateTimer() is already called above after finding controls.
        // QTimer::singleShot(100, this, [this]() {
        //     updateTimer();
        //     if (m_timerEdit) {
        //         m_timerEdit->repaint();
        //     }
        //     QApplication::processEvents();
        // });
    }
}

void MainWindow::endCollection()
{
    // 记录最后一条数据
    recordData();
    
    // 获取新的采集总ID
    m_currentCollectionId = DatabaseManager::instance().getNewCollectionId();
    
    // 重置采集过程
    resetCollection();
    
    // 返回第一步
    setCurrentStep(1);
    
    // 确保计时器开始重新计时
    QTimer::singleShot(0, this, &MainWindow::updateTimer);
}