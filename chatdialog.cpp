#include "ChatDialog.h"
#include "dbhelper.h"
#include <QListWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QListWidgetItem>
#include <QMessageBox>
#include <QDateTime>
#include <QFont>
#include <QColor>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QSizePolicy>
#include <QStringList>
#include <QThread> // 新增：打印线程ID，辅助排查数据库连接问题

ChatDialog::ChatDialog(int senderId, int receiverId, int goodsId, const QString& goodsName, QWidget *parent)
    : QDialog(parent)
    , m_senderId(senderId)
    , m_receiverId(receiverId)
    , m_goodsId(goodsId)
    , m_goodsName(goodsName)
    , m_msgListWidget(nullptr)
    , m_inputEdit(nullptr)
    , m_sendBtn(nullptr)
{
    // 防止内存泄漏，关闭窗口时自动释放
    this->setAttribute(Qt::WA_DeleteOnClose);
    // 初始化界面和布局
    initUI();
    initLayout();
    // 【新增：初始化时校验核心参数，提前提示无效问题】
    validateCoreParams();
    // 打开窗口时自动加载历史聊天记录（数据库持久化）
    loadChatHistory();
}

ChatDialog::~ChatDialog()
{
    // 【修改：空指针判断，避免双重释放/野指针访问】
    // 已设置WA_DeleteOnClose，手动释放前先判断指针是否有效
    if (m_msgListWidget) {
        delete m_msgListWidget;
        m_msgListWidget = nullptr;
    }
    if (m_inputEdit) {
        delete m_inputEdit;
        m_inputEdit = nullptr;
    }
    if (m_sendBtn) {
        delete m_sendBtn;
        m_sendBtn = nullptr;
    }
}

void ChatDialog::initUI()
{
    // 窗口基础设置
    this->setWindowTitle(QString("聊天 - %1").arg(m_goodsName));
    this->setFixedSize(450, 550);
    this->setFont(QFont("微软雅黑", 10));

    // 1. 消息显示列表：展示历史消息和新消息
    m_msgListWidget = new QListWidget(this);
    if (m_msgListWidget) {
        m_msgListWidget->setStyleSheet("QListWidget { border: 1px solid #E0E0E0; border-radius: 6px; padding: 8px; background-color: #FAFAFA; }");
        m_msgListWidget->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        m_msgListWidget->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    }

    // 2. 消息输入框：输入待发送的消息（最大长度限制，避免超长消息）
    m_inputEdit = new QLineEdit(this);
    if (m_inputEdit) {
        m_inputEdit->setPlaceholderText("请输入消息...");
        m_inputEdit->setFixedHeight(38);
        m_inputEdit->setMaxLength(500); // 限制最大500字，符合常规聊天场景
        m_inputEdit->setStyleSheet(R"(
            QLineEdit {
                border: 1px solid #BDC3C7;
                border-radius: 6px;
                padding-left: 12px;
                background-color: #F8F9FA;
                font-size: 10px;
            }
            QLineEdit:focus {
                border-color: #2196F3;
                background-color: white;
                outline: none;
                box-shadow: 0 0 3px rgba(33, 150, 243, 0.2);
            }
        )");
    }

    // 3. 发送按钮：提交输入的消息
    m_sendBtn = new QPushButton("发送", this);
    if (m_sendBtn) {
        m_sendBtn->setFixedSize(85, 38);
        m_sendBtn->setStyleSheet(R"(
            QPushButton {
                background-color: #2196F3;
                color: white;
                border: none;
                border-radius: 6px;
                font-size: 10px;
                font-weight: 500;
            }
            QPushButton:hover {
                background-color: #1976D2;
            }
            QPushButton:pressed {
                background-color: #1565C0;
            }
            QPushButton:disabled {
                background-color: #90CAF9;
                color: #EFEFEF;
            }
        )");
    }

    // 绑定信号槽：实现消息发送逻辑（【新增：空指针判断，避免崩溃】）
    if (m_sendBtn && m_inputEdit) {
        connect(m_sendBtn, &QPushButton::clicked, this, &ChatDialog::on_sendBtn_clicked);
        // 绑定回车事件：输入框回车也可发送消息（空内容时不触发）
        connect(m_inputEdit, &QLineEdit::returnPressed, this, [=]() {
            if (m_inputEdit && !m_inputEdit->text().trimmed().isEmpty()) {
                on_sendBtn_clicked();
            }
        });
    }
}

void ChatDialog::initLayout()
{
    // 主布局：垂直布局，管理整个窗口的控件排列
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(12);
    mainLayout->setContentsMargins(18, 18, 18, 18);

    // 添加消息列表到主布局（空指针判断，避免崩溃）
    if (m_msgListWidget) {
        mainLayout->addWidget(m_msgListWidget);
    }

    // 输入栏布局：水平布局，排列输入框和发送按钮
    QHBoxLayout *inputLayout = new QHBoxLayout();
    if (m_inputEdit) {
        inputLayout->addWidget(m_inputEdit);
    }
    inputLayout->addSpacing(12);
    if (m_sendBtn) {
        inputLayout->addWidget(m_sendBtn);
    }

    // 添加输入栏布局到主布局
    mainLayout->addLayout(inputLayout);

    // 设置窗口的主布局
    this->setLayout(mainLayout);
}

