#include "MyCenterWindow.h"
#include "dbhelper.h"
#include "GoodsEditDialog.h"
#include "ChatDialog.h"
#include <QHeaderView>
#include <QFont>
#include <QSpacerItem>
#include <QSizePolicy>
#include <QMessageBox>
#include <QStandardItem>
#include <QList>
#include <QAbstractItemView>
#include <QColor>
#include <QHBoxLayout>
#include <QPushButton>
#include <QDebug>
#include <QSqlDatabase>
#include <QSqlQuery> // 新增：用于消息表查询

MyCenterWindow::MyCenterWindow(int userId, QWidget *parent)
    : QDialog(parent)
    , m_userId(userId)
    , m_publishModel(nullptr)
    , m_buyModel(nullptr)
    , m_publishTable(nullptr)
    , m_buyTable(nullptr)
    , m_editBtn(nullptr)
    , m_downBtn(nullptr)
    , m_viewMsgBtn(nullptr)
    , m_currentSelectGoodsId(-1)
    , m_currentSelectGoodsName("")
{
    initUI();
    loadPublishData();
    loadBuyData();
}

MyCenterWindow::~MyCenterWindow()
{
    delete m_publishModel;
    delete m_buyModel;
    delete m_publishTable;
    delete m_buyTable;
    delete m_editBtn;
    delete m_downBtn;
    delete m_viewMsgBtn;
}

void MyCenterWindow::initUI()
{
    this->setWindowTitle("个人中心");
    this->setFixedSize(900, 600);
    this->setFont(QFont("微软雅黑", 10));
    this->setStyleSheet("background-color: #F8F9FA;");

    // 1. 发布物品区域：标题+按钮（水平布局）
    QLabel *publishTitle = new QLabel("我发布的物品", this);
    publishTitle->setStyleSheet("font-size: 14px; font-weight: bold; color: #333333;");

    // 编辑、下架按钮
    m_editBtn = new QPushButton("编辑选中物品", this);
    m_editBtn->setFixedSize(120, 35);
    m_editBtn->setStyleSheet(R"(
        QPushButton {
            background-color: #4CAF50;
            color: white;
            border: none;
            border-radius: 4px;
        }
        QPushButton:hover {
            background-color: #45a049;
        }
        QPushButton:disabled {
            background-color: #BDC3C7;
            color: #7F8C8D;
        }
    )");
    m_editBtn->setEnabled(false); // 初始禁用

    m_downBtn = new QPushButton("下架选中物品", this);
    m_downBtn->setFixedSize(120, 35);
    m_downBtn->setStyleSheet(R"(
        QPushButton {
            background-color: #E74C3C;
            color: white;
            border: none;
            border-radius: 4px;
        }
        QPushButton:hover {
            background-color: #C0392B;
        }
        QPushButton:disabled {
            background-color: #BDC3C7;
            color: #7F8C8D;
        }
    )");
    m_downBtn->setEnabled(false); // 初始禁用

    // 查看物品消息按钮
    m_viewMsgBtn = new QPushButton("查看物品消息", this);
    m_viewMsgBtn->setFixedSize(120, 35);
    m_viewMsgBtn->setStyleSheet(R"(
        QPushButton {
            background-color: #2196F3;
            color: white;
            border: none;
            border-radius: 4px;
        }
        QPushButton:hover {
            background-color: #1976D2;
        }
        QPushButton:disabled {
            background-color: #BDC3C7;
            color: #7F8C8D;
        }
    )");
    m_viewMsgBtn->setEnabled(false); // 初始禁用

    // 发布区域顶部布局（标题+三个按钮：编辑+下架+查看消息）
    QHBoxLayout *publishTopLayout = new QHBoxLayout();
    publishTopLayout->addWidget(publishTitle);
    publishTopLayout->addSpacerItem(new QSpacerItem(40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum));
    publishTopLayout->addWidget(m_editBtn);
    publishTopLayout->addSpacing(15);
    publishTopLayout->addWidget(m_downBtn);
    publishTopLayout->addSpacing(15);
    publishTopLayout->addWidget(m_viewMsgBtn);

    // 2. 发布物品表格
    m_publishModel = new QStandardItemModel(this);
    m_publishModel->setHorizontalHeaderLabels({"物品ID", "物品名称", "分类", "发布时间", "状态"});
    m_publishTable = new QTableView(this);
    m_publishTable->setModel(m_publishModel);
    m_publishTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_publishTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_publishTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_publishTable->verticalHeader()->setDefaultSectionSize(40);
    // 优化表格样式
    m_publishTable->setStyleSheet(R"(
        QTableView {
            border: 1px solid #E0E0E0;
            border-radius: 4px;
            background-color: white;
        }
        QHeaderView::section {
            background-color: #F0F0F0;
            border: none;
            padding: 5px;
            font-weight: bold;
        }
    )");

    // 3. 购买物品区域
    QLabel *buyTitle = new QLabel("我购买的物品", this);
    buyTitle->setStyleSheet(publishTitle->styleSheet());

    m_buyModel = new QStandardItemModel(this);
    m_buyModel->setHorizontalHeaderLabels({"物品名称", "购买时间", "订单状态"});
    m_buyTable = new QTableView(this);
    m_buyTable->setModel(m_buyModel);
    m_buyTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_buyTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_buyTable->verticalHeader()->setDefaultSectionSize(40);
    // 优化购买表格样式
    m_buyTable->setStyleSheet(m_publishTable->styleSheet());

    // 4. 主布局
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(20);
    mainLayout->setContentsMargins(25, 25, 25, 25);
    mainLayout->addLayout(publishTopLayout);
    mainLayout->addWidget(m_publishTable);
    mainLayout->addWidget(buyTitle);
    mainLayout->addWidget(m_buyTable);

    // 绑定信号槽
    connect(m_publishTable, &QTableView::clicked, this, &MyCenterWindow::on_publishTable_clicked);
    connect(m_editBtn, &QPushButton::clicked, this, &MyCenterWindow::on_editBtn_clicked);
    connect(m_downBtn, &QPushButton::clicked, this, &MyCenterWindow::on_downBtn_clicked);
    connect(m_viewMsgBtn, &QPushButton::clicked, this, &MyCenterWindow::on_viewMsgBtn_clicked);
}

