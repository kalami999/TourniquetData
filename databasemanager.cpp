#include "databasemanager.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>
#include <QDir>

/**
 * @brief Returns the singleton instance of the DatabaseManager.
 * 
 * This static method ensures that only one instance of DatabaseManager exists.
 * @return Reference to the DatabaseManager instance.
 */
DatabaseManager& DatabaseManager::instance()
{
    // Static instance created on first call.
    static DatabaseManager instance;
    return instance;
}

/**
 * @brief Private constructor for the DatabaseManager.
 * 
 * Initializes member variables.
 * @param parent The parent QObject.
 */
DatabaseManager::DatabaseManager(QObject *parent) : QObject(parent), m_lastId(0), m_currentCollectionId(1)
{
    // Constructor body (currently empty).
}

/**
 * @brief Destructor for the DatabaseManager.
 * 
 * Closes the database connection if it is open.
 */
DatabaseManager::~DatabaseManager()
{
    // Check if the database connection is open.
    if (m_db.isOpen()) {
        // Close the database connection.
        m_db.close();
    }
}

/**
 * @brief Initializes the SQLite database.
 * 
 * Sets up the database connection, drops the existing table if present to ensure schema consistency,
 * and creates a new table for storing tourniquet data. It also retrieves the last used ID
 * and collection ID from the database.
 * @return True if the database is initialized successfully, false otherwise.
 */
bool DatabaseManager::initDatabase()
{
    // Add the SQLite database driver.
    m_db = QSqlDatabase::addDatabase("QSQLITE");
    // Set the database name. The file will be created in the application's working directory.
    m_db.setDatabaseName("my.db");
    
    // Attempt to open the database.
    if (!m_db.open()) {
        // Log an error if opening the database fails.
        qDebug() << "Failed to open database:" << m_db.lastError().text();
        return false;
    }
    
    // Prepare a query to check if the 'tourniquet_data' table exists.
    QSqlQuery checkQuery;
    checkQuery.exec("SELECT name FROM sqlite_master WHERE type='table' AND name='tourniquet_data'");
    // Check if the query returned any rows, indicating the table exists.
    bool tableExists = checkQuery.next();
    
    // If the table already exists, drop it.
    // This is done to ensure a clean state and consistent table structure.
    if (tableExists) {
        QSqlQuery dropQuery;
        // Execute the DROP TABLE command.
        if (!dropQuery.exec("DROP TABLE tourniquet_data")) {
            // Log an error if dropping the table fails.
            qDebug() << "Failed to drop existing table:" << dropQuery.lastError().text();
            return false;
        }
    }
    
    // Prepare a query to create the 'tourniquet_data' table if it doesn't exist.
    // The table includes columns for ID, CollectionID, Time, Step, and Pressure.
    QSqlQuery query;
    if (!query.exec("CREATE TABLE IF NOT EXISTS tourniquet_data ("
                   "ID INTEGER PRIMARY KEY, "
                   "CollectionID INTEGER, "
                   "Time TEXT, "
                   "Step INTEGER, "
                   "Pressure INTEGER)")) {
        // Log an error if creating the table fails.
        qDebug() << "Failed to create table:" << query.lastError().text();
        return false;
    }
    
    // Retrieve the maximum ID from the table to initialize m_lastId.
    if (query.exec("SELECT MAX(ID) FROM tourniquet_data")) {
        if (query.next()) {
            // Update m_lastId with the maximum ID found.
            m_lastId = query.value(0).toInt();
        }
    }
    
    // Retrieve the maximum CollectionID from the table to initialize m_currentCollectionId.
    if (query.exec("SELECT MAX(CollectionID) FROM tourniquet_data")) {
        if (query.next()) {
            // Get the maximum collection ID.
            int maxCollectionId = query.value(0).toInt();
            // If a valid collection ID is found, update m_currentCollectionId.
            if (maxCollectionId > 0) {
                m_currentCollectionId = maxCollectionId;
            }
        }
    }
    
    // Return true if initialization is successful.
    return true;
}

/**
 * @brief Records a new data entry into the 'tourniquet_data' table.
 * 
 * This method is thread-safe due to the use of QMutexLocker.
 * @param id The unique ID for this data record.
 * @param collectionId The ID for the current data collection session.
 * @param time The timestamp of the data record.
 * @param step The current step in the tourniquet process.
 * @param pressure The recorded pressure value.
 * @return True if data is recorded successfully, false otherwise.
 */
bool DatabaseManager::recordData(int id, int collectionId, const QString& time, int step, int pressure)
{
    // Lock the mutex to ensure thread safety.
    QMutexLocker locker(&m_mutex);
    
    // Prepare an SQL query for inserting data.
    QSqlQuery query;
    query.prepare("INSERT INTO tourniquet_data (ID, CollectionID, Time, Step, Pressure) "
                 "VALUES (?, ?, ?, ?, ?)");
    // Bind values to the prepared query.
    query.addBindValue(id);
    query.addBindValue(collectionId);
    query.addBindValue(time);
    query.addBindValue(step);
    query.addBindValue(pressure);
    
    // Execute the query.
    if (!query.exec()) {
        // Log an error if data insertion fails.
        qDebug() << "Failed to insert data:" << query.lastError().text();
        return false;
    }
    
    // Update the last used ID.
    m_lastId = id;
    // Return true if data insertion is successful.
    return true;
}

/**
 * @brief Gets a new unique ID for a data record.
 * 
 * This method is thread-safe. It increments and returns the last used ID.
 * @return The next available unique ID.
 */
int DatabaseManager::getNewId()
{
    // Lock the mutex for thread safety.
    QMutexLocker locker(&m_mutex);
    // Increment and return the last ID.
    return ++m_lastId;
}

/**
 * @brief Gets the current collection ID.
 * 
 * This method is thread-safe.
 * @return The ID of the current data collection session.
 */
int DatabaseManager::getCurrentCollectionId()
{
    // Lock the mutex for thread safety.
    QMutexLocker locker(&m_mutex);
    // Return the current collection ID.
    return m_currentCollectionId;
}

/**
 * @brief Gets a new collection ID for a new data collection session.
 * 
 * This method is thread-safe. It increments and returns the current collection ID.
 * @return The next available collection ID.
 */
int DatabaseManager::getNewCollectionId()
{
    // Lock the mutex for thread safety.
    QMutexLocker locker(&m_mutex);
    // Increment and return the current collection ID.
    return ++m_currentCollectionId;
}

/**
 * @brief Gets the maximum pressure recorded in the 'tourniquet_data' table.
 * 
 * This method is thread-safe.
 * @return The maximum pressure value found in the database, or 0 if no data exists.
 */
int DatabaseManager::getMaxPressure()
{
    // Lock the mutex for thread safety.
    QMutexLocker locker(&m_mutex);
    
    // Prepare a query to select the maximum pressure.
    QSqlQuery query;
    if (query.exec("SELECT MAX(Pressure) FROM tourniquet_data")) {
        // If the query is successful and returns a row.
        if (query.next()) {
            // Return the maximum pressure value.
            return query.value(0).toInt();
        }
    }
    
    // Return 0 if no data is found or an error occurs.
    return 0;
}