/**
 * @brief 重构：支持传入历史消息时间，区分实时消息和历史消息
 * @param content 消息内容
 * @param isSelf 是否为当前用户发送
 * @param sendTime 消息发送时间（历史消息传数据库存储时间，实时消息留空自动取当前时间）
 */
void ChatDialog::addMsgToWidget(const QString& content, bool isSelf, const QString& sendTime)
{
    // 多层空指针判断，提升健壮性
    if (!m_msgListWidget || content.isEmpty()) {
        return;
    }

    // 创建消息列表项，用于显示单条消息
    QListWidgetItem *item = new QListWidgetItem();
    QString msgTime;
    QString msgText;

    // 区分实时消息和历史消息，获取对应的发送时间（增强时间解析容错，避免崩溃）
    if (sendTime.isEmpty()) {
        // 实时消息：取当前时间（仅显示时分，更简洁）
        msgTime = QDateTime::currentDateTime().toString("HH:mm");
    } else {
        // 历史消息：取数据库存储的时间，提取时分显示（格式：yyyy-MM-dd HH:mm:ss → 提取HH:mm）
        QStringList timeParts = sendTime.split(" ");
        if (timeParts.size() >= 2) {
            QStringList hmsParts = timeParts[1].split(":");
            msgTime = (hmsParts.size() >= 2) ? QString("%1:%2").arg(hmsParts[0]).arg(hmsParts[1]) : "未知时间";
        } else {
            msgTime = "未知时间";
        }
    }

    // 格式化消息内容：[时间] 内容（【优化：增强特殊字符转义，避免数据库/界面异常】）
    QString safeContent = content;
    // 转义数据库敏感字符+界面错乱字符
    safeContent = safeContent.replace("'", "''") // 单引号转义，避免SQL语法错误
                      .replace("\"", "\\\"") // 双引号转义
                      .replace("\n", " ") // 去除换行，避免列表显示错乱
                      .replace("\t", " "); // 去除制表符，避免格式混乱
    msgText = QString("[%1] %2").arg(msgTime).arg(safeContent);

    // 区分发送方和接收方，美化显示效果
    if (isSelf) {
        // 自己发送的消息：右对齐，深蓝色字体
        item->setTextAlignment(Qt::AlignRight);
        item->setForeground(QColor(25, 118, 210)); // 深蓝色（与按钮风格统一）
        item->setFont(QFont("微软雅黑", 10, QFont::Normal));
    } else {
        // 对方发送的消息：左对齐，深灰色字体
        item->setTextAlignment(Qt::AlignLeft);
        item->setForeground(QColor(80, 80, 80)); // 深灰色（更柔和，不刺眼）
        item->setFont(QFont("微软雅黑", 10, QFont::Normal));
    }

    // 设置消息内容并添加到列表
    item->setText(msgText);
    m_msgListWidget->addItem(item);

    // 自动滚动到底部：始终显示最新的消息
    m_msgListWidget->scrollToBottom();
}

void ChatDialog::loadChatHistory()
{
    // 空指针判断，避免崩溃
    if (!m_msgListWidget) {
        qWarning() << "加载历史消息失败：消息列表控件未初始化";
        return;
    }

    // 清空现有消息列表（避免重复加载）
    m_msgListWidget->clear();

    // 【强化：核心参数校验，无效参数直接返回并提示】
    if (m_senderId <= 0 || m_receiverId <= 0 || m_goodsId <= 0) {
        qWarning() << "加载历史消息失败：无效核心参数 → senderId=" << m_senderId << " receiverId=" << m_receiverId << " goodsId=" << m_goodsId;
        QListWidgetItem *emptyItem = new QListWidgetItem("参数异常，无法加载历史消息～");
        emptyItem->setTextAlignment(Qt::AlignCenter);
        emptyItem->setForeground(QColor(150, 150, 150));
        m_msgListWidget->addItem(emptyItem);
        return;
    }

    // 打印调试信息，确认参数传递正确
    qDebug() << "=== 开始加载历史消息 ===";
    qDebug() << "当前线程ID：" << QThread::currentThreadId();
    qDebug() << "核心参数：senderId=" << m_senderId << " receiverId=" << m_receiverId << " goodsId=" << m_goodsId;

    // 从数据库获取历史聊天记录（调用DBHelper的持久化接口）
    QList<QMap<QString, QString>> msgList = DBHelper::getInstance()->getChatHistory(
        m_senderId, m_receiverId, m_goodsId
        );

    // 无历史消息时，添加提示信息
    if (msgList.isEmpty()) {
        QListWidgetItem *emptyItem = new QListWidgetItem("暂无历史聊天记录，开始你的第一条对话吧～");
        emptyItem->setTextAlignment(Qt::AlignCenter);
        emptyItem->setForeground(QColor(150, 150, 150));
        m_msgListWidget->addItem(emptyItem);
        return;
    }

    // 遍历历史消息，添加到显示列表（增强字段容错，避免空值崩溃）
    qDebug() << "查询到历史消息共" << msgList.size() << "条，开始加载到界面...";
    for (const auto& msg : msgList) {
        // 提取数据库中的消息数据，使用value()容错，避免字段不存在导致异常
        int senderId = msg.value("sender_id", "0").toInt();
        QString content = msg.value("content", "空消息");
        QString sendTime = msg.value("send_time", "");

        // 过滤无效消息（空内容/无效发送者）
        if (content.isEmpty() || content == "空消息" || senderId <= 0) {
            qDebug() << "过滤无效历史消息：senderId=" << senderId << " content=" << content;
            continue;
        }

        // 判断消息是否为当前用户发送
        bool isSelf = (senderId == m_senderId);

        // 调用重构后的方法，传入历史消息时间，保证显示准确
        addMsgToWidget(content, isSelf, sendTime);
    }

    qDebug() << "历史消息加载完成！";
}

