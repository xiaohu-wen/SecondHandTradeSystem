#ifndef MAININTERFACE_H
#define MAININTERFACE_H

#include <QMainWindow>
#include <QWidget>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QComboBox>
#include <QLineEdit>
#include <QPushButton>
#include <QTableView>
#include <QStandardItemModel>
#include <QDialog>
#include <QModelIndex> // 补充：表格点击信号参数依赖
#include "DbWorkerThread.h"

// 引入自定义模型头文件（替换前置声明，解决编译依赖）
#include "goodsmodel.h"

// 引入辅助窗口头文件（替换前置声明，确保正常调用）
class PublishGoods; // 若未创建头文件，保留前置声明；已创建则改为 #include "publishgoods.h"
class MyCenterWindow; // 同上，已创建则改为 #include "mycenterwindow.h"

class MainInterface : public QMainWindow
{
    Q_OBJECT // 必须保留，支持信号槽机制（刷新按钮、购买按钮等依赖）

public:
    /**
     * @brief 构造函数
     * @param userId 当前登录用户ID
     * @param parent 父窗口指针
     */
    explicit MainInterface(int userId, QWidget *parent = nullptr);

    /**
     * @brief 析构函数
     */
    ~MainInterface() override;

private slots:
    // 原有槽函数：分类下拉框切换
    void on_categoryCbo_currentTextChanged(const QString &category);

    // 原有槽函数：搜索框回车触发搜索
    void on_searchEdit_returnPressed();

    // 【新增】刷新按钮槽函数：重新加载物品列表
    void on_refreshBtn_clicked();

    // 原有槽函数：发布物品按钮点击
    void on_publishBtn_clicked();

    // 原有槽函数：个人中心按钮点击
    void on_myBtn_clicked();

    // 原有槽函数：物品表格选中事件
    void on_goodsTable_clicked(const QModelIndex &index);

    // 【新增】购买商品槽函数
    void on_buyBtn_clicked();

private:
    // 核心成员：当前登录用户ID
    int m_userId;

    // 筛选条件：当前选中的分类
    QString m_currentCategory;

    // 界面控件：中心窗口（QMainWindow必须设置centralWidget）
    QWidget *m_centralWidget;

    // 顶部栏布局：存放分类、搜索、按钮等
    QHBoxLayout *m_topBarLayout;

    // 筛选控件：分类下拉框
    QComboBox *m_categoryCbo;

    // 搜索控件：搜索输入框
    QLineEdit *m_searchEdit;

    // 搜索按钮
    QPushButton *m_searchBtn;

    // 功能按钮：发布物品
    QPushButton *m_publishBtn;

    // 功能按钮：个人中心
    QPushButton *m_myBtn;

    // 【新增】功能按钮：刷新物品列表
    QPushButton *m_refreshBtn;

    // 物品展示：表格视图
    QTableView *m_goodsTable;

    // 物品数据：数据模型（自定义GoodsModel，贴合你的代码结构）
    GoodsModel *m_goodsModel;

    // 【新增】购买功能相关成员
    QPushButton *m_buyBtn;    // 购买按钮
    int m_currentGoodsId;     // 当前选中物品ID（默认-1表示未选中）

    // 私有方法：界面初始化
    void initUI();

    // 私有方法：布局初始化
    void initLayout();

    // 私有方法：加载物品列表（刷新功能依赖此方法）
    void loadGoodsList();
};

#endif // MAININTERFACE_H
