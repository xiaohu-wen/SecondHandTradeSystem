#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QSpacerItem>
#include <QList> // 新增：引入列表，用于管理多个独立主界面窗口
#include "maininterface.h"

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private slots:
    void on_loginBtn_clicked(); // 登录按钮槽函数

private:
    // 【修改1：移除单个主界面指针，不再需要单个保存】
    // MainInterface *m_mainInterface;

    // 【新增1：添加多窗口管理列表，保存所有已打开的独立主界面窗口】
    QList<MainInterface*> m_mainWndList;

    // 界面控件（纯代码声明，保持原有不变）
    QWidget *m_centralWidget;  // 中心容器
    QLabel *m_titleLabel;      // 标题标签
    QLabel *m_studentIdLabel;  // 学号标签
    QLineEdit *m_studentIdEdit;// 学号输入框
    QLabel *m_passwordLabel;   // 密码标签
    QLineEdit *m_passwordEdit; // 密码输入框（隐藏明文）
    QPushButton *m_loginBtn;   // 登录按钮
    QWidget *m_loginCard;

    // 界面初始化函数（保持原有不变）
    void initUI();
    void initLayout();
};

#endif // MAINWINDOW_H
