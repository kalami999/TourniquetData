#include <QApplication>
#include "mainwindow.h"
#include "databasemanager.h"

/**
 * @brief The main entry point for the TourniquetData application.
 * 
 * Initializes the application, database, and the main window.
 * @param argc The number of command-line arguments.
 * @param argv The array of command-line arguments.
 * @return The exit status of the application.
 */
int main(int argc, char *argv[]) {
    // Create a QApplication instance
    QApplication a(argc, argv);
    
    // Initialize the database
    // This ensures the database is ready before the main window uses it.
    DatabaseManager::instance().initDatabase();
    
    // Create and display the main window
    // The MainWindow class encapsulates the application's user interface and logic.
    MainWindow w;
    // Show the main window maximized for better user experience.
    w.showMaximized();
    
    // Start the Qt event loop.
    return QApplication::exec();
}