void MyCenterWindow::loadPublishData()
{
    if (!m_publishModel) return;
    m_publishModel->clear();
    m_publishModel->setHorizontalHeaderLabels({"物品ID", "物品名称", "分类", "发布时间", "状态"});

    // 【修改1：修复发布时间字段取值（DBHelper返回publish_time，不是create_time），解决时间显示未知】
    auto goodsList = DBHelper::getInstance()->loadUserGoods(m_userId);
    if (goodsList.isEmpty()) {
        // 空数据友好提示
        QList<QStandardItem*> emptyItems;
        QStandardItem* emptyTip = new QStandardItem("暂无发布物品");
        emptyTip->setSelectable(false);
        emptyTip->setTextAlignment(Qt::AlignCenter);
        emptyTip->setForeground(QColor("#999999"));
        emptyItems << emptyTip << new QStandardItem("") << new QStandardItem("") << new QStandardItem("") << new QStandardItem("");
        m_publishModel->appendRow(emptyItems);
        return;
    }

    for (const auto &goods : goodsList) {
        QList<QStandardItem*> items;
        // 第0列：物品ID（容错空值）
        QString goodsId = goods.value("goods_id", "未知ID");
        items.append(new QStandardItem(goodsId));
        // 第1列：物品名称（容错空值）
        QString goodsName = goods.value("goods_name", "未知物品");
        items.append(new QStandardItem(goodsName));
        // 第2列：分类（容错空值）
        items.append(new QStandardItem(goods.value("category", "未分类")));
        // 第3列：发布时间（【关键修复】取值publish_time，匹配DBHelper返回结果）
        QString publishTime = goods.value("publish_time", "未知时间");
        items.append(new QStandardItem(publishTime));
        // 第4列：状态（容错空值）
        items.append(new QStandardItem(goods.value("status", "未知状态")));

        // 优化：设置表格项不可选，仅整行选中，居中显示
        for (auto item : items) {
            item->setSelectable(false);
            item->setTextAlignment(Qt::AlignCenter);
        }

        m_publishModel->appendRow(items);
    }
}

void MyCenterWindow::loadBuyData()
{
    if (!m_buyModel) {
        qDebug() << "购买物品模型未初始化，无法加载数据";
        return;
    }

    auto orderList = DBHelper::getInstance()->loadUserOrders(m_userId);
    m_buyModel->clear();
    m_buyModel->setHorizontalHeaderLabels({"物品名称", "购买时间", "订单状态"});

    // 空数据友好提示
    if (orderList.isEmpty()) {
        QList<QStandardItem*> emptyItems;
        QStandardItem* emptyTip = new QStandardItem("暂无购买记录");
        emptyTip->setSelectable(false);
        emptyTip->setTextAlignment(Qt::AlignCenter);
        emptyTip->setForeground(QColor("#999999"));
        emptyItems << emptyTip << new QStandardItem("") << new QStandardItem("");
        m_buyModel->appendRow(emptyItems);
        return;
    }

    for (const auto &order : orderList) {
        QList<QStandardItem*> items;
        // 字段名容错，避免空值导致显示异常
        items.append(new QStandardItem(order.value("goods_name", "未知物品")));
        items.append(new QStandardItem(order.value("buy_time", "未知时间")));
        items.append(new QStandardItem("已完成"));

        // 优化：表格项居中显示
        for (auto item : items) {
            item->setSelectable(false);
            item->setTextAlignment(Qt::AlignCenter);
        }

        m_buyModel->appendRow(items);
    }
}

