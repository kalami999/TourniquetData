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

/**
 * @brief Constructor for the MainWindow class.
 * 
 * Initializes the UI, timers, database connection, and sets up the initial state
 * of the application.
 * @param parent The parent widget.
 */
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_currentStep(1)          // Initialize current step to 1.
    , m_currentPressure(0)      // Initialize current pressure to 0.
    , m_maxPressure(0)          // Initialize max pressure to 0.
    , m_simulateData(false)     // Default to not simulating data.
    , m_highestPressureInStep4(0) // Initialize highest pressure in step 4 to 0.
{
    // Apply a global stylesheet for a consistent look and feel.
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
    // Set the stylesheet for the entire application.
    qApp->setStyleSheet(styleSheet);

    // Get initial ID and collection ID from the database manager.
    m_currentId = DatabaseManager::instance().getNewId();
    m_currentCollectionId = DatabaseManager::instance().getCurrentCollectionId();
    
    // Record the start time for the timer.
    m_startTime = QTime::currentTime();
    
    // Initialize the timer for updating the UI timer display (every 1 second).
    m_timerUpdateTimer = new QTimer(this);
    m_timerUpdateTimer->setInterval(1000); // 1-second interval.
    connect(m_timerUpdateTimer, &QTimer::timeout, this, &MainWindow::updateTimer);
    
    // Initialize the timer for recording data to the database (every 10 seconds).
    m_dataRecordTimer = new QTimer(this);
    m_dataRecordTimer->setInterval(10000); // 10-second interval.
    connect(m_dataRecordTimer, &QTimer::timeout, this, &MainWindow::recordData);
    
    // Initialize the timer for simulating pressure updates, if enabled.
    if (m_simulateData) {
        m_pressureUpdateTimer = new QTimer(this);
        m_pressureUpdateTimer->setInterval(1000); // 1-second interval for simulation.
        connect(m_pressureUpdateTimer, &QTimer::timeout, this, &MainWindow::updatePressure);
    }
    
    // Create the QStackedWidget to hold the different step pages.
    m_stackedWidget = new QStackedWidget(this);
    // Set the stacked widget as the central widget of the main window.
    setCentralWidget(m_stackedWidget);
    
    // Create and add the widgets for each of the 4 steps to the stacked widget.
    m_stackedWidget->addWidget(createStep1Widget());
    m_stackedWidget->addWidget(createStep2Widget());
    m_stackedWidget->addWidget(createStep3Widget());
    m_stackedWidget->addWidget(createStep4Widget());
    
    // Set the initial step to 1. This also initializes UI pointers for the first page.
    setCurrentStep(1); 
    
    // Set the main window title.
    setWindowTitle("止血带数据采集软件");
    // Set the minimum size for the main window.
    setMinimumSize(800, 700);

    // Start all configured timers.
    m_timerUpdateTimer->start();
    m_dataRecordTimer->start();
    if (m_simulateData) {
        m_pressureUpdateTimer->start();
    }
    
    // Record the initial data point.
    recordData();
}

/**
 * @brief Destructor for the MainWindow.
 * 
 * Currently empty as Qt's parent-child mechanism handles deletion of child widgets.
 * Timers are also QObjects and will be handled.
 */
MainWindow::~MainWindow()
{
    // Destructor body (currently empty).
}

/**
 * @brief Updates the timer display on the UI.
 * 
 * Calculates the elapsed time since the collection started and updates the
 * timer QLineEdit. Also checks for automatic step transitions.
 */
void MainWindow::updateTimer()
{
    // Calculate elapsed time in milliseconds.
    int elapsed = m_startTime.msecsTo(QTime::currentTime());
    // Convert milliseconds to QTime for formatting.
    QTime time(0, 0, 0);
    time = time.addMSecs(elapsed);
    // Format the time as hh:mm:ss.
    QString timeText = time.toString("hh:mm:ss");
    
    // Update the timer display if the m_timerEdit pointer is valid.
    if (m_timerEdit) {
        m_timerEdit->setText(timeText);
    }
    
    // Check for conditions that trigger an automatic step transition.
    checkStepTransition();
}

/**
 * @brief Checks the database connection.
 * 
 * If the database connection is not valid or not open, it attempts to reinitialize it.
 */
void MainWindow::checkDatabaseConnection()
{
    // Check if the default database connection is valid and open.
    if (!QSqlDatabase::database().isValid() || !QSqlDatabase::database().isOpen()) {
        // If not, attempt to reinitialize the database.
        DatabaseManager::instance().initDatabase();
        // Log that the connection was re-established.
        qDebug() << "Database connection reestablished";
    }
}

/**
 * @brief Records the current data (pressure, step, time) to the database.
 * 
 * Also updates the displayed data ID and updates the pressure chart if in step 4.
 */
