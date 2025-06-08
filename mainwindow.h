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
#include <QApplication> // Add QApplication header file

// Use Qt Charts namespace
QT_CHARTS_USE_NAMESPACE

/**
 * @brief The MainWindow class for the tourniquet data collection application.
 * 
 * This class manages the user interface, including different steps of the
 * data collection process, timers, data recording, and pressure monitoring.
 */
class MainWindow : public QMainWindow
{
    Q_OBJECT // Macro for classes that use Qt's signal and slot mechanism.

public:
    /**
     * @brief Constructor for MainWindow.
     * @param parent The parent widget, defaults to nullptr.
     */
    explicit MainWindow(QWidget *parent = nullptr);

    /**
     * @brief Destructor for MainWindow.
     */
    ~MainWindow();
    
    /**
     * @brief Event filter for handling specific events, e.g., mouse wheel for pressure adjustment.
     * @param watched The object that is being watched.
     * @param event The event that occurred.
     * @return True if the event was handled, false otherwise.
     */
    bool eventFilter(QObject *watched, QEvent *event) override;

private slots:
    /**
     * @brief Slot to update the timer display.
     * 
     * Called periodically by m_timerUpdateTimer.
     */
    void updateTimer();

    /**
     * @brief Slot to record current data to the database.
     * 
     * Called periodically by m_dataRecordTimer.
     */
    void recordData();

    /**
     * @brief Slot to update the pressure value (primarily for simulation).
     * 
     * Called periodically by m_pressureUpdateTimer if simulation is enabled.
     */
    void updatePressure();

    /**
     * @brief Slot called when the 'Completed' button in step 1 is clicked.
     * 
     * Transitions the application to step 2.
     */
    void step1Completed();

    /**
     * @brief Slot to check conditions for automatic transition to the next step.
     * 
     * E.g., checks pressure thresholds for moving from step 2 to 3, or 3 to 4.
     */
    void checkStepTransition();

    /**
     * @brief Slot to update the pressure chart in step 4.
     */
    void updatePressureChart();

    /**
     * @brief Slot to handle manual pressure updates from user input.
     * @param pressureText The pressure value as a string from the QLineEdit.
     */
    void manualUpdatePressure(const QString& pressureText);
    
    /**
     * @brief Slot called when the 'End Collection' button is clicked.
     * 
     * Resets the collection process and returns to step 1.
     */
    void endCollection();

private:
    /**
     * @brief Creates the widget for step 1 (Fixed Tourniquet).
     * @return Pointer to the created QWidget.
     */
    QWidget* createStep1Widget();

    /**
     * @brief Creates the widget for step 2 (Spin Tourniquet).
     * @return Pointer to the created QWidget.
     */
    QWidget* createStep2Widget();

    /**
     * @brief Creates the widget for step 3 (Automatic Pneumatic Tourniquet).
     * @return Pointer to the created QWidget.
     */
    QWidget* createStep3Widget();

    /**
     * @brief Creates the widget for step 4 (Pressure Monitoring).
     * @return Pointer to the created QWidget.
     */
    QWidget* createStep4Widget();

    /**
     * @brief Sets the current step of the application.
     * 
     * Updates the UI to display the specified step.
     * @param step The step number (1-4).
     */
    void setCurrentStep(int step);
    
    /**
     * @brief Resets the data collection process.
     * 
     * Resets timers, pressure values, and IDs.
     */
    void resetCollection();
    
    /**
     * @brief Checks the database connection and reinitializes if necessary.
     */
    void checkDatabaseConnection();

    // Member variables
    QStackedWidget* m_stackedWidget; ///< Manages the different pages for each step.

    // Common controls, pointers updated based on current page
    QLineEdit* m_pressureEdit;       ///< QLineEdit for current pressure input/display.
    QProgressBar* m_pressureBar;     ///< QProgressBar to visualize current pressure.
    QLineEdit* m_timerEdit;          ///< QLineEdit to display the elapsed time.
    QLineEdit* m_idEdit;             ///< QLineEdit to display the current data record ID.
    QLineEdit* m_collectionIdEdit;   ///< QLineEdit to display the current collection session ID.

    // Timers
    QTimer* m_timerUpdateTimer;    ///< Timer for updating the elapsed time display.
    QTimer* m_dataRecordTimer;     ///< Timer for periodically recording data.
    QTimer* m_pressureUpdateTimer; ///< Timer for simulating pressure updates.
    QTime m_startTime;             ///< Stores the start time of the current collection.

    // State variables
    int m_currentStep;             ///< The current step number (1-4).
    int m_currentId;               ///< The current ID for the data record.
    int m_currentCollectionId;     ///< The current ID for the collection session.
    int m_currentPressure;         ///< The current pressure value in mmHg.
    int m_maxPressure;             ///< The maximum pressure recorded during the current session.
    int m_highestPressureInStep4;  ///< Highest pressure recorded specifically in step 4, for 50% drop detection.

    // Chart related members
    QChartView* m_chartView;       ///< View for displaying the pressure chart.
    QLineSeries* m_series;         ///< Data series for the pressure chart.

    // Simulation flag
    bool m_simulateData;           ///< Flag to enable/disable data simulation.
};

#endif // MAINWINDOW_H