/**
 * @brief 【新增】辅助函数：校验核心参数有效性，提前提示异常
 */
void ChatDialog::validateCoreParams()
{
    QString errorMsg;
    if (m_senderId <= 0) {
        errorMsg += "发送者ID无效；\n";
    }
    if (m_receiverId <= 0) {
        errorMsg += "接收者ID无效；\n";
    }
    if (m_goodsId <= 0) {
        errorMsg += "关联物品ID无效；\n";
    }
    if (!errorMsg.isEmpty()) {
        QMessageBox::warning(this, "参数提示", "当前聊天窗口参数异常：\n" + errorMsg + "可能影响消息发送/接收功能！");
        qWarning() << "聊天窗口核心参数异常：" << errorMsg;
    }
}

void ChatDialog::on_sendBtn_clicked()
{
    // 空指针判断，避免崩溃
    if (!m_sendBtn || !m_inputEdit) {
        qCritical() << "消息发送失败：发送按钮/输入框控件未初始化";
        return;
    }

    // 1. 禁用发送按钮，避免重复提交
    m_sendBtn->setEnabled(false);

    // 2. 获取并清理输入框内容
    QString content = m_inputEdit->text().trimmed();
    if (content.isEmpty()) {
        // 空消息提示，避免无效提交
        QMessageBox::warning(this, "提示", "消息内容不能为空！");
        m_sendBtn->setEnabled(true); // 重新启用按钮
        return;
    }

    // 3. 【强化：发送前核心参数二次校验，无效直接返回】
    if (m_senderId <= 0) {
        QMessageBox::critical(this, "发送失败", "发送者ID无效，无法发送消息！");
        m_sendBtn->setEnabled(true);
        return;
    }
    if (m_receiverId <= 0) {
        QMessageBox::critical(this, "发送失败", "接收者ID无效，无法发送消息！");
        m_sendBtn->setEnabled(true);
        return;
    }
    if (m_goodsId <= 0) {
        QMessageBox::critical(this, "发送失败", "关联物品ID无效，无法发送消息！");
        m_sendBtn->setEnabled(true);
        return;
    }

    // 4. 准备消息数据：获取当前时间，格式化为数据库存储格式（yyyy-MM-dd HH:mm:ss）
    QString sendTime = QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss");

    // 5. 打印详细调试信息，确认参数是否正确（方便定位问题）
    qDebug() << "=== 开始发送消息 ===";
    qDebug() << "当前线程ID：" << QThread::currentThreadId();
    qDebug() << "核心参数：senderId=" << m_senderId << " receiverId=" << m_receiverId << " goodsId=" << m_goodsId;
    qDebug() << "消息内容：" << content;
    qDebug() << "发送时间：" << sendTime;

    // 6. 插入消息到数据库（调用DBHelper的持久化接口）
    bool success = DBHelper::getInstance()->insertChatMsg(
        m_senderId,       // 发送者ID（买家/商家）
        m_receiverId,     // 接收者ID（商家/买家）
        m_goodsId,        // 关联物品ID（核心：确保物品ID正确，商家才能按物品查询）
        content,          // 消息内容
        sendTime          // 发送时间
        );

    // 7. 处理发送结果
    if (success) {
        // 发送成功：显示消息到列表（实时消息，无需传入时间），清空输入框
        addMsgToWidget(content, true);
        m_inputEdit->clear();
        qDebug() << "消息发送成功！已存入数据库";
    } else {
        // 发送失败：给出详细错误提示，打印完整错误日志
        QMessageBox::critical(this, "发送失败", "消息发送失败！请检查：\n1. 对方用户是否存在\n2. 关联物品是否有效\n3. 数据库连接是否正常");
        qCritical() << "=== 消息发送失败详情 ===";
        qCritical() << "核心参数：senderId=" << m_senderId << " receiverId=" << m_receiverId << " goodsId=" << m_goodsId;
        qCritical() << "可能原因：ID不存在/数据库表结构异常/SQL语法错误";
    }

    // 8. 重新启用发送按钮
    m_sendBtn->setEnabled(true);
}