void MainWindow::recordData()
{
    // Ensure the database connection is active.
    checkDatabaseConnection();
    
    // Get the current date and time as a string.
    QString timeStr = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss");
    
    // Record the data using the DatabaseManager.
    bool success = DatabaseManager::instance().recordData(
        m_currentId,            // Current data record ID.
        m_currentCollectionId,  // Current collection session ID.
        timeStr,                // Current timestamp.
        m_currentStep,          // Current step number.
        m_currentPressure       // Current pressure value.
    );
    
    // If data recording was successful.
    if (success) {
        // Get a new ID for the next data record.
        m_currentId = DatabaseManager::instance().getNewId();
        // Update the ID display if the m_idEdit pointer is valid.
        if (m_idEdit) {
            m_idEdit->setText(QString::number(m_currentId));
        }
        
        // If in step 4, update the pressure chart.
        if (m_currentStep == 4) {
            updatePressureChart();
        }
    } else {
        // Log an error if data recording failed.
        qDebug() << "Failed to record data at step:" << m_currentStep;
    }
}

/**
 * @brief Simulates pressure changes if m_simulateData is true.
 * 
 * The pressure change logic varies based on the current step.
 * Updates the pressure display and progress bar.
 */
void MainWindow::updatePressure()
{
    // Only simulate if the flag is set.
    if (m_simulateData) {
        // Pressure simulation logic based on the current step.
        if (m_currentStep == 1) {
            // Step 1: Pressure slowly increases, capped at 800.
            m_currentPressure += QRandomGenerator::global()->bounded(50);
            if (m_currentPressure > 800) m_currentPressure = 800;
        } else if (m_currentStep == 2) {
            // Step 2: Pressure increases towards 1000+, capped at 1200.
            m_currentPressure += QRandomGenerator::global()->bounded(100);
            if (m_currentPressure > 1200) m_currentPressure = 1200;
        } else if (m_currentStep == 3) {
            // Step 3: Pressure increases towards 2000+, capped at 2200.
            m_currentPressure += QRandomGenerator::global()->bounded(150);
            if (m_currentPressure > 2200) m_currentPressure = 2200;
        } else if (m_currentStep == 4) {
            // Step 4: Pressure may fluctuate and then decrease.
            // Simulates a slight increase before a potential drop.
            if (m_currentPressure < 2300 && m_currentPressure < m_highestPressureInStep4 + 100 && QRandomGenerator::global()->bounded(100) > 30) { 
                 m_currentPressure += QRandomGenerator::global()->bounded(50);
            } else {
                 // Simulates pressure drop.
                 m_currentPressure -= QRandomGenerator::global()->bounded(100);
                 if (m_currentPressure < 0) m_currentPressure = 0; // Pressure cannot be negative.
            }

            // Update the highest pressure recorded in step 4.
            if (m_currentPressure > m_highestPressureInStep4) {
                m_highestPressureInStep4 = m_currentPressure;
            } else if (m_highestPressureInStep4 > 0 && m_currentPressure <= m_highestPressureInStep4 * 0.5 && m_currentPressure > 0) {
                // If pressure drops by 50% or more, show an alert.
                QMessageBox::information(this, "提示", "压力已减少50%，请检查止血效果!");
            }
        }
        
        // Update the pressure QLineEdit if it's valid.
        if(m_pressureEdit)
            m_pressureEdit->setText(QString::number(m_currentPressure) + " mmHg");
        
        // Update the pressure QProgressBar if it's valid.
        if (m_pressureBar) {
            if (m_currentStep == 3) { 
                // Step 3 progress bar has a minimum value of 1000.
                m_pressureBar->setValue(std::max(1000, m_currentPressure));
            } else { 
                // Steps 1 and 2 progress bar shows current pressure directly.
                m_pressureBar->setValue(m_currentPressure);
            }
        }
        
        // Update the overall maximum pressure recorded.
        if (m_currentPressure > m_maxPressure) {
            m_maxPressure = m_currentPressure;
        }
    }
}

/**
 * @brief Handles the completion of step 1.
 * 
 * Transitions the application to step 2.
 */
void MainWindow::step1Completed()
{
    // Set the current step to 2.
    setCurrentStep(2);
}

/**
 * @brief Checks for conditions that trigger automatic transitions between steps.
 * 
 * - Step 2 to 3: If pressure >= 1000 mmHg.
 * - Step 3 to 4: If pressure >= 2000 mmHg.
 */
void MainWindow::checkStepTransition()
{
    // Check for transition from step 2 to step 3.
    if (m_currentStep == 2 && m_currentPressure >= 1000) {
        setCurrentStep(3);
    } 
    // Check for transition from step 3 to step 4.
    else if (m_currentStep == 3 && m_currentPressure >= 2000) {
        setCurrentStep(4);
    }
}

/**
 * @brief Handles manual updates to the pressure value from user input.
 * @param pressureText The pressure value entered by the user as a string.
 */
