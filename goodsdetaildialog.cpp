#include "goodsdetaildialog.h"
#include "dbhelper.h"       // 引入数据库辅助类，获取物品详情
#include "chatdialog.h"     // 引入聊天对话框，打开对话功能
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QSpacerItem>
#include <QSizePolicy>
#include <QFont>
#include <QString>
#include <QFrame>
#include <QMessageBox>      // 新增：用于弹出容错提示
#include <QDebug>           // 新增：用于打印调试日志

GoodsDetailDialog::GoodsDetailDialog(int currentUserId, int goodsId, QWidget *parent)
    : QDialog(parent)
    , m_currentUserId(currentUserId)
    , m_goodsId(goodsId)
    , m_sellerId(-1)        // 新增：默认初始化，避免野值
    , m_goodsName("")       // 新增：默认初始化，避免空指针
    , m_contactBtn(nullptr)
    , m_goodsNameLab(nullptr)
    , m_goodsCategoryLab(nullptr)
    , m_goodsPriceLab(nullptr)
    , m_goodsDescLab(nullptr)
{
    // 1. 【新增：前置参数校验，无效直接关闭窗口】
    if (m_currentUserId <= 0 || m_goodsId <= 0) {
        QMessageBox::critical(this, "初始化失败", "无效的用户ID或物品ID，无法打开物品详情！");
        qCritical() << "物品详情窗口初始化失败：currentUserId=" << m_currentUserId << " goodsId=" << m_goodsId;
        this->close();
        return;
    }

    // 2. 从数据库获取物品详情，初始化卖家ID、物品名称、分类、描述等
    auto goodsDetail = DBHelper::getInstance()->getGoodsDetail(m_goodsId);

    // 【新增：物品详情获取容错，失败直接关闭窗口】
    if (goodsDetail.isEmpty()) {
        QMessageBox::critical(this, "数据获取失败", "无法从数据库获取该物品详情，请稍后重试！");
        qCritical() << "获取物品详情失败：goodsId=" << m_goodsId;
        this->close();
        return;
    }

    // 【新增：字段取值容错，避免key不存在导致空值异常】
    m_sellerId = goodsDetail.value("sellerId", "-1").toInt();
    m_goodsName = goodsDetail.value("goodsName", "未知物品");
    QString goodsCategory = goodsDetail.value("category", "未分类");
    QString goodsPrice = goodsDetail.value("price", "0.00");
    QString goodsDesc = goodsDetail.value("description", "暂无详细描述");

    // 【新增：卖家ID有效性校验，无效禁用联系卖家按钮】
    if (m_sellerId <= 0) {
        QMessageBox::warning(this, "提示", "该物品的卖家信息无效，无法联系卖家！");
        qWarning() << "卖家ID无效：goodsId=" << m_goodsId << " sellerId=" << m_sellerId;
    }

    // 3. 初始化界面控件和布局
    initUI();
    initLayout();

    // 4. 填充物品详情到标签
    m_goodsNameLab->setText(QString("物品名称：%1").arg(m_goodsName));
    m_goodsCategoryLab->setText(QString("物品分类：%1").arg(goodsCategory));
    m_goodsPriceLab->setText(QString("物品价格：¥%1").arg(goodsPrice));
    m_goodsDescLab->setText(QString("物品描述：%1").arg(goodsDesc));

    // 5. 绑定「联系卖家」按钮点击事件，打开聊天窗口
    connect(m_contactBtn, &QPushButton::clicked, this, [=]() {
        // 【新增：点击时二次校验核心参数，无效直接返回】
        if (m_currentUserId <= 0) {
            QMessageBox::warning(this, "联系失败", "当前登录用户ID无效，无法联系卖家！");
            qWarning() << "联系卖家失败：currentUserId=" << m_currentUserId;
            return;
        }
        if (m_sellerId <= 0) {
            QMessageBox::warning(this, "联系失败", "该物品的卖家信息无效，无法联系！");
            qWarning() << "联系卖家失败：sellerId=" << m_sellerId;
            return;
        }
        if (m_goodsId <= 0) {
            QMessageBox::warning(this, "联系失败", "当前物品ID无效，无法联系卖家！");
            qWarning() << "联系卖家失败：goodsId=" << m_goodsId;
            return;
        }

        // 【新增：打印调试日志，确认参数传递正确】
        qDebug() << "=== 准备打开聊天窗口 ===";
        qDebug() << "当前买家ID（发送者）：" << m_currentUserId;
        qDebug() << "卖家ID（接收者）：" << m_sellerId;
        qDebug() << "关联物品ID：" << m_goodsId;
        qDebug() << "关联物品名称：" << m_goodsName;

        // 创建聊天窗口，传入4个核心参数，打开对话功能
        ChatDialog *chatDlg = new ChatDialog(
            m_currentUserId,  // 当前登录用户（买家，消息发送者）
            m_sellerId,       // 物品卖家（消息接收者）
            m_goodsId,        // 关联物品ID（聊天记录唯一标识）
            m_goodsName,      // 物品名称（聊天窗口标题）
            this
            );

        // 【核心修改：添加WA_DeleteOnClose，解决聊天窗口内存泄漏】
        chatDlg->setAttribute(Qt::WA_DeleteOnClose);

        // 非模态显示，可同时操作详情页和聊天窗口
        chatDlg->show();
    });
}

