#include "DatabaseManager.h"
#include <QStandardPaths>
#include <QDir>

DatabaseManager& DatabaseManager::instance()
{
    static DatabaseManager instance;
    return instance;
}

DatabaseManager::DatabaseManager()
{
}

DatabaseManager::~DatabaseManager()
{
    if (m_db.isOpen()) {
        m_db.close();
    }
}

bool DatabaseManager::connect(const QString& path)
{
    m_db = QSqlDatabase::addDatabase("QSQLITE");
    m_db.setDatabaseName(path);

    if (!m_db.open()) {
        qDebug() << "Error: connection with database failed";
        return false;
    } else {
        qDebug() << "Database: connection ok";
        initTables();
        return true;
    }
}

void DatabaseManager::initTables()
{
    QSqlQuery query;

    // 用户表
    query.exec("CREATE TABLE IF NOT EXISTS Users ("
               "id INTEGER PRIMARY KEY AUTOINCREMENT, "
               "username TEXT UNIQUE NOT NULL, "
               "password TEXT NOT NULL, "
               "phone TEXT)");

    // 航班表
    query.exec("CREATE TABLE IF NOT EXISTS Flights ("
               "id INTEGER PRIMARY KEY AUTOINCREMENT, "
               "flight_number TEXT NOT NULL, "
               "origin TEXT NOT NULL, "
               "destination TEXT NOT NULL, "
               "departure_time DATETIME NOT NULL, "
               "arrival_time DATETIME NOT NULL, "
               "price REAL NOT NULL, "
               "total_seats INTEGER NOT NULL, "
               "available_seats INTEGER NOT NULL)");

    // 订单表
    query.exec("CREATE TABLE IF NOT EXISTS Orders ("
               "id INTEGER PRIMARY KEY AUTOINCREMENT, "
               "user_id INTEGER NOT NULL, "
               "flight_id INTEGER NOT NULL, "
               "order_time DATETIME NOT NULL, "
               "status TEXT NOT NULL, "
               "FOREIGN KEY(user_id) REFERENCES Users(id), "
               "FOREIGN KEY(flight_id) REFERENCES Flights(id))");
}

bool DatabaseManager::registerUser(const QString& username, const QString& password, const QString& phone)
{
    if (isUsernameExists(username)) {
        return false;
    }

    QSqlQuery query;
    query.prepare("INSERT INTO Users (username, password, phone) VALUES (:username, :password, :phone)");
    query.bindValue(":username", username);
    query.bindValue(":password", password);
    query.bindValue(":phone", phone);

    return query.exec();
}

bool DatabaseManager::loginUser(const QString& username, const QString& password, User& userInfo)
{
    QSqlQuery query;
    query.prepare("SELECT id, username, password, phone FROM Users WHERE username = :username AND password = :password");
    query.bindValue(":username", username);
    query.bindValue(":password", password);

    if (query.exec() && query.next()) {
        userInfo.id = query.value("id").toInt();
        userInfo.username = query.value("username").toString();
        userInfo.password = query.value("password").toString();
        userInfo.phone = query.value("phone").toString();
        return true;
    }
    return false;
}

bool DatabaseManager::isUsernameExists(const QString& username)
{
    QSqlQuery query;
    query.prepare("SELECT id FROM Users WHERE username = :username");
    query.bindValue(":username", username);
    if (query.exec() && query.next()) {
        return true;
    }
    return false;
}

bool DatabaseManager::addFlight(const Flight& flight)
{
    QSqlQuery query;
    query.prepare("INSERT INTO Flights (flight_number, origin, destination, departure_time, arrival_time, price, total_seats, available_seats) "
                  "VALUES (:flight_number, :origin, :destination, :departure_time, :arrival_time, :price, :total_seats, :available_seats)");
    query.bindValue(":flight_number", flight.flightNumber);
    query.bindValue(":origin", flight.origin);
    query.bindValue(":destination", flight.destination);
    query.bindValue(":departure_time", flight.departureTime);
    query.bindValue(":arrival_time", flight.arrivalTime);
    query.bindValue(":price", flight.price);
    query.bindValue(":total_seats", flight.totalSeats);
    query.bindValue(":available_seats", flight.availableSeats);

    return query.exec();
}

