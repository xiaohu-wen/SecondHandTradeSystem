#ifndef CHATDIALOG_H
#define CHATDIALOG_H

#include <QDialog>
#include <QMap>
#include <QString>

// 前向声明，减少头文件依赖，提升编译效率
class QListWidget;
class QLineEdit;
class QPushButton;

class ChatDialog : public QDialog
{
    Q_OBJECT // 必须保留，支持Qt信号槽机制，缺失会导致信号槽绑定失败

public:
    /**
     * @brief 构造函数：初始化聊天窗口
     * @param senderId 当前发送者ID（登录用户ID）
     * @param receiverId 接收者ID（卖家/买家ID）
     * @param goodsId 关联物品ID（聊天会话唯一标识）
     * @param goodsName 关联物品名称（用于窗口标题）
     * @param parent 父窗口指针，用于窗口层级管理
     */
    explicit ChatDialog(int senderId, int receiverId, int goodsId, const QString& goodsName, QWidget *parent = nullptr);

    /**
     * @brief 析构函数：释放动态创建的控件内存，规范内存管理
     */
    ~ChatDialog() override;

private slots:
    /**
     * @brief 发送按钮点击槽函数：提交消息到数据库并显示到窗口
     */
    void on_sendBtn_clicked();

private:
    // 核心数据成员
    int m_senderId;       // 当前登录用户（消息发送者）ID
    int m_receiverId;     // 消息接收者（卖家/买家）ID
    int m_goodsId;        // 关联物品ID（聊天会话唯一标识，用于查询历史消息）
    QString m_goodsName;  // 关联物品名称（窗口标题显示，提升用户辨识度）

    // 界面控件成员
    QListWidget *m_msgListWidget; // 消息显示列表（展示历史消息和实时消息）
    QLineEdit *m_inputEdit;       // 消息输入框（用于输入待发送的消息内容）
    QPushButton *m_sendBtn;       // 发送按钮（提交输入框的消息，触发发送逻辑）

    /**
     * @brief 初始化界面控件：创建控件、设置样式、绑定基础属性
     */
    void initUI();

    /**
     * @brief 初始化布局：排列控件，构建窗口的界面结构，保证布局美观规整
     */
    void initLayout();

    /**
     * @brief 加载历史聊天记录：从数据库查询对应会话的历史消息，并显示到窗口
     * （私有方法，仅在窗口初始化时主动调用，非槽函数）
     */
    void loadChatHistory();

    /**
     * @brief 添加消息到显示列表：区分发送/接收方，美化显示效果，支持历史消息时间显示
     * @param content 消息内容
     * @param isSelf 是否为当前用户发送的消息（true：自己发送，右对齐；false：对方发送，左对齐）
     * @param sendTime 消息发送时间（可选参数：历史消息传数据库存储时间，实时消息留空自动取当前时间）
     */
    void addMsgToWidget(const QString& content, bool isSelf, const QString& sendTime = "");

    /**
     * @brief 校验核心参数有效性：提前排查无效ID，避免无效数据库请求，给出友好提示
     * （私有方法，窗口初始化和消息发送前调用，非槽函数）
     */
    void validateCoreParams();
};

#endif // CHATDIALOG_H