void MyCenterWindow::on_publishTable_clicked(const QModelIndex &index)
{
    qDebug() << "=== 进入表格点击事件 ===";

    if (!index.isValid() || !m_publishModel) {
        m_currentSelectGoodsId = -1;
        m_currentSelectGoodsName = "";
        m_editBtn->setEnabled(false);
        m_downBtn->setEnabled(false);
        m_viewMsgBtn->setEnabled(false);
        qDebug() << "点击无效：索引无效或模型为空";
        return;
    }

    // 1. 获取选中行的物品ID（第0列，增加ID转换容错）
    QStandardItem* goodsIdItem = m_publishModel->item(index.row(), 0);
    if (!goodsIdItem || goodsIdItem->text() == "未知ID" || goodsIdItem->text().isEmpty()) {
        m_currentSelectGoodsId = -1;
        m_currentSelectGoodsName = "";
        m_editBtn->setEnabled(false);
        m_downBtn->setEnabled(false);
        m_viewMsgBtn->setEnabled(false);
        qDebug() << "物品ID无效或为空";
        return;
    }
    QString goodsIdStr = goodsIdItem->text().trimmed();
    bool isInt = false;
    m_currentSelectGoodsId = goodsIdStr.toInt(&isInt);
    if (!isInt) { // 非数字ID容错
        m_currentSelectGoodsId = -1;
        m_editBtn->setEnabled(false);
        m_downBtn->setEnabled(false);
        m_viewMsgBtn->setEnabled(false);
        qDebug() << "物品ID转换失败，非有效数字";
        return;
    }

    // 2. 获取选中行的物品名称（第1列，容错空值）
    QStandardItem* goodsNameItem = m_publishModel->item(index.row(), 1);
    if (goodsNameItem && !goodsNameItem->text().isEmpty() && goodsNameItem->text() != "未知物品") {
        m_currentSelectGoodsName = goodsNameItem->text().trimmed();
    } else {
        m_currentSelectGoodsName = "未知物品";
    }

    // 3. 获取选中行的物品状态（第4列，容错空值）
    QStandardItem* statusItem = m_publishModel->item(index.row(), 4);
    if (!statusItem || statusItem->text().isEmpty() || statusItem->text() == "未知状态") {
        m_currentSelectGoodsId = -1;
        m_currentSelectGoodsName = "";
        m_editBtn->setEnabled(false);
        m_downBtn->setEnabled(false);
        m_viewMsgBtn->setEnabled(false);
        qDebug() << "状态列无效或为空";
        return;
    }
    QString goodsStatus = statusItem->text().trimmed();
    qDebug() << "选中的物品ID：" << m_currentSelectGoodsId << " 物品名称：" << m_currentSelectGoodsName << " 状态：" << goodsStatus;

    // 4. 仅对“待售”物品启用所有按钮
    bool isEditable = (goodsStatus == "待售");
    m_editBtn->setEnabled(isEditable);
    m_downBtn->setEnabled(isEditable);
    m_viewMsgBtn->setEnabled(isEditable);
    qDebug() << "按钮启用状态：" << (isEditable ? "启用" : "禁用");
}

void MyCenterWindow::on_editBtn_clicked()
{
    if (m_currentSelectGoodsId == -1) {
        QMessageBox::warning(this, "提示", "请先选中要编辑的待售物品！");
        return;
    }

    // 1. 从数据库获取物品完整详情
    auto goodsDetail = DBHelper::getInstance()->getGoodsDetail(m_currentSelectGoodsId);
    if (goodsDetail.isEmpty()) {
        QMessageBox::critical(this, "错误", "获取物品详情失败，无法编辑！");
        return;
    }

    // 2. 弹出编辑对话框，加载原有数据
    GoodsEditDialog dlg(m_currentSelectGoodsId, goodsDetail, this);
    if (dlg.exec() == QDialog::Accepted) {
        // 3. 编辑成功，刷新发布物品列表
        QMessageBox::information(this, "成功", "物品信息修改成功！");
        refreshPublishList();
    }
}

