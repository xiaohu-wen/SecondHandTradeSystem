#include "maininterface.h"
#include "dbhelper.h"
#include "goodsmodel.h"
#include "publishgoods.h"
#include "mycenterwindow.h"
#include "GoodsDetailDialog.h"
#include "DbWorkerThread.h" // 新增：引入工作线程头文件，支持多线程调用
#include <QMessageBox>
#include <QStatusBar>
#include <QAbstractItemView>
#include <QHeaderView>
#include <QFont>
#include <QSpacerItem>
#include <QSizePolicy>

MainInterface::MainInterface(int userId, QWidget *parent)
    : QMainWindow(parent)
    , m_userId(userId)
    , m_currentCategory("")
    , m_currentGoodsId(-1)
    , m_buyBtn(nullptr)
    , m_refreshBtn(nullptr)
    , m_goodsModel(nullptr)
    , m_centralWidget(nullptr)
    , m_topBarLayout(nullptr)
    , m_categoryCbo(nullptr)
    , m_searchEdit(nullptr)
    , m_searchBtn(nullptr)
    , m_publishBtn(nullptr)
    , m_myBtn(nullptr)
    , m_goodsTable(nullptr)
{
    // 基础窗口设置
    this->setWindowTitle("校园二手物品交易系统 - 主界面");
    this->setFixedSize(1100, 700);
    this->setFont(QFont("微软雅黑", 10));

    // 初始化物品模型（Model层，对接后续View层）
    m_goodsModel = new GoodsModel(this);

    // 初始化界面+布局
    initUI();
    initLayout();

    // 加载物品列表（多线程异步加载，不阻塞UI）
    loadGoodsList();

    // 状态栏显示用户信息（修复：类型匹配DBHelper::getUserInfo的返回值）
    QMap<QString, QString> userInfo = DBHelper::getInstance()->getUserInfo(m_userId);
    QString userName = "未知用户";
    if (!userInfo.isEmpty()) {
        userName = userInfo.contains("nickname") && !userInfo["nickname"].isEmpty()
        ? userInfo["nickname"]
        : userInfo.contains("studentId") ? userInfo["studentId"] : "未知用户";
    }
    this->statusBar()->showMessage(QString("当前用户：%1 | 数据库状态：已连接").arg(userName));
}

MainInterface::~MainInterface()
{
    delete m_goodsModel;
    m_goodsModel = nullptr;
}