QList<Flight> DatabaseManager::queryFlights(const QString& origin, const QString& destination, const QDate& date)
{
    QList<Flight> flights;
    QSqlQuery query;
    
    // 构建查询语句，日期比较需要注意，这里假设查询当天的航班
    // SQLite的日期比较可能需要字符串转换，或者使用BETWEEN
    // 这里简单处理，查询出发时间在指定日期当天的航班
    
    QString queryString = "SELECT * FROM Flights WHERE 1=1";
    if (!origin.isEmpty()) {
        queryString += " AND origin = :origin";
    }
    if (!destination.isEmpty()) {
        queryString += " AND destination = :destination";
    }
    // 日期过滤
    if (date.isValid()) {
        queryString += " AND date(departure_time) = :date";
    }

    query.prepare(queryString);
    if (!origin.isEmpty()) query.bindValue(":origin", origin);
    if (!destination.isEmpty()) query.bindValue(":destination", destination);
    if (date.isValid()) query.bindValue(":date", date.toString("yyyy-MM-dd"));

    if (query.exec()) {
        while (query.next()) {
            Flight f;
            f.id = query.value("id").toInt();
            f.flightNumber = query.value("flight_number").toString();
            f.origin = query.value("origin").toString();
            f.destination = query.value("destination").toString();
            f.departureTime = query.value("departure_time").toDateTime();
            f.arrivalTime = query.value("arrival_time").toDateTime();
            f.price = query.value("price").toDouble();
            f.totalSeats = query.value("total_seats").toInt();
            f.availableSeats = query.value("available_seats").toInt();
            flights.append(f);
        }
    } else {
        qDebug() << "Query flights failed:" << query.lastError().text();
    }
    return flights;
}

QList<Flight> DatabaseManager::getAllFlights()
{
    return queryFlights("", "", QDate());
}

Flight DatabaseManager::getFlightById(int flightId)
{
    Flight f;
    f.id = -1; // Invalid
    QSqlQuery query;
    query.prepare("SELECT * FROM Flights WHERE id = :id");
    query.bindValue(":id", flightId);
    if (query.exec() && query.next()) {
        f.id = query.value("id").toInt();
        f.flightNumber = query.value("flight_number").toString();
        f.origin = query.value("origin").toString();
        f.destination = query.value("destination").toString();
        f.departureTime = query.value("departure_time").toDateTime();
        f.arrivalTime = query.value("arrival_time").toDateTime();
        f.price = query.value("price").toDouble();
        f.totalSeats = query.value("total_seats").toInt();
        f.availableSeats = query.value("available_seats").toInt();
    }
    return f;
}

bool DatabaseManager::createOrder(int userId, int flightId)
{
    m_db.transaction();

    // 1. 检查余票
    QSqlQuery checkQuery;
    checkQuery.prepare("SELECT available_seats FROM Flights WHERE id = :id");
    checkQuery.bindValue(":id", flightId);
    if (!checkQuery.exec() || !checkQuery.next()) {
        m_db.rollback();
        return false;
    }

    int seats = checkQuery.value("available_seats").toInt();
    if (seats <= 0) {
        m_db.rollback();
        return false;
    }

    // 2. 扣减余票
    QSqlQuery updateQuery;
    updateQuery.prepare("UPDATE Flights SET available_seats = available_seats - 1 WHERE id = :id");
    updateQuery.bindValue(":id", flightId);
    if (!updateQuery.exec()) {
        m_db.rollback();
        return false;
    }

    // 3. 创建订单
    QSqlQuery insertQuery;
    insertQuery.prepare("INSERT INTO Orders (user_id, flight_id, order_time, status) VALUES (:uid, :fid, :time, :status)");
    insertQuery.bindValue(":uid", userId);
    insertQuery.bindValue(":fid", flightId);
    insertQuery.bindValue(":time", QDateTime::currentDateTime());
    insertQuery.bindValue(":status", "booked");
    
    if (!insertQuery.exec()) {
        m_db.rollback();
        return false;
    }

    return m_db.commit();
}

QList<Order> DatabaseManager::getUserOrders(int userId)
{
    QList<Order> orders;
    QSqlQuery query;
    query.prepare("SELECT * FROM Orders WHERE user_id = :uid");
    query.bindValue(":uid", userId);

    if (query.exec()) {
        while (query.next()) {
            Order o;
            o.id = query.value("id").toInt();
            o.userId = query.value("user_id").toInt();
            o.flightId = query.value("flight_id").toInt();
            o.orderTime = query.value("order_time").toDateTime();
            o.status = query.value("status").toString();
            orders.append(o);
        }
    }
    return orders;
}

bool DatabaseManager::updateOrderStatus(int orderId, const QString& status)
{
    QSqlQuery query;
    query.prepare("UPDATE Orders SET status = :status WHERE id = :id");
    query.bindValue(":status", status);
    query.bindValue(":id", orderId);
    return query.exec();
}