void MainWindow::manualUpdatePressure(const QString& pressureText)
{
    // Create a mutable copy of the input string.
    QString text = pressureText;
    // Remove " mmHg" suffix if present.
    text.remove(" mmHg");
    bool ok; // Flag to check if conversion to integer was successful.
    // Convert the text to an integer.
    int pressure = text.toInt(&ok);

    // If conversion was successful.
    if (ok) {
        // Update the current pressure.
        m_currentPressure = pressure;
        
        // Update the pressure QLineEdit if it's valid.
        if (m_pressureEdit) { 
             m_pressureEdit->setText(QString::number(m_currentPressure) + " mmHg");
        }

        // Update the pressure QProgressBar if it's valid.
        if (m_pressureBar) {
            if (m_currentStep == 3) {
                // Step 3 progress bar has a minimum value of 1000.
                 m_pressureBar->setValue(std::max(1000, m_currentPressure));
            } else { 
                // Steps 1 and 2 progress bar shows current pressure directly.
                m_pressureBar->setValue(m_currentPressure);
            }
        }

        // Update the overall maximum pressure.
        if (m_currentPressure > m_maxPressure) {
            m_maxPressure = m_currentPressure;
        }
        // If in step 4, handle specific logic for this step.
        if (m_currentStep == 4) {
            // Update highest pressure in step 4.
            if (m_currentPressure > m_highestPressureInStep4) {
                m_highestPressureInStep4 = m_currentPressure;
            } 
            // Check for 50% pressure drop.
            else if (m_highestPressureInStep4 > 0 && m_currentPressure <= m_highestPressureInStep4 * 0.5 && m_currentPressure > 0) {
                 QMessageBox::information(this, "提示", "压力已减少50%，请检查止血效果!");
            }
            // Update the pressure chart.
             if (m_currentStep == 4) updatePressureChart();
        }
        
        // Check for automatic step transitions.
        checkStepTransition();
    }
}

/**
 * @brief Resets the data collection process.
 * 
 * Stops and restarts the timer, resets pressure values, and gets a new data ID.
 */
void MainWindow::resetCollection()
{
    // Stop the UI timer if it's active.
    if (m_timerUpdateTimer->isActive()) {
        m_timerUpdateTimer->stop();
    }
    
    // Reset the start time to the current time.
    m_startTime = QTime::currentTime();
    
    // Restart the UI timer with a 1-second interval.
    m_timerUpdateTimer->start(1000); 
    
    // Reset pressure values.
    m_currentPressure = 0;
    m_maxPressure = 0;
    m_highestPressureInStep4 = 0; 
    
    // Get a new ID for the next data record.
    m_currentId = DatabaseManager::instance().getNewId();
    
    // Force an immediate update of the timer display.
    // The m_timerEdit pointer will be updated by the subsequent call to setCurrentStep(1) in endCollection.
    updateTimer(); 
}

/**
 * @brief Updates the pressure chart in step 4.
 * 
 * Appends the current pressure value to the chart series and adjusts axis ranges if needed.
 */
void MainWindow::updatePressureChart()
{
    // Only update the chart if in step 4 and the series object is valid.
    if (m_currentStep == 4 && m_series) {
        // Static variable to keep track of the time points on the X-axis.
        static int timePoint = 0;
        // Append the current pressure at the new time point.
        m_series->append(timePoint++, m_currentPressure);
        
        // Dynamically adjust the Y-axis (vertical) range.
        auto axes = m_chartView->chart()->axes(Qt::Vertical);
        if (!axes.isEmpty()) {
            QValueAxis *axisY = qobject_cast<QValueAxis*>(axes.first());
            // If current pressure exceeds the Y-axis maximum, expand the axis.
            if (axisY && m_currentPressure > axisY->max()) {
                axisY->setMax(m_currentPressure * 1.1); // Add a 10% margin.
            }
        }
        
        // Dynamically adjust the X-axis (horizontal) range.
        axes = m_chartView->chart()->axes(Qt::Horizontal);
        if (!axes.isEmpty()) {
            QValueAxis *axisX = qobject_cast<QValueAxis*>(axes.first());
            // If the current time point exceeds the X-axis maximum, expand the axis.
            if (axisX && timePoint > axisX->max()) {
                axisX->setMax(timePoint + 10); // Add a margin of 10 time points.
            }
        }
    }
}

/**
 * @brief Creates the widget for Step 1: Fixed Tourniquet.
 * @return A QWidget pointer to the created page.
 */
