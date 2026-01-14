#ifndef MYCENTERWINDOW_H
#define MYCENTERWINDOW_H

#include <QDialog>
#include <QStandardItemModel>
#include <QTableView>
#include <QWidget>
#include <QLabel>
#include <QVBoxLayout>
#include <QFont>
#include <QList> // 新增：用于存储咨询买家ID列表

// 前置声明（减少头文件依赖，提升编译效率）
class DBHelper;
class QPushButton;
class QModelIndex; // 表格点击事件参数所需前置声明
class ChatDialog;  // 聊天窗口所需前置声明

class MyCenterWindow : public QDialog
{
    Q_OBJECT
public:
    /**
     * @brief 构造函数：初始化个人中心窗口
     * @param userId 当前登录用户ID（卖家/买家ID）
     * @param parent 父窗口指针
     */
    explicit MyCenterWindow(int userId, QWidget *parent = nullptr);

    /**
     * @brief 析构函数：释放动态创建的控件和模型内存
     */
    ~MyCenterWindow() override;

private slots:
    // 【原有】编辑、下架物品槽函数
    void on_editBtn_clicked();
    void on_downBtn_clicked();
    // 【原有】表格选中事件（控制按钮启用/禁用，获取选中物品信息）
    void on_publishTable_clicked(const QModelIndex &index);
    // 【新增】查看物品消息槽函数（打开聊天窗口，加载历史消息）
    void on_viewMsgBtn_clicked();

private:
    // 核心数据成员（补充默认初始化，避免野值/空指针）
    int m_userId = 0;                          // 当前登录用户ID
    int m_currentSelectGoodsId = -1;           // 当前选中物品ID（用于编辑/下架/查看消息，默认-1表示未选中）
    QString m_currentSelectGoodsName = "";     // 当前选中物品名称（用于聊天窗口标题、操作提示，默认空字符串）

    // 界面模型与控件成员（默认初始化为nullptr，避免野指针）
    QStandardItemModel *m_publishModel = nullptr;    // 我发布的物品数据模型
    QStandardItemModel *m_buyModel = nullptr;        // 我购买的物品数据模型
    QTableView *m_publishTable = nullptr;            // 我发布的物品表格视图
    QTableView *m_buyTable = nullptr;                // 我购买的物品表格视图
    QPushButton *m_editBtn = nullptr;                // 编辑物品按钮
    QPushButton *m_downBtn = nullptr;                // 下架物品按钮
    QPushButton *m_viewMsgBtn = nullptr;             // 查看物品消息按钮（打开聊天窗口）

    // 私有辅助方法
    void initUI();                         // 初始化界面控件和布局
    void loadPublishData();                // 加载“我发布的物品”数据
    void loadBuyData();                    // 加载“我购买的物品”数据
    void refreshPublishList();             // 刷新“我发布的物品”列表（编辑/下架后调用）

    /**
     * @brief 【新增】辅助函数：从Messages表查询该物品所有咨询买家（支持未下单买家）
     * @param goodsId 物品ID
     * @param sellerId 商家ID（当前登录用户ID）
     * @return QList<int> 咨询买家ID列表（无咨询时返回空列表）
     */
    QList<int> queryAllConsultBuyersFromMessages(int goodsId, int sellerId);
};

#endif // MYCENTERWINDOW_H