void MyCenterWindow::on_downBtn_clicked()
{
    if (m_currentSelectGoodsId == -1) {
        QMessageBox::warning(this, "提示", "请先选中要下架的待售物品！");
        return;
    }

    // 1. 二次确认下架
    int ret = QMessageBox::question(this, "确认下架",
                                    QString("是否确认下架物品（ID：%1，名称：%2）？\n下架后物品将不再展示在主界面，不可恢复！")
                                        .arg(m_currentSelectGoodsId).arg(m_currentSelectGoodsName),
                                    QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (ret != QMessageBox::Yes) {
        return;
    }

    // 2. 调用数据库执行下架操作
    bool downSuccess = DBHelper::getInstance()->downGoods(m_currentSelectGoodsId, m_userId);
    if (downSuccess) {
        QMessageBox::information(this, "成功", "物品下架成功！");
        // 3. 刷新列表，重置选中状态
        refreshPublishList();
        m_currentSelectGoodsId = -1;
        m_currentSelectGoodsName = "";
        m_editBtn->setEnabled(false);
        m_downBtn->setEnabled(false);
        m_viewMsgBtn->setEnabled(false);
    } else {
        QMessageBox::critical(this, "错误", "物品下架失败，请稍后重试！");
    }
}

// 【新增：辅助函数——从Messages表查询该物品所有咨询买家（支持未下单买家，核心！）】
QList<int> MyCenterWindow::queryAllConsultBuyersFromMessages(int goodsId, int sellerId)
{
    QList<int> buyerIdList;
    if (goodsId <= 0 || sellerId <= 0) {
        qDebug() << "查询咨询买家失败：物品ID或商家ID无效";
        return buyerIdList;
    }

    // 获取线程安全数据库连接
    QSqlDatabase db = DBHelper::getInstance()->getThreadSafeDatabase();
    if (!db.isOpen()) {
        qCritical() << "查询咨询买家失败：数据库连接未打开";
        return buyerIdList;
    }

    QSqlQuery query(db);
    // 核心SQL：查询该物品下，所有给商家发过消息的买家（去重）
    query.prepare(R"(
        SELECT DISTINCT sender_id
        FROM Messages
        WHERE goods_id = ?
        AND receiver_id = ?
        ORDER BY send_time DESC
    )");
    query.addBindValue(goodsId);
    query.addBindValue(sellerId);

    if (!query.exec()) {
        qCritical() << "查询咨询买家SQL执行失败：" << query.lastError().text();
        return buyerIdList;
    }

    // 提取所有买家ID
    while (query.next()) {
        int buyerId = query.value("sender_id").toInt();
        if (buyerId > 0 && buyerId != sellerId) { // 排除自身（避免异常数据）
            buyerIdList.append(buyerId);
        }
    }

    qDebug() << "物品ID=" << goodsId << "，查询到" << buyerIdList.size() << "个咨询买家";
    return buyerIdList;
}

// 【修改2：重构on_viewMsgBtn_clicked——支持未下单买家，不再依赖订单表】
void MyCenterWindow::on_viewMsgBtn_clicked()
{
    if (m_currentSelectGoodsId == -1 || m_currentSelectGoodsName.isEmpty()) {
        QMessageBox::warning(this, "提示", "请先选中要查看消息的待售物品！");
        return;
    }

    // 步骤1：查询该物品所有咨询买家（从Messages表，支持未下单）
    QList<int> consultBuyerIds = queryAllConsultBuyersFromMessages(m_currentSelectGoodsId, m_userId);

    // 步骤2：无咨询买家，给出友好提示
    if (consultBuyerIds.isEmpty()) {
        QMessageBox::information(this, "提示", QString("物品《%1》暂无买家咨询消息！").arg(m_currentSelectGoodsName));
        return;
    }

    // 步骤3：处理多个买家咨询（简化：打开第一个买家，可扩展为下拉选择）
    int targetBuyerId = consultBuyerIds.first();
    qDebug() << "准备打开聊天窗口：商家ID=" << m_userId << "，买家ID=" << targetBuyerId << "，物品ID=" << m_currentSelectGoodsId;

    // 步骤4：创建聊天窗口（确保ID传递正确，关闭时自动释放内存）
    ChatDialog *chatDlg = new ChatDialog(
        m_userId,                // 发送者：当前商家（回复消息时，sender为商家）
        targetBuyerId,           // 接收者：咨询买家（消息发送给买家）
        m_currentSelectGoodsId,  // 关联物品ID（确保消息按物品归类）
        m_currentSelectGoodsName,
        this
        );
    chatDlg->setAttribute(Qt::WA_DeleteOnClose); // 修复潜在内存泄漏
    chatDlg->show();
}

void MyCenterWindow::refreshPublishList()
{
    loadPublishData(); // 复用加载逻辑，清空并重新加载数据
}
