#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "DatabaseManager.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void on_btn_register_clicked();
    void on_btn_login_clicked();
    void on_btn_query_clicked();
    void on_btn_add_test_flight_clicked();
    void on_btn_book_clicked();
    void on_btn_refresh_orders_clicked();

private:
    Ui::MainWindow *ui;
    User m_currentUser; // 存储当前登录用户
};
#endif // MAINWINDOW_H