void MainInterface::initUI()
{
    // 1. 中心容器（MainWindow必须设置centralWidget）
    m_centralWidget = new QWidget(this);
    this->setCentralWidget(m_centralWidget);

    // 2. 顶部筛选栏控件
    m_categoryCbo = new QComboBox(this);
    m_categoryCbo->addItems({"所有分类", "数码产品", "书籍教材", "生活用品", "运动器材"});
    m_categoryCbo->setFixedSize(180, 35);
    m_categoryCbo->setStyleSheet(R"(
        QComboBox {
            border: 1px solid #BDC3C7;
            border-radius: 4px;
            padding-left: 15px;
            background-color: #F8F9FA;
        }
        QComboBox::drop-down {
            border: none;
        }
        QComboBox:focus {
            border-color: #4CAF50;
            background-color: white;
            outline: none;
        }
    )");

    m_searchEdit = new QLineEdit(this);
    m_searchEdit->setPlaceholderText("搜索物品标题...");
    m_searchEdit->setFixedSize(380, 35);
    m_searchEdit->setStyleSheet(R"(
        QLineEdit {
            border: 1px solid #BDC3C7;
            border-radius: 4px;
            padding-left: 15px;
            background-color: #F8F9FA;
        }
        QLineEdit:focus {
            border-color: #4CAF50;
            background-color: white;
            outline: none;
        }
    )");

    // 原有：搜索按钮
    m_searchBtn = new QPushButton("搜索", this);
    m_searchBtn->setFixedSize(80, 35);
    m_searchBtn->setStyleSheet(R"(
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

    m_publishBtn = new QPushButton("发布物品", this);
    m_publishBtn->setFixedSize(120, 35);
    m_publishBtn->setStyleSheet(R"(
        QPushButton {
            background-color: #4CAF50;
            color: white;
            border: none;
            border-radius: 4px;
        }
        QPushButton:hover {
            background-color: #45a049;
        }
    )");

    // 【新增】购买按钮
    m_buyBtn = new QPushButton("购买选中物品", this);
    m_buyBtn->setFixedSize(120, 35);
    m_buyBtn->setStyleSheet(m_publishBtn->styleSheet());
    m_buyBtn->setEnabled(false);

    m_myBtn = new QPushButton("我的", this);
    m_myBtn->setFixedSize(110, 35);
    m_myBtn->setStyleSheet(R"(
        QPushButton {
            background-color: #F5F5F5;
            color: #333;
            border: 1px solid #CCC;
            border-radius: 4px;
        }
        QPushButton:hover {
            background-color: #E0E0E0;
        }
    )");

    // 3. 物品列表表格
    m_goodsTable = new QTableView(this);
    m_goodsTable->setModel(m_goodsModel);
    m_goodsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_goodsTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_goodsTable->hideColumn(Column_GoodsId);
    m_goodsTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_goodsTable->verticalHeader()->setDefaultSectionSize(40);
    m_goodsTable->setStyleSheet(R"(
        QTableView {
            border: 1px solid #BDC3C7;
            border-radius: 4px;
            background-color: white;
            gridline-color: #F0F0F0;
        }
        QTableView::header {
            background-color: #F8F9FA;
        }
        QTableView::horizontalHeader::section {
            border: none;
            padding: 10px;
            color: #333;
            font-weight: bold;
        }
        QTableView::verticalHeader::section {
            border: none;
        }
        QTableView::item:selected {
            background-color: #E8F5E9;
            color: #2E7D32;
        }
    )");

    // 4. 刷新按钮（状态栏）
    m_refreshBtn = new QPushButton("刷新", this);
    m_refreshBtn->setFixedSize(60, 25);
    m_refreshBtn->setStyleSheet(R"(
        QPushButton {
            background-color: #2196F3;
            color: white;
            border: none;
            border-radius: 3px;
            font-size: 9px;
        }
        QPushButton:hover {
            background-color: #1976D2;
        }
    )");
    this->statusBar()->addWidget(m_refreshBtn);

    // 绑定信号槽
    connect(m_categoryCbo, &QComboBox::currentTextChanged, this, &MainInterface::on_categoryCbo_currentTextChanged);
    connect(m_searchEdit, &QLineEdit::returnPressed, this, &MainInterface::on_searchEdit_returnPressed);
    connect(m_searchBtn, &QPushButton::clicked, this, &MainInterface::on_searchEdit_returnPressed);
    connect(m_refreshBtn, &QPushButton::clicked, this, &MainInterface::on_refreshBtn_clicked);
    connect(m_publishBtn, &QPushButton::clicked, this, &MainInterface::on_publishBtn_clicked);
    connect(m_myBtn, &QPushButton::clicked, this, &MainInterface::on_myBtn_clicked);
    connect(m_goodsTable, &QTableView::clicked, this, &MainInterface::on_goodsTable_clicked);
    connect(m_buyBtn, &QPushButton::clicked, this, &MainInterface::on_buyBtn_clicked);
}

void MainInterface::initLayout()
{
    // 1. 顶部筛选栏布局
    m_topBarLayout = new QHBoxLayout();
    m_topBarLayout->setSpacing(25);
    m_topBarLayout->setContentsMargins(10, 10, 10, 10);
    m_topBarLayout->addWidget(m_categoryCbo);
    m_topBarLayout->addWidget(m_searchEdit);
    m_topBarLayout->addWidget(m_searchBtn);
    m_topBarLayout->addWidget(m_publishBtn);
    m_topBarLayout->addWidget(m_buyBtn);
    m_topBarLayout->addSpacerItem(new QSpacerItem(40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum));
    m_topBarLayout->addWidget(m_myBtn);

    // 2. 主布局（垂直布局）
    QVBoxLayout *centralLayout = new QVBoxLayout(m_centralWidget);
    centralLayout->setSpacing(20);
    centralLayout->setContentsMargins(25, 25, 25, 15);
    centralLayout->addLayout(m_topBarLayout);
    centralLayout->addWidget(m_goodsTable);
}

// 【核心修改1：多线程加载物品列表，替换原有同步逻辑】
void MainInterface::loadGoodsList()
{
    this->statusBar()->showMessage("正在加载物品列表...");
    m_buyBtn->setEnabled(false);

    DbWorkerThread *loadThread = new DbWorkerThread(m_currentCategory, this);

    // 新增：打印线程是否创建成功，分类参数是否正确
    qDebug() << "创建加载线程，当前分类：" << m_currentCategory;

    connect(loadThread, &DbWorkerThread::goodsListLoaded, this, [=](const QList<QMap<QString, QVariant>> &goodsList) {
        // 新增：打印返回的商品数量
        qDebug() << "子线程返回商品数量：" << goodsList.size();

        m_goodsModel->loadGoodsData(goodsList);
        m_currentGoodsId = -1;
        m_buyBtn->setEnabled(false);

        if (!DBHelper::getInstance() && goodsList.isEmpty()) {
            QMessageBox::critical(this, "错误", "数据库连接失败，无法加载物品列表！");
            this->statusBar()->showMessage("加载失败：数据库连接异常");
        } else {
            this->statusBar()->showMessage(QString("物品列表加载完成，共%1件").arg(goodsList.size()));
        }
    });

    connect(loadThread, &DbWorkerThread::finished, loadThread, &QObject::deleteLater);
    loadThread->start();
}

void MainInterface::on_categoryCbo_currentTextChanged(const QString &category)
{
    m_currentCategory = (category == "所有分类") ? "" : category;
    loadGoodsList();
    m_searchEdit->clear();
}

// 【核心修改2：多线程搜索物品，替换原有同步逻辑】
void MainInterface::on_searchEdit_returnPressed()
{
    QString keyword = m_searchEdit->text().trimmed();

    // 1. 主线程：UI提示（正在搜索），禁用购买按钮，提升用户体验
    this->statusBar()->showMessage("正在搜索物品...");
    m_buyBtn->setEnabled(false);

    // 2. 新建搜索工作线程，传递分类+关键词参数（父对象设为this，简化内存管理）
    DbWorkerThread *searchThread = new DbWorkerThread(m_currentCategory, keyword, this);

    // 3. 绑定信号槽：子线程完成搜索后，主线程接收数据并更新Model/UI（跨线程安全）
    connect(searchThread, &DbWorkerThread::goodsSearched, this, [=](const QList<QMap<QString, QVariant>> &goodsList) {
        // 【仅主线程执行】更新Model，刷新表格数据
        m_goodsModel->loadGoodsData(goodsList);

        // 【仅主线程执行】原有UI提示逻辑，保持功能不变
        if (!DBHelper::getInstance()) {
            QMessageBox::critical(this, "错误", "数据库连接失败，无法执行搜索！");
            this->statusBar()->showMessage("搜索失败：数据库连接异常");
        } else if (goodsList.isEmpty()) {
            QMessageBox::information(this, "搜索结果", "未找到相关物品，请更换关键词或分类重试！");
            this->statusBar()->showMessage("搜索完成：无匹配物品");
        } else {
            QString tip = QString("找到%1件相关物品").arg(goodsList.size());
            this->statusBar()->showMessage(tip, 2000);
        }

        // 恢复UI状态，重置选中物品ID
        m_currentGoodsId = -1;
        m_buyBtn->setEnabled(false);
    });

    // 4. 绑定信号槽：线程执行完毕后自动销毁，避免内存泄漏（关键）
    connect(searchThread, &DbWorkerThread::finished, searchThread, &QObject::deleteLater);

    // 5. 启动搜索线程：异步执行搜索操作，不阻塞主线程
    searchThread->start();
}

void MainInterface::on_refreshBtn_clicked()
{
    loadGoodsList();

    // 修复：类型匹配DBHelper::getUserInfo的返回值
    QMap<QString, QString> userInfo = DBHelper::getInstance()->getUserInfo(m_userId);
    QString userName = "未知用户";
    if (!userInfo.isEmpty()) {
        userName = userInfo.contains("nickname") ? userInfo["nickname"] : "未知用户";
    }
    this->statusBar()->showMessage(QString("当前用户：%1 | 数据库状态：已连接 | 物品列表已刷新").arg(userName), 2000);
}

void MainInterface::on_publishBtn_clicked()
{
    PublishGoods dlg(m_userId, this);
    if (dlg.exec() == QDialog::Accepted) {
        loadGoodsList();
        QMessageBox::information(this, "成功", "物品发布成功！");
    }
}

void MainInterface::on_myBtn_clicked()
{
    // 【修改1：个人中心窗口 - 支持非模态，可同时打开（或限制唯一）】
    // 方案：限制只打开一个个人中心（避免重复，更友好）
    foreach (QObject *obj, this->children()) { // 改为QObject*，匹配children()的返回类型
        MyCenterWindow *existMyCenter = qobject_cast<MyCenterWindow*>(obj);
        if (existMyCenter) {
            // 已存在，将窗口前置显示
            existMyCenter->raise();
            existMyCenter->activateWindow();
            return;
        }
    }

    // 不存在则创建新窗口（非模态，自动销毁内存）
    MyCenterWindow *myCenter = new MyCenterWindow(m_userId, this);
    if (myCenter) {
        // 核心：窗口关闭时自动销毁，避免内存泄漏
        myCenter->setAttribute(Qt::WA_DeleteOnClose);
        // 改为非模态窗口（不阻塞主界面）
        myCenter->setModal(false);
        myCenter->setWindowTitle("我的中心");
        // 非模态显示（替换原有的show()，保持逻辑一致）
        myCenter->show();

        // 保留：个人中心关闭后刷新物品列表（数据同步）
        connect(myCenter, &MyCenterWindow::destroyed, this, &MainInterface::loadGoodsList);

        // 可选：窗口偏移，避免与主界面重叠
        myCenter->move(this->x() + 100, this->y() + 100);
    }
}

void MainInterface::on_goodsTable_clicked(const QModelIndex &index)
{
    if (!index.isValid()) {
        m_currentGoodsId = -1;
        m_buyBtn->setEnabled(false);
        return;
    }

    m_currentGoodsId = m_goodsModel->getGoodsId(index.row());
    qDebug() << "当前选中物品ID：" << m_currentGoodsId;

    if (m_currentGoodsId == -1) {
        m_buyBtn->setEnabled(false);
        QMessageBox::warning(this, "提示", "选中的物品无效，请刷新列表后重试！");
        return;
    }

    // 【修改2：物品详情窗口 - 非模态，支持同时打开多个】
    GoodsDetailDialog *detailDlg = new GoodsDetailDialog(m_userId, m_currentGoodsId, this);
    if (detailDlg) {
        // 核心1：窗口关闭时自动销毁，避免内存泄漏（多窗口必备）
        detailDlg->setAttribute(Qt::WA_DeleteOnClose);
        // 核心2：设置为非模态窗口（不阻塞主界面，可同时打开多个）
        detailDlg->setModal(false);
        // 优化：设置独特窗口标题，方便区分多个详情窗口
        detailDlg->setWindowTitle(QString("物品详情 - ID：%1").arg(m_currentGoodsId));
        // 核心3：非模态显示（替换原有的exec()，exec()是模态阻塞）
        detailDlg->show();

        // 可选：窗口偏移，避免多个详情窗口重叠（提升用户体验）
        static int windowOffset = 0;
        detailDlg->move(this->x() + 50 + windowOffset, this->y() + 50 + windowOffset);
        windowOffset = (windowOffset + 30) % 100; // 偏移量循环，避免偏移过大

        // 移除原有的exec()和loadGoodsList()：非模态窗口不阻塞，无需等待窗口关闭再刷新
        // 如需在详情窗口修改数据后刷新，可在GoodsDetailDialog中添加信号，此处绑定
    }

    if (!DBHelper::getInstance()) {
        m_buyBtn->setEnabled(false);
        return;
    }
    QString goodsStatus = DBHelper::getInstance()->getGoodsStatus(m_currentGoodsId);
    int goodsPublisherId = DBHelper::getInstance()->getGoodsPublisher(m_currentGoodsId);
    bool isAvailable = (goodsStatus == "待售") && (m_userId != goodsPublisherId) && (goodsPublisherId != -1);
    m_buyBtn->setEnabled(isAvailable);

    if (!isAvailable) {
        QString tip;
        // 关键修改：调整判断顺序，优先校验「是否是自己发布的商品」
        if (m_userId == goodsPublisherId) {
            tip = "无法购买自己发布的物品！";
        }
        else {
            tip = "该物品无法购买，请刷新列表后重试！";
        }
        QMessageBox::warning(this, "提示", tip);
    }
}

void MainInterface::on_buyBtn_clicked()
{
    if (m_currentGoodsId == -1) {
        QMessageBox::warning(this, "提示", "请先选中要购买的物品！");
        return;
    }

    if (!DBHelper::getInstance()) {
        QMessageBox::critical(this, "错误", "数据库连接失败，无法执行购买操作！");
        return;
    }

    QString goodsStatus = DBHelper::getInstance()->getGoodsStatus(m_currentGoodsId);
    int goodsPublisherId = DBHelper::getInstance()->getGoodsPublisher(m_currentGoodsId);
    bool isAvailable = (goodsStatus == "待售") && (m_userId != goodsPublisherId) && (goodsPublisherId != -1);
    if (!isAvailable) {
        QMessageBox::warning(this, "提示", "该物品已无法购买，请刷新列表后重试！");
        loadGoodsList();
        return;
    }

    // 修复：改用DBHelper::getGoodsDetail获取物品名称
    QMap<QString, QString> goodsDetail = DBHelper::getInstance()->getGoodsDetail(m_currentGoodsId);
    QString goodsName = goodsDetail.contains("goodsName") ? goodsDetail["goodsName"] : "";
    QString confirmText = goodsName.isEmpty()
                              ? QString("是否确认购买该物品（ID：%1）？").arg(m_currentGoodsId)
                              : QString("是否确认购买「%1」（ID：%2）？").arg(goodsName).arg(m_currentGoodsId);
    int ret = QMessageBox::question(this, "确认购买", confirmText,
                                    QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (ret != QMessageBox::Yes) return;

    bool buySuccess = DBHelper::getInstance()->buyGoods(m_currentGoodsId, m_userId);
    if (buySuccess) {
        QMessageBox::information(this, "成功", "购买成功！已生成订单，请在“我的中心”查看。");
        loadGoodsList();
        m_buyBtn->setEnabled(false);
    } else {
        QMessageBox::critical(this, "错误", "购买失败！可能是物品已被他人购买或数据库异常。");
    }
}