QWidget* MainWindow::createStep1Widget()
{
    // Create the main widget for this page.
    QWidget* widget = new QWidget();
    // Create a vertical layout for the page.
    QVBoxLayout* layout = new QVBoxLayout(widget);
    layout->setSpacing(20); // Set spacing between widgets.
    layout->setContentsMargins(25, 25, 25, 25); // Set margins around the layout.
    
    // Create and add the title label.
    QLabel* titleLabel = new QLabel("固定止血带");
    titleLabel->setObjectName("pageTitleLabel"); // For CSS styling.
    layout->addWidget(titleLabel);
    
    // Create and add the image label.
    QLabel* imageLabel = new QLabel();
    // Load and scale the image, maintaining aspect ratio and using smooth transformation.
    imageLabel->setPixmap(QPixmap(":/images/step1.png").scaled(400, 300, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    imageLabel->setAlignment(Qt::AlignCenter); // Center the image.
    layout->addWidget(imageLabel);
    
    // Create a grid layout for input fields.
    QGridLayout* inputLayout = new QGridLayout();
    
    // Pressure input field.
    QLabel* pressureLabelText = new QLabel("当前压力:");
    QLineEdit* pressureEdit = new QLineEdit("0 mmHg"); // Local variable for this page.
    pressureEdit->setObjectName("pressureEdit"); // Used by setCurrentStep to find this control.
    pressureEdit->installEventFilter(this); // Enable mouse wheel events.
    
    // Set font for labels.
    QFont labelFont;
    labelFont.setPointSize(11);
    pressureLabelText->setFont(labelFont);
    
    // Configure pressure input based on whether data simulation is active.
    if (!m_simulateData) {
        pressureEdit->setReadOnly(false); // Allow manual input.
        // Connect editingFinished signal to update pressure.
        connect(pressureEdit, &QLineEdit::editingFinished, [this]() {
            if (!m_pressureEdit) return; // Ensure the member pointer is valid.
            QString text = m_pressureEdit->text();
            text.remove(" mmHg");
            bool ok;
            int pressure = text.toInt(&ok);
            if (ok) {
                m_currentPressure = pressure;
                if (m_currentPressure > m_maxPressure) m_maxPressure = m_currentPressure;
                if(m_pressureBar) m_pressureBar->setValue(m_currentPressure); // Update progress bar.
            }
            // Ensure "mmHg" suffix is present.
            if (!m_pressureEdit->text().contains("mmHg")) {
                m_pressureEdit->setText(text + " mmHg");
            }
        });
    } else {
        pressureEdit->setReadOnly(true); // Disable manual input during simulation.
    }
    
    // Pressure progress bar.
    QProgressBar* pressureBar = new QProgressBar(); // Local variable.
    pressureBar->setObjectName("pressureBar"); // Used by setCurrentStep.
    pressureBar->setMinimum(0);
    pressureBar->setMaximum(1000); // Range for step 1.
    pressureBar->setValue(0);
    
    // Timer display.
    QLabel* timerLabelText = new QLabel("计时器总时长:");
    QLineEdit* timerEdit = new QLineEdit("00:00:00"); // Local variable.
    timerEdit->setObjectName("timerEdit"); // Used by setCurrentStep.
    timerEdit->setReadOnly(true);
    
    // Collection ID display.
    QLabel* collectionIdLabelText = new QLabel("采集总ID:");
    QLineEdit* collectionIdEdit = new QLineEdit(QString::number(m_currentCollectionId)); // Local.
    collectionIdEdit->setObjectName("collectionIdEdit"); // Used by setCurrentStep.
    collectionIdEdit->setReadOnly(true); 
    
    // Data ID display.
    QLabel* idLabelText = new QLabel("数据ID:");
    QLineEdit* idEdit = new QLineEdit(QString::number(m_currentId)); // Local.
    idEdit->setObjectName("idEdit"); // Used by setCurrentStep.
    idEdit->setReadOnly(true); 
    
    // Add widgets to the grid layout.
    inputLayout->addWidget(pressureLabelText, 0, 0);
    inputLayout->addWidget(pressureEdit, 0, 1);
    inputLayout->addWidget(pressureBar, 1, 0, 1, 2); // Span 2 columns.
    inputLayout->addWidget(timerLabelText, 2, 0);
    inputLayout->addWidget(timerEdit, 2, 1);
    inputLayout->addWidget(collectionIdLabelText, 3, 0);
    inputLayout->addWidget(collectionIdEdit, 3, 1);
    inputLayout->addWidget(idLabelText, 4, 0);
    inputLayout->addWidget(idEdit, 4, 1);
    
    // Add the grid layout to the main page layout.
    layout->addLayout(inputLayout);
    
    // Add "Update Pressure" button if not simulating data.
    if (!m_simulateData) {
        QPushButton* updateButton = new QPushButton("更新压力");
        // Connect button click to update pressure.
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
    
    // Add "Completed" button.
    QPushButton* completeButton = new QPushButton("已完成");
    connect(completeButton, &QPushButton::clicked, this, &MainWindow::step1Completed);
    layout->addWidget(completeButton);
    
    // Set the layout for the page widget.
    widget->setLayout(layout);
    return widget;
}

/**
 * @brief Creates the widget for Step 2: Spin Tourniquet.
 * @return A QWidget pointer to the created page.
 */
QWidget* MainWindow::createStep2Widget()
{
    // Create the main widget for this page.
    QWidget* widget = new QWidget();
    // Create a vertical layout for the page.
    QVBoxLayout* layout = new QVBoxLayout(widget);
    layout->setSpacing(20);
    layout->setContentsMargins(25, 25, 25, 25);
    
    // Title label.
    QLabel* titleLabel = new QLabel("旋压止血");
    titleLabel->setObjectName("pageTitleLabel");
    layout->addWidget(titleLabel);
    
    // Image label.
    QLabel* imageLabel = new QLabel();
    imageLabel->setPixmap(QPixmap(":/images/step2.png").scaled(400, 300, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    imageLabel->setAlignment(Qt::AlignCenter);
    layout->addWidget(imageLabel);
    
    // Grid layout for input fields.
    QGridLayout* inputLayout = new QGridLayout();
    inputLayout->setSpacing(10);
    
    // Pressure input.
    QLabel* pressureLabelText = new QLabel("当前压力:");
    QLineEdit* pressureEdit = new QLineEdit(QString::number(m_currentPressure) + " mmHg"); // Local.
    pressureEdit->setObjectName("pressureEdit");
    pressureEdit->installEventFilter(this);

    // Configure pressure input based on simulation mode.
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
    
    // Pressure progress bar.
    QProgressBar* pressureBar = new QProgressBar(); // Local.
    pressureBar->setObjectName("pressureBar");
    pressureBar->setMinimum(0);
    pressureBar->setMaximum(1000); // Range for step 2.
    pressureBar->setValue(m_currentPressure);
    
    // Informational label for automatic transition.
    QLabel* infoLabel = new QLabel("当压力达到1000 mmHg时自动进入下一步");
    
    // Add widgets to grid layout.
    inputLayout->addWidget(pressureLabelText, 0, 0);
    inputLayout->addWidget(pressureEdit, 0, 1);
    inputLayout->addWidget(pressureBar, 1, 0, 1, 2);
    inputLayout->addWidget(infoLabel, 2, 0, 1, 2);
    
    // Timer display.
    QLabel* timerLabelText = new QLabel("计时器总时长:");
    QLineEdit* timerEdit = new QLineEdit("00:00:00"); // Local.
    timerEdit->setObjectName("timerEdit");
    timerEdit->setReadOnly(true);
    
    // Collection ID display.
    QLabel* collectionIdLabelText = new QLabel("采集总ID:");
    QLineEdit* collectionIdEdit = new QLineEdit(QString::number(m_currentCollectionId)); // Local.
    collectionIdEdit->setObjectName("collectionIdEdit");
    collectionIdEdit->setReadOnly(true);
    
    // Data ID display.
    QLabel* idLabelText = new QLabel("数据ID:");
    QLineEdit* idEdit = new QLineEdit(QString::number(m_currentId)); // Local.
    idEdit->setObjectName("idEdit");
    idEdit->setReadOnly(true);
    
    inputLayout->addWidget(timerLabelText, 3, 0);
    inputLayout->addWidget(timerEdit, 3, 1);
    inputLayout->addWidget(collectionIdLabelText, 4, 0);
    inputLayout->addWidget(collectionIdEdit, 4, 1);
    inputLayout->addWidget(idLabelText, 5, 0);
    inputLayout->addWidget(idEdit, 5, 1);
    
    // Add grid layout to page layout.
    layout->addLayout(inputLayout);
    
    // "Update Pressure" button if not simulating.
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
            // Check for transition after manual update.
            checkStepTransition();
        });
        layout->addWidget(updateButton);
    }
    // Set layout for the page.
    widget->setLayout(layout);
    return widget;
}

/**
 * @brief Creates the widget for Step 3: Automatic Pneumatic Tourniquet.
 * @return A QWidget pointer to the created page.
 */
QWidget* MainWindow::createStep3Widget()
{
    // Create main page widget.
    QWidget* widget = new QWidget();
    // Create vertical layout.
    QVBoxLayout* layout = new QVBoxLayout(widget);
    layout->setSpacing(20);
    layout->setContentsMargins(25, 25, 25, 25);
 
    // Title label.
    QLabel* titleLabel = new QLabel("自动气压止血");
    titleLabel->setObjectName("pageTitleLabel");
    layout->addWidget(titleLabel);
 
    // Image label.
    QLabel* imageLabel = new QLabel();
    imageLabel->setPixmap(QPixmap(":/images/step3.png").scaled(400, 300, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    imageLabel->setAlignment(Qt::AlignCenter);
    layout->addWidget(imageLabel);
 
    // Grid layout for inputs.
    QGridLayout* inputLayout = new QGridLayout();
    inputLayout->setSpacing(10);
 
    // Pressure input.
    QLabel* pressureLabelText = new QLabel("当前压力:");
    QLineEdit* pressureEdit = new QLineEdit(QString::number(m_currentPressure) + " mmHg"); // Local.
    pressureEdit->setObjectName("pressureEdit");
    pressureEdit->installEventFilter(this);

    // Configure pressure input.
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
                // Update progress bar, ensuring value is at least 1000 for step 3.
                if(m_pressureBar) m_pressureBar->setValue(std::max(1000, m_currentPressure));
            }
            if (!m_pressureEdit->text().contains("mmHg")) {
                m_pressureEdit->setText(text + " mmHg");
            }
        });
    } else {
        pressureEdit->setReadOnly(true);
    }

    // Pressure progress bar.
    QProgressBar* pressureBar = new QProgressBar(); // Local.
    pressureBar->setObjectName("pressureBar");
    pressureBar->setMinimum(1000); // Range for step 3: 1000-2000.
    pressureBar->setMaximum(2000); 
    pressureBar->setValue(std::max(1000, m_currentPressure)); // Initial value.

    // Informational label.
    QLabel* infoLabel = new QLabel("当压力达到2000 mmHg时自动进入下一步");

    // Add widgets to grid.
    inputLayout->addWidget(pressureLabelText, 0, 0);
    inputLayout->addWidget(pressureEdit, 0, 1);
    inputLayout->addWidget(pressureBar, 1, 0, 1, 2);
    inputLayout->addWidget(infoLabel, 2, 0, 1, 2);

    // Timer display.
    QLabel* timerLabelText = new QLabel("计时器总时长:");
    QLineEdit* timerEdit = new QLineEdit("00:00:00"); // Local.
    timerEdit->setObjectName("timerEdit");
    timerEdit->setReadOnly(true);

    // Collection ID display.
    QLabel* collectionIdLabelText = new QLabel("采集总ID:");
    QLineEdit* collectionIdEdit = new QLineEdit(QString::number(m_currentCollectionId)); // Local.
    collectionIdEdit->setObjectName("collectionIdEdit");
    collectionIdEdit->setReadOnly(true);

    // Data ID display.
    QLabel* idLabelText = new QLabel("数据ID:");
    QLineEdit* idEdit = new QLineEdit(QString::number(m_currentId)); // Local.
    idEdit->setObjectName("idEdit");
    idEdit->setReadOnly(true);

    inputLayout->addWidget(timerLabelText, 3, 0);
    inputLayout->addWidget(timerEdit, 3, 1);
    inputLayout->addWidget(collectionIdLabelText, 4, 0);
    inputLayout->addWidget(collectionIdEdit, 4, 1);
    inputLayout->addWidget(idLabelText, 5, 0);
    inputLayout->addWidget(idEdit, 5, 1);

    // Add grid to page layout.
    layout->addLayout(inputLayout);

    // "Update Pressure" button.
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
            // Check for transition.
            checkStepTransition();
        });
        layout->addWidget(updateButton);
    }
    // Set page layout.
    widget->setLayout(layout);
    return widget;
}

