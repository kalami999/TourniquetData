#include "databasemanager.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>
#include <QDir>

DatabaseManager& DatabaseManager::instance()
{
    static DatabaseManager instance;
    return instance;
}

DatabaseManager::DatabaseManager(QObject *parent) : QObject(parent), m_lastId(0), m_currentCollectionId(1)
{
}

DatabaseManager::~DatabaseManager()
{
    if (m_db.isOpen()) {
        m_db.close();
    }
}

bool DatabaseManager::initDatabase()
{
    m_db = QSqlDatabase::addDatabase("QSQLITE");
    m_db.setDatabaseName("my.db");
    
    if (!m_db.open()) {
        qDebug() << "Failed to open database:" << m_db.lastError().text();
        return false;
    }
    
    // 检查表是否存在
    QSqlQuery checkQuery;
    checkQuery.exec("SELECT name FROM sqlite_master WHERE type='table' AND name='tourniquet_data'");
    bool tableExists = checkQuery.next();
    
    // 如果表已存在，删除它以确保结构一致性
    if (tableExists) {
        QSqlQuery dropQuery;
        if (!dropQuery.exec("DROP TABLE tourniquet_data")) {
            qDebug() << "Failed to drop existing table:" << dropQuery.lastError().text();
            return false;
        }
    }
    
    // 创建新表 - 添加采集总ID字段
    QSqlQuery query;
    if (!query.exec("CREATE TABLE IF NOT EXISTS tourniquet_data ("
                   "ID INTEGER PRIMARY KEY, "
                   "CollectionID INTEGER, "
                   "Time TEXT, "
                   "Step INTEGER, "
                   "Pressure INTEGER)")) {
        qDebug() << "Failed to create table:" << query.lastError().text();
        return false;
    }
    
    // 获取最后一个ID
    if (query.exec("SELECT MAX(ID) FROM tourniquet_data")) {
        if (query.next()) {
            m_lastId = query.value(0).toInt();
        }
    }
    
    // 获取最后一个采集总ID
    if (query.exec("SELECT MAX(CollectionID) FROM tourniquet_data")) {
        if (query.next()) {
            int maxCollectionId = query.value(0).toInt();
            if (maxCollectionId > 0) {
                m_currentCollectionId = maxCollectionId;
            }
        }
    }
    
    return true;
}

bool DatabaseManager::recordData(int id, int collectionId, const QString& time, int step, int pressure)
{
    QMutexLocker locker(&m_mutex);
    
    QSqlQuery query;
    query.prepare("INSERT INTO tourniquet_data (ID, CollectionID, Time, Step, Pressure) "
                 "VALUES (?, ?, ?, ?, ?)");
    query.addBindValue(id);
    query.addBindValue(collectionId);
    query.addBindValue(time);
    query.addBindValue(step);
    query.addBindValue(pressure);
    
    if (!query.exec()) {
        qDebug() << "Failed to insert data:" << query.lastError().text();
        return false;
    }
    
    m_lastId = id;
    return true;
}

int DatabaseManager::getNewId()
{
    QMutexLocker locker(&m_mutex);
    return ++m_lastId;
}

int DatabaseManager::getCurrentCollectionId()
{
    QMutexLocker locker(&m_mutex);
    return m_currentCollectionId;
}

int DatabaseManager::getNewCollectionId()
{
    QMutexLocker locker(&m_mutex);
    return ++m_currentCollectionId;
}

int DatabaseManager::getMaxPressure()
{
    QMutexLocker locker(&m_mutex);
    
    QSqlQuery query;
    if (query.exec("SELECT MAX(Pressure) FROM tourniquet_data")) {
        if (query.next()) {
            return query.value(0).toInt();
        }
    }
    
    return 0;
}