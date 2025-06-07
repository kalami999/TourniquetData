#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QStackedWidget>
#include <QLabel>
#include <QLineEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QTimer>
#include <QTime>
#include <QtCharts/QChartView>
#include <QtCharts/QLineSeries>
#include <QApplication> // 添加QApplication头文件

QT_CHARTS_USE_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();
    
    // 添加事件过滤器，用于处理滚轮事件
    bool eventFilter(QObject *watched, QEvent *event) override;

private slots:
    // 更新计时器显示
    void updateTimer();

    // 记录数据
    void recordData();

    // 更新压力值
    void updatePressure();

    // 第一步完成，进入第二步
    void step1Completed();

    // 检查是否满足进入下一步的条件
    void checkStepTransition();

    // 更新压力图表
    void updatePressureChart();

    // 手动更新压力
    void manualUpdatePressure(const QString& pressureText);
    
    // 结束采集，返回第一步
    void endCollection();

private:
    // 创建四个步骤的页面
    QWidget* createStep1Widget();
    QWidget* createStep2Widget();
    QWidget* createStep3Widget();
    QWidget* createStep4Widget();

    // 设置当前步骤
    void setCurrentStep(int step);
    
    // 重置采集过程
    void resetCollection();
    
    // 检查数据库连接
    void checkDatabaseConnection();

    // 成员变量
    QStackedWidget* m_stackedWidget;

    // 共用控件
    QLineEdit* m_pressureEdit;
    QProgressBar* m_pressureBar;
    QLineEdit* m_timerEdit;
    QLineEdit* m_idEdit;
    QLineEdit* m_collectionIdEdit; // 采集总ID显示

    // 计时器
    QTimer* m_timerUpdateTimer;
    QTimer* m_dataRecordTimer;
    QTimer* m_pressureUpdateTimer;
    QTime m_startTime;

    // 当前步骤
    int m_currentStep;

    // 当前ID
    int m_currentId;
    
    // 当前采集总ID
    int m_currentCollectionId;

    // 当前压力
    int m_currentPressure;

    // 最大压力
    int m_maxPressure;
    int m_highestPressureInStep4; // 用于第四步压力下降检测

    // 图表相关
    QChartView* m_chartView;
    QLineSeries* m_series;

    // 模拟数据
    bool m_simulateData;
};

#endif // MAINWINDOW_H