/**
 * @brief Creates the widget for Step 4: Pressure Monitoring.
 * @return A QWidget pointer to the created page.
 */
QWidget* MainWindow::createStep4Widget()
{
    // Create main page widget.
    QWidget* widget = new QWidget();
    // Create vertical layout.
    QVBoxLayout* layout = new QVBoxLayout(widget);
    layout->setSpacing(15); // Adjusted spacing.
    layout->setContentsMargins(25, 25, 25, 25);
 
    // Title label.
    QLabel* titleLabel = new QLabel("压力监测");
    titleLabel->setObjectName("pageTitleLabel");
    layout->addWidget(titleLabel);
 
    // Image label.
    QLabel* imageLabel = new QLabel();
    imageLabel->setPixmap(QPixmap(":/images/step4.png").scaled(350, 250, Qt::KeepAspectRatio, Qt::SmoothTransformation)); // Smaller image.
    imageLabel->setAlignment(Qt::AlignCenter);
    layout->addWidget(imageLabel);
 
    // Grid layout for inputs.
    QGridLayout* inputLayout = new QGridLayout();
    inputLayout->setSpacing(10);
 
    // Pressure input.
    QLabel* pressureLabelText = new QLabel("当前压力:");
    QFont labelFont; // Declare and initialize font for labels.
    labelFont.setPointSize(11);
    pressureLabelText->setFont(labelFont);

    QLineEdit* pressureEdit = new QLineEdit(QString::number(m_currentPressure) + " mmHg"); // Local.
    pressureEdit->setObjectName("pressureEdit");
    pressureEdit->installEventFilter(this);

    // Configure pressure input.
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
                // Step 4 specific pressure logic.
                if (m_currentPressure > m_highestPressureInStep4) {
                    m_highestPressureInStep4 = m_currentPressure;
                } else if (m_highestPressureInStep4 > 0 && m_currentPressure <= m_highestPressureInStep4 * 0.5 && m_currentPressure > 0) {
                    QMessageBox::information(this, "提示", "压力已减少50%，请检查止血效果!");
                }
                // Update chart.
                updatePressureChart();
            }
            if (!m_pressureEdit->text().contains("mmHg")) {
                m_pressureEdit->setText(text + " mmHg");
            }
        });
    } else {
        pressureEdit->setReadOnly(true);
    }
    // Note: m_pressureBar is not used in step 4.
 
    // Timer display.
    QLabel* timerLabelText = new QLabel("计时器总时长:");
    timerLabelText->setFont(labelFont);
    QLineEdit* timerEdit = new QLineEdit("00:00:00"); // Local.
    timerEdit->setObjectName("timerEdit");
    timerEdit->setReadOnly(true);
 
    // Collection ID display.
    QLabel* collectionIdLabelText = new QLabel("采集总ID:");
    collectionIdLabelText->setFont(labelFont);
    QLineEdit* collectionIdEdit = new QLineEdit(QString::number(m_currentCollectionId)); // Local.
    collectionIdEdit->setObjectName("collectionIdEdit");
    collectionIdEdit->setReadOnly(true);
 
    // Data ID display.
    QLabel* idLabelText = new QLabel("数据ID:");
    idLabelText->setFont(labelFont);
    QLineEdit* idEdit = new QLineEdit(QString::number(m_currentId)); // Local.
    idEdit->setObjectName("idEdit");
    idEdit->setReadOnly(true);
 
    // Add widgets to grid.
    inputLayout->addWidget(pressureLabelText, 0, 0);
    inputLayout->addWidget(pressureEdit, 0, 1);
    inputLayout->addWidget(timerLabelText, 1, 0);
    inputLayout->addWidget(timerEdit, 1, 1);
    inputLayout->addWidget(collectionIdLabelText, 2, 0);
    inputLayout->addWidget(collectionIdEdit, 2, 1);
    inputLayout->addWidget(idLabelText, 3, 0);
    inputLayout->addWidget(idEdit, 3, 1);

    // Add grid to page layout.
    layout->addLayout(inputLayout);

    // "Update Pressure" button.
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
                // Step 4 specific pressure logic.
                if (m_currentPressure > m_highestPressureInStep4) {
                    m_highestPressureInStep4 = m_currentPressure;
                } else if (m_highestPressureInStep4 > 0 && m_currentPressure <= m_highestPressureInStep4 * 0.5 && m_currentPressure > 0) {
                    QMessageBox::information(this, "提示", "压力已减少50%，请检查止血效果!");
                }
                // Update chart.
                updatePressureChart();
            }
        });
        layout->addWidget(updateButton);
    }
    
    // Create chart series.
    m_series = new QLineSeries();
    m_series->setName("压力曲线");
    
    // Create chart and add series.
    QChart* chart = new QChart();
    chart->addSeries(m_series);
    chart->setTitle("压力监测图表");
    
    // Create X-axis.
    QValueAxis *axisX = new QValueAxis();
    axisX->setTitleText("时间点");
    axisX->setRange(0, 30); // Initial range.
    
    // Create Y-axis.
    QValueAxis *axisY = new QValueAxis();
    axisY->setTitleText("压力 (mmHg)");
    // Initial Y-axis range, considering max pressure.
    axisY->setRange(0, std::max(2500, m_maxPressure + 500));
    
    // Add axes to chart and attach series.
    chart->addAxis(axisX, Qt::AlignBottom);
    chart->addAxis(axisY, Qt::AlignLeft);
    m_series->attachAxis(axisX);
    m_series->attachAxis(axisY);
    
    // Create chart view.
    m_chartView = new QChartView(chart);
    m_chartView->setRenderHint(QPainter::Antialiasing); // Enable anti-aliasing.
    m_chartView->setMinimumHeight(250); // Set minimum height for the chart.
    
    // Add chart view to layout.
    layout->addWidget(m_chartView);
    
    // Informational label for 50% drop.
    QLabel* infoLabel = new QLabel("当压力减少50%时会提示检查止血效果");
    layout->addWidget(infoLabel);
    
    // "End Collection" button.
    QPushButton* endButton = new QPushButton("结束采集");
    connect(endButton, &QPushButton::clicked, this, &MainWindow::endCollection);
    layout->addWidget(endButton);
    // Set page layout.
    widget->setLayout(layout);
    return widget;
}

