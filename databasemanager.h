#ifndef DATABASEMANAGER_H
#define DATABASEMANAGER_H

#include <QObject>
#include <QSqlDatabase>
#include <QMutex>

/**
 * @brief Manages database operations for the tourniquet data.
 * 
 * This class is a singleton and provides an interface for initializing the database,
 * recording data, and retrieving IDs.
 */
class DatabaseManager : public QObject
{
    Q_OBJECT

public:
    /**
     * @brief Returns the singleton instance of the DatabaseManager.
     * @return Reference to the DatabaseManager instance.
     */
    static DatabaseManager& instance();
    
    /**
     * @brief Initializes the SQLite database.
     * 
     * Creates the database file if it doesn't exist and sets up the necessary table.
     * @return True if initialization is successful, false otherwise.
     */
    bool initDatabase();
    
    /**
     * @brief Records a new data entry into the database.
     * @param id The unique ID for this data record.
     * @param collectionId The ID for the current data collection session.
     * @param time The timestamp of the data record.
     * @param step The current step in the tourniquet process.
     * @param pressure The recorded pressure value.
     * @return True if data is recorded successfully, false otherwise.
     */
    bool recordData(int id, int collectionId, const QString& time, int step, int pressure);
    
    /**
     * @brief Gets a new unique ID for a data record.
     * @return The next available unique ID.
     */
    int getNewId();
    
    /**
     * @brief Gets the current collection ID.
     * @return The ID of the current data collection session.
     */
    int getCurrentCollectionId();
    
    /**
     * @brief Gets a new collection ID for a new data collection session.
     * @return The next available collection ID.
     */
    int getNewCollectionId();
    
    /**
     * @brief Gets the maximum pressure recorded in the database.
     * @return The maximum pressure value.
     */
    int getMaxPressure();

private:
    /**
     * @brief Private constructor for the singleton pattern.
     * @param parent The parent QObject, defaults to nullptr.
     */
    explicit DatabaseManager(QObject *parent = nullptr);

    /**
     * @brief Destructor. Closes the database connection if open.
     */
    ~DatabaseManager();
    
    // Disable copy constructor and assignment operator for singleton
    /**
     * @brief Deleted copy constructor.
     */
    DatabaseManager(const DatabaseManager&) = delete;
    /**
     * @brief Deleted assignment operator.
     */
    DatabaseManager& operator=(const DatabaseManager&) = delete;
    
    QSqlDatabase m_db;      ///< The QSqlDatabase object representing the database connection.
    QMutex m_mutex;         ///< Mutex for thread-safe operations.
    int m_lastId;           ///< The last used ID for data records.
    int m_currentCollectionId; ///< The ID for the current data collection session.
};

#endif // DATABASEMANAGER_H

