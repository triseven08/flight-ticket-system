#include "mainwindow.h"
#include "./ui_mainwindow.h"
#include <QMessageBox>
#include <QDate>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    // 设置窗口名
    setWindowTitle("航班票务管理系统 - 测试客户端");
    // 设置临时窗口大小
    resize(800, 600);

    // 初始化数据库 (仅用于测试，实际应在服务器端)
    if (!DatabaseManager::instance().connect("client_test.db")) {
        QMessageBox::critical(this, "错误", "无法连接数据库");
    }
    
    m_currentUser.id = -1; // 未登录
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::on_btn_register_clicked()
{
    QString username = ui->lineEdit_username->text();
    QString password = ui->lineEdit_password->text();
    QString phone = ui->lineEdit_phone->text();

    if (username.isEmpty() || password.isEmpty()) {
        QMessageBox::warning(this, "警告", "用户名和密码不能为空");
        return;
    }

    if (DatabaseManager::instance().registerUser(username, password, phone)) {
        QMessageBox::information(this, "成功", "注册成功");
    } else {
        QMessageBox::warning(this, "失败", "注册失败，用户名可能已存在");
    }
}

void MainWindow::on_btn_login_clicked()
{
    QString username = ui->lineEdit_username->text();
    QString password = ui->lineEdit_password->text();

    if (DatabaseManager::instance().loginUser(username, password, m_currentUser)) {
        ui->lbl_user_status->setText("状态: 已登录 - " + m_currentUser.username);
        QMessageBox::information(this, "成功", "登录成功");
    } else {
        QMessageBox::warning(this, "失败", "用户名或密码错误");
    }
}

void MainWindow::on_btn_query_clicked()
{
    QString origin = ui->lineEdit_origin->text();
    QString dest = ui->lineEdit_dest->text();
    
    QList<Flight> flights = DatabaseManager::instance().queryFlights(origin, dest, QDate());

    ui->table_flights->setRowCount(0);
    for (const Flight& f : flights) {
        int row = ui->table_flights->rowCount();
        ui->table_flights->insertRow(row);
        ui->table_flights->setItem(row, 0, new QTableWidgetItem(QString::number(f.id)));
        ui->table_flights->setItem(row, 1, new QTableWidgetItem(f.flightNumber));
        ui->table_flights->setItem(row, 2, new QTableWidgetItem(f.origin));
        ui->table_flights->setItem(row, 3, new QTableWidgetItem(f.destination));
        ui->table_flights->setItem(row, 4, new QTableWidgetItem(QString::number(f.price)));
        ui->table_flights->setItem(row, 5, new QTableWidgetItem(QString::number(f.availableSeats)));
    }
}

void MainWindow::on_btn_add_test_flight_clicked()
{
    Flight f;
    f.flightNumber = "CA1234";
    f.origin = "Beijing";
    f.destination = "Shanghai";
    f.departureTime = QDateTime::currentDateTime().addDays(1);
    f.arrivalTime = f.departureTime.addSecs(3600 * 2);
    f.price = 1200.0;
    f.totalSeats = 100;
    f.availableSeats = 100;

    if (DatabaseManager::instance().addFlight(f)) {
        QMessageBox::information(this, "成功", "测试航班添加成功");
        on_btn_query_clicked(); // 刷新列表
    } else {
        QMessageBox::warning(this, "失败", "添加失败");
    }
}

void MainWindow::on_btn_book_clicked()
{
    if (m_currentUser.id == -1) {
        QMessageBox::warning(this, "警告", "请先登录");
        return;
    }

    int flightId = ui->spinBox_flightId->value();
    if (DatabaseManager::instance().createOrder(m_currentUser.id, flightId)) {
        QMessageBox::information(this, "成功", "预订成功");
        on_btn_query_clicked(); // 刷新航班列表（更新余票）
    } else {
        QMessageBox::warning(this, "失败", "预订失败（可能是余票不足或航班ID无效）");
    }
}

void MainWindow::on_btn_refresh_orders_clicked()
{
    if (m_currentUser.id == -1) {
        QMessageBox::warning(this, "警告", "请先登录");
        return;
    }

    ui->list_orders->clear();
    QList<Order> orders = DatabaseManager::instance().getUserOrders(m_currentUser.id);
    for (const Order& o : orders) {
        QString itemText = QString("订单ID: %1 | 航班ID: %2 | 时间: %3 | 状态: %4")
                           .arg(o.id).arg(o.flightId)
                           .arg(o.orderTime.toString("yyyy-MM-dd HH:mm"))
                           .arg(o.status);
        ui->list_orders->addItem(itemText);
    }
}