/**
 * @brief Event filter to handle mouse wheel events on pressure input fields.
 * 
 * Allows adjusting the pressure value using the mouse wheel.
 * @param watched The QObject that emitted the event.
 * @param event The QEvent that occurred.
 * @return True if the event was handled, false otherwise.
 */
bool MainWindow::eventFilter(QObject *watched, QEvent *event)
{
    // Check if the event is a mouse wheel event.
    if (event->type() == QEvent::Wheel) 
    {
        // Cast the watched object to QLineEdit.
        QLineEdit* lineEdit = qobject_cast<QLineEdit*>(watched);
        // Check if it's a QLineEdit and its text contains "mmHg" (indicates a pressure field).
        if (lineEdit && lineEdit->text().contains("mmHg"))
        {
            // Cast the event to QWheelEvent.
            QWheelEvent *wheelEvent = static_cast<QWheelEvent*>(event);
            // Get the wheel delta (positive for up, negative for down).
            int delta = wheelEvent->angleDelta().y();
            
            // Adjust current pressure based on wheel direction.
            if (delta > 0) {
                // Scroll up: increase pressure by 50.
                m_currentPressure += 50;
            } else if (delta < 0) {
                // Scroll down: decrease pressure by 50, minimum 0.
                m_currentPressure = std::max(0, m_currentPressure - 50);
            }
            
            // Update the QLineEdit text.
            lineEdit->setText(QString::number(m_currentPressure) + " mmHg");
            
            // Update the progress bar if it's valid (not null).
            if (m_pressureBar) { 
                if (m_currentStep == 3) {
                    // Step 3: progress bar min value is 1000.
                    m_pressureBar->setValue(std::max(1000, m_currentPressure));
                } else {
                    // Steps 1 & 2: show current pressure directly.
                    m_pressureBar->setValue(m_currentPressure);
                }
            }

            // Update overall max pressure.
            if (m_currentPressure > m_maxPressure) {
                m_maxPressure = m_currentPressure;
            }
            
            // If in step 4, handle chart update and 50% drop detection.
            if (m_currentStep == 4) {
                if (m_currentPressure > m_highestPressureInStep4) {
                    m_highestPressureInStep4 = m_currentPressure;
                } else if (m_highestPressureInStep4 > 0 && m_currentPressure <= m_highestPressureInStep4 * 0.5 && m_currentPressure > 0) {
                     QMessageBox::information(this, "提示", "压力已减少50%，请检查止血效果!");
                }
                updatePressureChart();
            }
            
            // Check for automatic step transitions.
            checkStepTransition();
            
            return true; // Event handled.
        }
    }
    
    // Pass unhandled events to the base class.
    return QMainWindow::eventFilter(watched, event);
}

