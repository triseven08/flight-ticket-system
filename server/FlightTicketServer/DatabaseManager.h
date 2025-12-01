#ifndef DATABASEMANAGER_H
#define DATABASEMANAGER_H

#include <QString>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QDateTime>
#include <QList>
#include <QVariant>
#include <QDebug>

// 数据结构定义

struct User {
    int id;
    QString username;
    QString password; // 实际项目中应存储哈希值
    QString phone;
};

struct Flight {
    int id;
    QString flightNumber;
    QString origin;
    QString destination;
    QDateTime departureTime;
    QDateTime arrivalTime;
    double price;
    int totalSeats;
    int availableSeats;
};

struct Order {
    int id;
    int userId;
    int flightId;
    QDateTime orderTime;
    QString status; // "booked", "cancelled", etc.
};

class DatabaseManager
{
public:
    static DatabaseManager& instance();

    // 初始化数据库连接
    bool connect(const QString& path = "flight_system.db");
    
    // 初始化表结构
    void initTables();

    // 用户相关接口
    bool registerUser(const QString& username, const QString& password, const QString& phone);
    bool loginUser(const QString& username, const QString& password, User& userInfo);
    bool isUsernameExists(const QString& username);

    // 航班相关接口
    bool addFlight(const Flight& flight);
    QList<Flight> queryFlights(const QString& origin, const QString& destination, const QDate& date);
    QList<Flight> getAllFlights();
    Flight getFlightById(int flightId);

    // 订单相关接口
    bool createOrder(int userId, int flightId);
    QList<Order> getUserOrders(int userId);
    bool updateOrderStatus(int orderId, const QString& status);

private:
    DatabaseManager();
    ~DatabaseManager();
    DatabaseManager(const DatabaseManager&) = delete;
    DatabaseManager& operator=(const DatabaseManager&) = delete;

    QSqlDatabase m_db;
};

#endif // DATABASEMANAGER_H
