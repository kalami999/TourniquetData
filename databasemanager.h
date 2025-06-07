#ifndef DATABASEMANAGER_H
#define DATABASEMANAGER_H

#include <QObject>
#include <QSqlDatabase>
#include <QMutex>

class DatabaseManager : public QObject
{
    Q_OBJECT

public:
    static DatabaseManager& instance();
    
    // 初始化数据库
    bool initDatabase();
    
    // 记录数据
    bool recordData(int id, int collectionId, const QString& time, int step, int pressure);
    
    // 获取新ID
    int getNewId();
    
    // 获取当前采集总ID
    int getCurrentCollectionId();
    
    // 获取新的采集总ID
    int getNewCollectionId();
    
    // 获取最大压力
    int getMaxPressure();

private:
    explicit DatabaseManager(QObject *parent = nullptr);
    ~DatabaseManager();
    
    // 禁止复制
    DatabaseManager(const DatabaseManager&) = delete;
    DatabaseManager& operator=(const DatabaseManager&) = delete;
    
    QSqlDatabase m_db;
    QMutex m_mutex;
    int m_lastId;
    int m_currentCollectionId;
};

#endif // DATABASEMANAGER_H