/**
 * @brief Sets the current step of the application.
 * 
 * Updates the QStackedWidget to display the page for the given step,
 * updates member pointers to the controls on the new page, and refreshes their values.
 * @param step The step number to set (1-4).
 */
void MainWindow::setCurrentStep(int step)
{
    // Validate the step number.
    if (step >= 1 && step <= 4) {
        m_currentStep = step; // Update the current step member.
        // Set the current page in the QStackedWidget.
        m_stackedWidget->setCurrentIndex(step - 1);
        
        // Get a pointer to the currently displayed page.
        QWidget* currentPage = m_stackedWidget->currentWidget();
        if (currentPage) {
            // Find common controls on the current page by their object names.
            // These object names must be set when the widgets are created.
            m_pressureEdit = currentPage->findChild<QLineEdit*>("pressureEdit");
            m_pressureBar = currentPage->findChild<QProgressBar*>("pressureBar"); 
            m_timerEdit = currentPage->findChild<QLineEdit*>("timerEdit");
            m_collectionIdEdit = currentPage->findChild<QLineEdit*>("collectionIdEdit");
            m_idEdit = currentPage->findChild<QLineEdit*>("idEdit");

            // Refresh the values of the common controls.
            if (m_pressureEdit) {
                m_pressureEdit->setText(QString::number(m_currentPressure) + " mmHg");
            }
            if (m_pressureBar) { // If a progress bar is found on this page.
                if (m_currentStep == 3) {
                    // Step 3: progress bar min value is 1000.
                    m_pressureBar->setValue(std::max(1000, m_currentPressure));
                } else { // Steps 1, 2.
                    m_pressureBar->setValue(m_currentPressure);
                }
            }
            // updateTimer() will refresh m_timerEdit if it's found.
            updateTimer(); 
            if (m_collectionIdEdit) {
                m_collectionIdEdit->setText(QString::number(m_currentCollectionId));
            }
            if (m_idEdit) {
                m_idEdit->setText(QString::number(m_currentId));
            }
        }

        // Specific logic for entering step 4.
        if (m_currentStep == 4) {
            // Initialize highest pressure for 50% drop detection.
            m_highestPressureInStep4 = m_currentPressure; 
            // Clear any previous data from the chart series.
            if (m_series) m_series->clear(); 
            // Reset chart axes if the chart view is valid.
            if (m_chartView) { 
                QList<QAbstractAxis*> axes = m_chartView->chart()->axes();
                for(QAbstractAxis* axis : axes) {
                    if(axis->orientation() == Qt::Horizontal) axis->setRange(0,30); // Reset X-axis.
                    // Y-axis range could be reset or adjusted here if needed.
                }
            }
        }
        
        // Update the window title to reflect the current step.
        QString stepTitle;
        switch (step) {
            case 1: stepTitle = "固定止血带"; break;
            case 2: stepTitle = "旋压止血"; break;
            case 3: stepTitle = "自动气压止血"; break;
            case 4: stepTitle = "压力监测"; break;
        }
        setWindowTitle("止血带数据采集程序 - " + stepTitle);
        
        // Record data when the step changes.
        recordData();
    }
}

/**
 * @brief Ends the current data collection session.
 * 
 * Records the final data point, gets a new collection ID, resets the collection state,
 * and returns to step 1.
 */
void MainWindow::endCollection()
{
    // Record the last data point for the current collection.
    recordData();
    
    // Get a new ID for the next collection session.
    m_currentCollectionId = DatabaseManager::instance().getNewCollectionId();
    
    // Reset the collection state (timers, pressure, etc.).
    resetCollection();
    
    // Return to step 1.
    setCurrentStep(1);
    
    // Ensure the timer display is updated immediately.
    QTimer::singleShot(0, this, &MainWindow::updateTimer);
}