GoodsDetailDialog::~GoodsDetailDialog()
{
    // 手动释放动态创建的控件内存，规范内存管理（Qt父子对象机制也可自动释放）
    // 【新增：空指针判断，避免双重释放/野指针访问】
    if (m_contactBtn) {
        delete m_contactBtn;
        m_contactBtn = nullptr;
    }
    if (m_goodsNameLab) {
        delete m_goodsNameLab;
        m_goodsNameLab = nullptr;
    }
    if (m_goodsCategoryLab) {
        delete m_goodsCategoryLab;
        m_goodsCategoryLab = nullptr;
    }
    if (m_goodsPriceLab) {
        delete m_goodsPriceLab;
        m_goodsPriceLab = nullptr;
    }
    if (m_goodsDescLab) {
        delete m_goodsDescLab;
        m_goodsDescLab = nullptr;
    }
}

void GoodsDetailDialog::initUI()
{
    // 窗口基础属性设置（放大窗口，容纳更多信息，避免拥挤）
    this->setWindowTitle("物品详情 - " + m_goodsName);
    this->setFixedSize(500, 400);
    this->setFont(QFont("微软雅黑", 10));

    // 1. 创建物品信息展示标签
    m_goodsNameLab = new QLabel(this);
    m_goodsNameLab->setStyleSheet("QLabel { font-weight: bold; color: #212121; font-size: 11px; }");

    m_goodsCategoryLab = new QLabel(this);
    m_goodsCategoryLab->setStyleSheet("QLabel { color: #424242; font-size: 11px; }");

    m_goodsPriceLab = new QLabel(this);
    m_goodsPriceLab->setStyleSheet("QLabel { color: #E53935; font-weight: bold; font-size: 11px; }");

    m_goodsDescLab = new QLabel(this);
    m_goodsDescLab->setStyleSheet("QLabel { color: #616161; font-size: 10px; }");
    m_goodsDescLab->setWordWrap(true);
    m_goodsDescLab->setFixedWidth(440);
    m_goodsDescLab->setMinimumHeight(80);

    // 2. 创建「联系卖家」按钮
    m_contactBtn = new QPushButton("联系卖家", this);
    m_contactBtn->setFixedSize(140, 40);
    m_contactBtn->setStyleSheet(R"(
        QPushButton {
            background-color: #FF7043;
            color: white;
            border: none;
            border-radius: 6px;
            font-size: 11px;
            font-weight: bold;
        }
        QPushButton:hover {
            background-color: #F4511E;
        }
        QPushButton:pressed {
            background-color: #D84315;
        }
        QPushButton:disabled {
            background-color: #BDC3C7;
            color: #7F8C8D;
        }
    )");

    // 【新增：卖家ID无效时，禁用联系卖家按钮】
    if (m_sellerId <= 0) {
        m_contactBtn->setEnabled(false);
    }
}

void GoodsDetailDialog::initLayout()
{
    // 主布局：垂直布局，管理整个对话框的控件排列
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(18);
    mainLayout->setContentsMargins(30, 30, 30, 30);

    // 1. 添加物品基础信息标签（名称、分类、价格）
    mainLayout->addWidget(m_goodsNameLab);
    mainLayout->addWidget(m_goodsCategoryLab);
    mainLayout->addWidget(m_goodsPriceLab);

    // 2. 新增：添加水平分隔线，区分基础信息与描述，优化视觉层次
    QFrame *separatorLine = new QFrame(this);
    separatorLine->setFrameShape(QFrame::HLine);
    separatorLine->setFrameShadow(QFrame::Sunken);
    separatorLine->setStyleSheet("QFrame { color: #EEEEEE; margin: 5px 0; }");
    mainLayout->addWidget(separatorLine);

    // 3. 添加物品描述标签
    mainLayout->addWidget(m_goodsDescLab);

    // 4. 新增：添加弹性空间，将按钮推至底部，避免布局空荡
    mainLayout->addSpacerItem(new QSpacerItem(0, 0, QSizePolicy::Minimum, QSizePolicy::Expanding));

    // 5. 底部布局：水平居中放置「联系卖家」按钮
    QHBoxLayout *bottomLayout = new QHBoxLayout();
    bottomLayout->addSpacerItem(new QSpacerItem(0, 0, QSizePolicy::Expanding, QSizePolicy::Minimum));
    bottomLayout->addWidget(m_contactBtn);
    bottomLayout->addSpacerItem(new QSpacerItem(0, 0, QSizePolicy::Expanding, QSizePolicy::Minimum));

    // 6. 将底部布局添加到主布局
    mainLayout->addLayout(bottomLayout);

    // 7. 设置对话框的主布局，完成界面构建
    this->setLayout(mainLayout);
}
