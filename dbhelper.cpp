#include "dbhelper.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>
#include <QDateTime>
#include <QString>
#include <QSqlRecord>
#include <QMutex>
#include <QThreadStorage> // 引入线程局部存储，优化连接管理

// 静态成员初始化：单例实例+全局互斥锁（仅用于单例创建）
DBHelper* DBHelper::m_instance = nullptr;
QMutex DBHelper::m_mutex;
// 线程局部存储（每个线程独立管理连接，减少锁竞争）
static QThreadStorage<QSqlDatabase> s_threadLocalDb;

DBHelper::DBHelper()
{
    // 统一数据库路径（所有线程共享同一SQLite文件）
    m_dbPath = "second_hand_trade.db";
    // 配置SQLite多线程模式，支持多线程读写
    qputenv("QSQLITE_THREADSAFE", "1");
}

DBHelper::~DBHelper()
{
    // 析构：仅清理主线程默认连接，子线程连接由QThreadStorage自动回收
    if (QSqlDatabase::contains("default_connection")) {
        QSqlDatabase mainDb = QSqlDatabase::database("default_connection");
        if (mainDb.isOpen()) mainDb.close();
        QSqlDatabase::removeDatabase("default_connection");
        qDebug() << "主线程默认数据库连接已清理";
    }
}

DBHelper* DBHelper::getInstance()
{
    // 线程安全单例：双重检查锁定（仅单例创建时加锁）
    if (m_instance == nullptr) {
        QMutexLocker locker(&m_mutex);
        if (m_instance == nullptr) {
            m_instance = new DBHelper();
            // 单例初始化时创建表结构+插入测试数据（仅执行1次）
            m_instance->initDatabaseStructure();
        }
    }
    return m_instance;
}

// 表结构初始化（创建所有表+插入测试用户+测试物品）
void DBHelper::initDatabaseStructure()
{
    QSqlDatabase tempDb;
    const QString tempConnName = "temp_init_connection_" + QString::number(QDateTime::currentMSecsSinceEpoch());

    // 创建唯一临时连接（避免同名冲突）
    if (QSqlDatabase::contains(tempConnName)) {
        tempDb = QSqlDatabase::database(tempConnName);
    } else {
        tempDb = QSqlDatabase::addDatabase("QSQLITE", tempConnName);
        tempDb.setDatabaseName(m_dbPath);
        // 开启SQLite外键约束+多线程模式
        tempDb.setConnectOptions("QSQLITE_THREADSAFE=1;PRAGMA foreign_keys=ON;");
    }

    if (!tempDb.open()) {
        qCritical() << "表结构初始化失败：临时连接打开失败，原因：" << tempDb.lastError().text();
        QSqlDatabase::removeDatabase(tempConnName);
        return;
    }

    QSqlQuery query(tempDb);
    bool initSuccess = true;
    const QStringList createSqls = {
        // 1. 版本表（用于表结构迭代）
        "CREATE TABLE IF NOT EXISTS DbVersion ("
        "version INTEGER PRIMARY KEY, "
        "update_time TEXT NOT NULL);",
        // 2. 物品表
        "CREATE TABLE IF NOT EXISTS Goods ("
        "goods_id INTEGER PRIMARY KEY AUTOINCREMENT, "
        "goods_name TEXT NOT NULL, "
        "category TEXT, "
        "price TEXT, "
        "description TEXT, "
        "seller_id INTEGER NOT NULL, "
        "publish_time TEXT NOT NULL, "
        "status TEXT DEFAULT '待售');",
        // 3. 订单表（外键关联Goods和User）
        "CREATE TABLE IF NOT EXISTS Orders ("
        "order_id INTEGER PRIMARY KEY AUTOINCREMENT, "
        "goods_id INTEGER NOT NULL, "
        "buyer_id INTEGER NOT NULL, "
        "buy_time TEXT NOT NULL, "
        "FOREIGN KEY (goods_id) REFERENCES Goods(goods_id) ON DELETE CASCADE, "
        "FOREIGN KEY (buyer_id) REFERENCES User(user_id) ON DELETE CASCADE);",
        // 4. 用户表
        "CREATE TABLE IF NOT EXISTS User ("
        "user_id INTEGER PRIMARY KEY AUTOINCREMENT, "
        "student_id TEXT UNIQUE NOT NULL, "
        "password TEXT NOT NULL, "
        "nickname TEXT, "
        "phone TEXT);",
        // 5. 聊天消息表
        "CREATE TABLE IF NOT EXISTS Messages ("
        "msg_id INTEGER PRIMARY KEY AUTOINCREMENT, "
        "sender_id INTEGER NOT NULL, "
        "receiver_id INTEGER NOT NULL, "
        "goods_id INTEGER NOT NULL, "
        "content TEXT NOT NULL, "
        "send_time TEXT NOT NULL, "
        "FOREIGN KEY (sender_id) REFERENCES User(user_id) ON DELETE CASCADE, "
        "FOREIGN KEY (receiver_id) REFERENCES User(user_id) ON DELETE CASCADE, "
        "FOREIGN KEY (goods_id) REFERENCES Goods(goods_id) ON DELETE CASCADE);"
    };

    // 批量执行建表SQL
    for (const QString& sql : createSqls) {
        if (!query.exec(sql)) {
            qCritical() << "建表失败（SQL：" << sql.left(50) << "），原因：" << query.lastError().text();
            initSuccess = false;
        }
    }

    // 初始化版本记录+测试用户+测试物品（仅首次执行）
    if (initSuccess) {
        // 版本记录（避免重复初始化）
        if (!query.exec("SELECT version FROM DbVersion WHERE version = 1;") || !query.next()) {
            query.prepare("INSERT INTO DbVersion (version, update_time) VALUES (1, ?);");
            query.addBindValue(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"));
            if (!query.exec()) {
                qWarning() << "版本记录插入失败：" << query.lastError().text();
            }
        }
        // 插入测试用户（使用临时连接，避免跨线程）
        insertTestUser(tempDb);
        // 插入测试物品（确保Goods表有数据，主页面可查询到）
        insertTestGoods(tempDb);
    }

    // 清理临时资源
    tempDb.close();
    QSqlDatabase::removeDatabase(tempConnName);
    qDebug() << "数据库表结构初始化" << (initSuccess ? "成功" : "部分失败") << "，涉及表：DbVersion/User/Goods/Orders/Messages";
}

QSqlDatabase DBHelper::getThreadSafeDatabase() const
{
    // 1. 检查当前线程是否已有有效连接
    if (s_threadLocalDb.hasLocalData()) {
        QSqlDatabase db = s_threadLocalDb.localData();
        if (db.isOpen() && !db.lastError().isValid()) {
            return db;
        } else {
            qWarning() << "当前线程连接无效，重新创建（线程ID：" << QThread::currentThreadId() << "）";
            // 修复：旧Qt版本无takeLocalData()，跳过显式清理（后续setLocalData会覆盖旧数据）
        }
    }

    // 2. 新建线程专属连接（连接名唯一：线程ID+时间戳，避免冲突）
    const QString connName = QString("Thread_%1_%2")
                                 .arg((quint64)QThread::currentThreadId())
                                 .arg(QDateTime::currentMSecsSinceEpoch() % 1000);
    QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE", connName);
    db.setDatabaseName(m_dbPath);
    // 开启SQLite线程安全+外键约束
    db.setConnectOptions("QSQLITE_THREADSAFE=1;PRAGMA foreign_keys=ON;");

    // 3. 打开连接并验证
    if (!db.open()) {
        qCritical() << "线程" << QThread::currentThreadId() << "连接创建失败，原因：" << db.lastError().text();
        QSqlDatabase::removeDatabase(connName);
        return QSqlDatabase(); // 返回空连接，上层函数处理
    }

    // 4. 存储到线程局部存储（覆盖旧数据，实现“清理无效连接”的效果）
    s_threadLocalDb.setLocalData(db);
    qDebug() << "线程" << QThread::currentThreadId() << "连接创建成功（连接名：" << connName << "）";
    return db;
}

// 废弃接口：保留兼容旧代码，添加警告提示
bool DBHelper::openDatabase()
{
    qWarning() << "[废弃接口] DBHelper::openDatabase()已不推荐使用，请调用getThreadSafeDatabase()获取线程专属连接";
    QSqlDatabase db = getThreadSafeDatabase();
    return db.isOpen();
}

// 关闭当前线程连接（适配旧Qt版本，避免使用不存在的QThreadStorage方法）
void DBHelper::closeDatabase()
{
    if (!s_threadLocalDb.hasLocalData()) {
        qDebug() << "当前线程无有效数据库连接，无需关闭（线程ID：" << QThread::currentThreadId() << "）";
        return;
    }

    QSqlDatabase db = s_threadLocalDb.localData();
    const QString connName = db.connectionName();
    if (db.isOpen()) {
        db.close();
        qDebug() << "线程" << QThread::currentThreadId() << "连接已关闭（连接名：" << connName << "）";
    }

    // 修复：旧Qt版本无takeLocalData()，仅清理全局连接列表（线程局部数据由QThreadStorage自动回收）
    QSqlDatabase::removeDatabase(connName);
}

// 无参数insertTestUser（兼容旧代码，使用当前线程连接）
void DBHelper::insertTestUser()
{
    QSqlDatabase db = getThreadSafeDatabase();
    if (!db.isOpen()) {
        qCritical() << "插入测试用户失败：当前线程连接未打开（线程ID：" << QThread::currentThreadId() << "）";
        return;
    }
    insertTestUser(db); // 调用带参数版本，避免代码重复
}

// 插入测试用户（指定连接，避免跨线程）
void DBHelper::insertTestUser(const QSqlDatabase &db)
{
    if (!db.isOpen()) {
        qCritical() << "插入测试用户失败：传入的连接未打开";
        return;
    }

    QSqlQuery query(db);
    // 测试用户1：商家（studentId:20230001）
    if (!query.exec("SELECT user_id FROM User WHERE student_id = '20230001'") || !query.next()) {
        query.prepare("INSERT INTO User (student_id, password, nickname, phone) VALUES (?, ?, ?, ?)");
        query.addBindValue("20230001");
        query.addBindValue("123456");
        query.addBindValue("测试用户（商家）");
        query.addBindValue("13800138000");
        if (query.exec()) {
            qDebug() << "测试商家用户插入成功（user_id：" << query.lastInsertId().toInt() << "）";
        } else {
            qCritical() << "测试商家用户插入失败：" << query.lastError().text();
        }
    }

    // 测试用户2：顾客（studentId:20230002）
    if (!query.exec("SELECT user_id FROM User WHERE student_id = '20230002'") || !query.next()) {
        query.prepare("INSERT INTO User (student_id, password, nickname, phone) VALUES (?, ?, ?, ?)");
        query.addBindValue("20230002");
        query.addBindValue("123456");
        query.addBindValue("测试用户（顾客）");
        query.addBindValue("13900139000");
        if (query.exec()) {
            qDebug() << "测试顾客用户插入成功（user_id：" << query.lastInsertId().toInt() << "）";
        } else {
            qCritical() << "测试顾客用户插入失败：" << query.lastError().text();
        }
    }
}

// 插入测试物品（确保Goods表有数据，主页面可查询到）
void DBHelper::insertTestGoods(const QSqlDatabase &db)
{
    if (!db.isOpen()) {
        qCritical() << "插入测试物品失败：传入的连接未打开";
        return;
    }

    QSqlQuery query(db);
    // 先判断是否已有物品，避免重复插入
    query.exec("SELECT COUNT(*) FROM Goods");
    if (query.next() && query.value(0).toInt() > 0) {
        qDebug() << "Goods表已有数据，无需重复插入测试物品";
        return;
    }

    // 准备插入测试物品（卖家ID=1，对应测试商家20230001）
    QString insertSql = R"(
        INSERT INTO Goods (goods_name, category, price, description, seller_id, publish_time, status)
        VALUES (?, ?, ?, ?, ?, ?, ?)
    )";
    query.prepare(insertSql);

    // 物品1：华为Mate 50（数码产品）
    query.addBindValue("华为Mate 50");
    query.addBindValue("数码产品");
    query.addBindValue("2999");
    query.addBindValue("95新，无磕碰，电池健康90%，配件齐全");
    query.addBindValue(1); // 对应测试商家user_id=1
    query.addBindValue(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"));
    query.addBindValue("待售");
    if (query.exec()) {
        qDebug() << "测试物品1插入成功（goods_id：" << query.lastInsertId().toInt() << "）";
    } else {
        qCritical() << "测试物品1插入失败：" << query.lastError().text();
    }

    // 物品2：《C++ Primer》第5版（书籍教材）
    query.prepare(insertSql);
    query.addBindValue("《C++ Primer》第5版");
    query.addBindValue("书籍教材");
    query.addBindValue("59");
    query.addBindValue("全新未拆封，考研/入门必备，含配套习题答案");
    query.addBindValue(1);
    query.addBindValue(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"));
    query.addBindValue("待售");
    if (query.exec()) {
        qDebug() << "测试物品2插入成功（goods_id：" << query.lastInsertId().toInt() << "）";
    } else {
        qCritical() << "测试物品2插入失败：" << query.lastError().text();
    }

    // 物品3：小米手环8（数码产品）
    query.prepare(insertSql);
    query.addBindValue("小米手环8");
    query.addBindValue("数码产品");
    query.addBindValue("129");
    query.addBindValue("99新，仅使用1个月，含充电线，无划痕");
    query.addBindValue(1);
    query.addBindValue(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"));
    query.addBindValue("待售");
    if (query.exec()) {
        qDebug() << "测试物品3插入成功（goods_id：" << query.lastInsertId().toInt() << "）";
    } else {
        qCritical() << "测试物品3插入失败：" << query.lastError().text();
    }
}

// 加载物品列表（支持空分类筛选，返回待售物品）
QList<QMap<QString, QVariant>> DBHelper::loadGoods(const QString &categoryFilter)
{
    QSqlDatabase db = getThreadSafeDatabase();
    if (!db.isOpen()) {
        qCritical() << "加载物品失败：线程" << QThread::currentThreadId() << "连接未打开（分类：" << categoryFilter << "）";
        return {};
    }

    QList<QMap<QString, QVariant>> goodsList;
    QSqlQuery query(db);
    const QString sql = categoryFilter.isEmpty()
                            ? "SELECT goods_id, goods_name, category, price, status, publish_time FROM Goods WHERE status = '待售'"
                            : "SELECT goods_id, goods_name, category, price, status, publish_time FROM Goods WHERE status = '待售' AND category = ?";

    if (!query.prepare(sql)) {
        qCritical() << "加载物品SQL准备失败（分类：" << categoryFilter << "），原因：" << query.lastError().text();
        return goodsList;
    }

    if (!categoryFilter.isEmpty()) {
        query.addBindValue(categoryFilter);
    }

    if (query.exec()) {
        while (query.next()) {
            QMap<QString, QVariant> goods;
            goods["goods_id"] = query.value("goods_id");
            goods["goods_name"] = query.value("goods_name");
            goods["category"] = query.value("category");
            goods["price"] = query.value("price");
            goods["status"] = query.value("status");
            goods["publish_time"] = query.value("publish_time");
            goodsList.append(goods);
        }
        qDebug() << "加载物品完成（分类：" << categoryFilter << "），共" << goodsList.size() << "件待售物品";
    } else {
        qCritical() << "加载物品SQL执行失败（分类：" << categoryFilter << "），原因：" << query.lastError().text();
    }
    return goodsList;
}

// 搜索物品（支持分类+关键词筛选）
QList<QMap<QString, QVariant>> DBHelper::searchGoods(const QString &categoryFilter, const QString &keyword)
{
    QSqlDatabase db = getThreadSafeDatabase();
    if (!db.isOpen()) {
        qCritical() << "搜索物品失败：线程" << QThread::currentThreadId() << "连接未打开（分类：" << categoryFilter << "，关键词：" << keyword << "）";
        return {};
    }

    QList<QMap<QString, QVariant>> goodsList;
    QSqlQuery query(db);
    QString sql = "SELECT goods_id, goods_name, category, price, status, publish_time FROM Goods WHERE status = '待售'";
    QList<QVariant> params;

    // 拼接筛选条件（分类+关键词）
    if (!categoryFilter.isEmpty()) {
        sql += " AND category = ?";
        params.append(categoryFilter);
    }
    if (!keyword.isEmpty()) {
        sql += " AND goods_name LIKE ?";
        params.append("%" + keyword + "%");
    }

    if (!query.prepare(sql)) {
        qCritical() << "搜索物品SQL准备失败，原因：" << query.lastError().text();
        return goodsList;
    }

    // 绑定参数（避免SQL注入）
    for (int i = 0; i < params.size(); ++i) {
        query.addBindValue(params[i]);
    }

    if (query.exec()) {
        while (query.next()) {
            QMap<QString, QVariant> goods;
            goods["goods_id"] = query.value("goods_id");
            goods["goods_name"] = query.value("goods_name");
            goods["category"] = query.value("category");
            goods["price"] = query.value("price");
            goods["status"] = query.value("status");
            goods["publish_time"] = query.value("publish_time");
            goodsList.append(goods);
        }
        qDebug() << "搜索完成（分类：" << categoryFilter << "，关键词：" << keyword << "），匹配" << goodsList.size() << "件物品";
    } else {
        qCritical() << "搜索物品SQL执行失败，原因：" << query.lastError().text();
    }
    return goodsList;
}

// 购买物品（事务保证数据一致性）
bool DBHelper::buyGoods(int goodsId, int buyerId)
{
    QSqlDatabase db = getThreadSafeDatabase();
    if (!db.isOpen()) {
        qCritical() << "购买失败：线程" << QThread::currentThreadId() << "连接未打开（物品ID：" << goodsId << "，买家ID：" << buyerId << "）";
        return false;
    }

    // 开启事务（绑定当前线程连接）
    if (!db.transaction()) {
        qCritical() << "购买事务开启失败（物品ID：" << goodsId << "），原因：" << db.lastError().text();
        return false;
    }

    QSqlQuery query(db);
    bool success = true;
    const QString updateSql = "UPDATE Goods SET status = '已售' WHERE goods_id = ? AND status = '待售'";
    const QString insertSql = "INSERT INTO Orders (goods_id, buyer_id, buy_time) VALUES (?, ?, ?)";

    // 1. 更新物品状态
    if (success) {
        query.prepare(updateSql);
        query.addBindValue(goodsId);
        if (!query.exec()) {
            success = false;
            qCritical() << "更新物品状态失败（物品ID：" << goodsId << "），原因：" << query.lastError().text();
        } else if (query.numRowsAffected() == 0) {
            success = false;
            qWarning() << "更新物品状态无影响（物品ID：" << goodsId << "），可能已被购买或状态异常";
        }
    }

    // 2. 插入订单记录
    if (success) {
        query.prepare(insertSql);
        query.addBindValue(goodsId);
        query.addBindValue(buyerId);
        query.addBindValue(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"));
        if (!query.exec()) {
            success = false;
            qCritical() << "插入订单失败（物品ID：" << goodsId << "，买家ID：" << buyerId << "），原因：" << query.lastError().text();
        }
    }

    // 3. 事务提交/回滚
    if (success) {
        if (db.commit()) {
            qDebug() << "购买成功（物品ID：" << goodsId << "，订单ID：" << query.lastInsertId().toInt() << "），事务已提交";
        } else {
            success = false;
            qCritical() << "购买事务提交失败（物品ID：" << goodsId << "），原因：" << db.lastError().text();
            db.rollback();
        }
    } else {
        db.rollback();
        qDebug() << "购买失败（物品ID：" << goodsId << "），事务已回滚";
    }

    return success;
}

// 获取物品详情【核心修改：兼容驼峰+下划线字段，确保卖家ID取值成功】
QMap<QString, QString> DBHelper::getGoodsDetail(int goodsId)
{
    QSqlDatabase db = getThreadSafeDatabase();
    if (!db.isOpen()) {
        qCritical() << "获取物品详情失败：线程" << QThread::currentThreadId() << "连接未打开（物品ID：" << goodsId << "）";
        return {};
    }

    QMap<QString, QString> goodsDetail;
    QSqlQuery query(db);
    const QString sql = "SELECT goods_id, goods_name, category, price, description, seller_id, publish_time, status FROM Goods WHERE goods_id = ?";
    query.prepare(sql);
    query.addBindValue(goodsId);

    qDebug() << "=== 获取物品详情 ===";
    qDebug() << "线程ID：" << QThread::currentThreadId() << "，物品ID：" << goodsId;

    if (!query.exec()) {
        qCritical() << "获取物品详情SQL失败，原因：" << query.lastError().text();
        return goodsDetail;
    }

    if (query.next()) {
        // 下划线字段（原有逻辑，兼容MyCenterWindow）
        goodsDetail["goods_id"] = query.value("goods_id").toString();
        goodsDetail["goods_name"] = query.value("goods_name").toString();
        goodsDetail["category"] = query.value("category").toString();
        goodsDetail["price"] = query.value("price").toString();
        goodsDetail["description"] = query.value("description").toString();
        goodsDetail["seller_id"] = query.value("seller_id").toString();
        goodsDetail["publish_time"] = query.value("publish_time").toString();
        goodsDetail["status"] = query.value("status").toString();

        // 驼峰字段（新增，兼容GoodsDetailDialog的取值逻辑）
        goodsDetail["goodsId"] = goodsDetail["goods_id"];
        goodsDetail["goodsName"] = goodsDetail["goods_name"];
        goodsDetail["sellerId"] = goodsDetail["seller_id"];

        // 打印卖家ID详情，方便调试
        int sellerIdInt = goodsDetail["seller_id"].toInt();
        qDebug() << "物品详情获取成功（物品ID：" << goodsId << "），名称：" << goodsDetail["goods_name"];
        qDebug() << "对应卖家ID（下划线）：" << goodsDetail["seller_id"] << "，转换为int：" << sellerIdInt;
        qDebug() << "对应卖家ID（驼峰）：" << goodsDetail["sellerId"];
    } else {
        qDebug() << "物品详情为空（物品ID：" << goodsId << "），检查是否存在该物品";
        // 补充：查询所有存在的物品ID，辅助调试
        QSqlQuery checkQuery(db);
        if (checkQuery.exec("SELECT goods_id FROM Goods")) {
            QStringList existIds;
            while (checkQuery.next()) existIds.append(checkQuery.value(0).toString());
            qDebug() << "数据库中存在的物品ID：" << existIds.join(", ");
        }
    }
    return goodsDetail;
}

// 插入聊天消息（外键冲突详细排查，保持原有逻辑）
bool DBHelper::insertChatMsg(int senderId, int receiverId, int goodsId, const QString& content, const QString& sendTime)
{
    // 前置校验（增强参数合法性检查）
    if (senderId <= 0 || receiverId <= 0 || goodsId <= 0) {
        qCritical() << "插入聊天消息失败：无效ID（发送者：" << senderId << "，接收者：" << receiverId << "，物品ID：" << goodsId << "）";
        return false;
    }
    const QString trimmedContent = content.trimmed();
    if (trimmedContent.isEmpty()) {
        qCritical() << "插入聊天消息失败：内容为空（物品ID：" << goodsId << "）";
        return false;
    }
    if (sendTime.isEmpty()) {
        qCritical() << "插入聊天消息失败：发送时间为空（物品ID：" << goodsId << "）";
        return false;
    }

    QSqlDatabase db = getThreadSafeDatabase();
    if (!db.isOpen()) {
        qCritical() << "插入聊天消息失败：线程" << QThread::currentThreadId() << "连接未打开";
        return false;
    }

    QSqlQuery query(db);
    const QString sql = "INSERT INTO Messages (sender_id, receiver_id, goods_id, content, send_time) VALUES (?, ?, ?, ?, ?)";
    query.prepare(sql);
    query.addBindValue(senderId);
    query.addBindValue(receiverId);
    query.addBindValue(goodsId);
    query.addBindValue(trimmedContent);
    query.addBindValue(sendTime);

    if (!query.exec()) {
        qCritical() << "插入聊天消息SQL失败（发送者：" << senderId << "，物品ID：" << goodsId << "），原因：" << query.lastError().text();
        // 外键冲突排查
        qDebug() << "排查外键：发送者" << senderId << (getUserInfo(senderId).isEmpty() ? "不存在" : "存在");
        qDebug() << "排查外键：接收者" << receiverId << (getUserInfo(receiverId).isEmpty() ? "不存在" : "存在");
        qDebug() << "排查外键：物品" << goodsId << (getGoodsDetail(goodsId).isEmpty() ? "不存在" : "存在");
        return false;
    }

    qDebug() << "聊天消息插入成功（消息ID：" << query.lastInsertId().toInt() << "，物品ID：" << goodsId << "）";
    return true;
}

// 用户登录
int DBHelper::userLogin(const QString &studentId, const QString &password)
{
    QSqlDatabase db = getThreadSafeDatabase();
    if (!db.isOpen()) {
        qCritical() << "用户登录失败：线程连接未打开";
        return -1;
    }

    QSqlQuery query(db);
    query.prepare("SELECT user_id FROM User WHERE student_id = ? AND password = ?");
    query.addBindValue(studentId);
    query.addBindValue(password);

    if (!query.exec()) {
        qCritical() << "登录SQL执行失败，原因：" << query.lastError().text();
        return -1;
    }

    return query.next() ? query.value("user_id").toInt() : -1;
}

// 获取用户信息
QMap<QString, QString> DBHelper::getUserInfo(int userId)
{
    QSqlDatabase db = getThreadSafeDatabase();
    if (!db.isOpen()) {
        qCritical() << "获取用户信息失败：线程连接未打开";
        return {};
    }

    QMap<QString, QString> info;
    QSqlQuery query(db);
    query.prepare("SELECT nickname, phone FROM User WHERE user_id = ?");
    query.addBindValue(userId);

    if (!query.exec()) {
        qCritical() << "获取用户信息SQL执行失败，原因：" << query.lastError().text();
        return info;
    }

    if (query.next()) {
        info["nickname"] = query.value("nickname").toString();
        info["phone"] = query.value("phone").toString();
    }

    return info;
}

// 插入物品【核心修改：新增卖家ID有效性校验，确保存入有效卖家】
bool DBHelper::insertGoods(int sellerId, const QString &name, const QString &category, const QString &price, const QString &desc)
{
    QSqlDatabase db = getThreadSafeDatabase();
    if (!db.isOpen()) {
        qCritical() << "插入物品失败：线程连接未打开";
        return false;
    }

    // 前置校验卖家ID有效性（必须存在于User表）
    if (sellerId <= 0) {
        qCritical() << "插入物品失败：卖家ID无效（sellerId=" << sellerId << "）";
        return false;
    }
    QSqlQuery userCheckQuery(db);
    userCheckQuery.prepare("SELECT user_id FROM User WHERE user_id = ?");
    userCheckQuery.addBindValue(sellerId);
    if (!userCheckQuery.exec() || !userCheckQuery.next()) {
        qCritical() << "插入物品失败：卖家ID=" << sellerId << "不存在于User表，无法关联";
        return false;
    }

    // 原有插入逻辑
    QSqlQuery query(db);
    QString insertSql = R"(
        INSERT INTO Goods (goods_name, category, price, description, seller_id, publish_time, status)
        VALUES (?, ?, ?, ?, ?, ?, ?)
    )";
    query.prepare(insertSql);
    query.addBindValue(name);
    query.addBindValue(category);
    query.addBindValue(price);
    query.addBindValue(desc);
    query.addBindValue(sellerId);
    query.addBindValue(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"));
    query.addBindValue("待售");

    if (!query.exec()) {
        qCritical() << "插入物品SQL执行失败，原因：" << query.lastError().text();
        return false;
    }

    qDebug() << "物品插入成功（goods_id：" << query.lastInsertId().toInt() << "，卖家ID：" << sellerId << "）";
    return true;
}

// 获取用户物品数量
int DBHelper::getUserGoodsCount(int userId)
{
    QSqlDatabase db = getThreadSafeDatabase();
    if (!db.isOpen()) {
        qCritical() << "获取用户物品数量失败：线程连接未打开";
        return 0;
    }

    QSqlQuery query(db);
    query.prepare("SELECT COUNT(*) FROM Goods WHERE seller_id = ?");
    query.addBindValue(userId);

    if (!query.exec() || !query.next()) {
        qCritical() << "获取用户物品数量SQL执行失败，原因：" << query.lastError().text();
        return 0;
    }

    return query.value(0).toInt();
}

// 加载用户物品【修改：统一返回下划线字段名，与前端取值匹配】
QList<QMap<QString, QString>> DBHelper::loadUserGoods(int userId)
{
    QList<QMap<QString, QString>> userGoods;
    QSqlDatabase db = getThreadSafeDatabase();
    if (!db.isOpen()) {
        qCritical() << "加载用户物品失败：线程连接未打开";
        return userGoods;
    }

    QSqlQuery query(db);
    query.prepare("SELECT goods_id, goods_name, category, price, status, publish_time FROM Goods WHERE seller_id = ?");
    query.addBindValue(userId);

    if (!query.exec()) {
        qCritical() << "加载用户物品SQL执行失败，原因：" << query.lastError().text();
        return userGoods;
    }

    while (query.next()) {
        QMap<QString, QString> goods;
        // 统一返回下划线字段名，与MyCenterWindow中的取值逻辑匹配
        goods["goods_id"] = query.value("goods_id").toString();
        goods["goods_name"] = query.value("goods_name").toString();
        goods["category"] = query.value("category").toString();
        goods["price"] = query.value("price").toString();
        goods["status"] = query.value("status").toString();
        goods["publish_time"] = query.value("publish_time").toString();
        userGoods.append(goods);
    }

    return userGoods;
}

// 加载用户订单
QList<QMap<QString, QString>> DBHelper::loadUserOrders(int userId)
{
    QList<QMap<QString, QString>> userOrders;
    QSqlDatabase db = getThreadSafeDatabase();
    if (!db.isOpen()) {
        qCritical() << "加载用户订单失败：线程连接未打开";
        return userOrders;
    }

    QSqlQuery query(db);
    query.prepare(R"(
        SELECT o.order_id, g.goods_name, g.price, o.buy_time
        FROM Orders o JOIN Goods g ON o.goods_id = g.goods_id
        WHERE o.buyer_id = ?
    )");
    query.addBindValue(userId);

    if (!query.exec()) {
        qCritical() << "加载用户订单SQL执行失败，原因：" << query.lastError().text();
        return userOrders;
    }

    while (query.next()) {
        QMap<QString, QString> order;
        order["order_id"] = query.value("order_id").toString();
        order["goods_name"] = query.value("goods_name").toString();
        order["price"] = query.value("price").toString();
        order["buy_time"] = query.value("buy_time").toString();
        userOrders.append(order);
    }

    return userOrders;
}

// 获取物品状态
QString DBHelper::getGoodsStatus(int goodsId)
{
    QSqlDatabase db = getThreadSafeDatabase();
    if (!db.isOpen()) {
        qCritical() << "获取物品状态失败：线程连接未打开";
        return "";
    }

    QSqlQuery query(db);
    query.prepare("SELECT status FROM Goods WHERE goods_id = ?");
    query.addBindValue(goodsId);

    if (!query.exec() || !query.next()) {
        qCritical() << "获取物品状态SQL执行失败，原因：" << query.lastError().text();
        return "";
    }

    return query.value("status").toString();
}

// 获取物品发布者【核心修改：补充详细日志和卖家存在性校验】
int DBHelper::getGoodsPublisher(int goodsId)
{
    QSqlDatabase db = getThreadSafeDatabase();
    if (!db.isOpen()) {
        qCritical() << "获取物品发布者失败：线程连接未打开";
        return -1;
    }

    QSqlQuery query(db);
    query.prepare("SELECT seller_id FROM Goods WHERE goods_id = ?");
    query.addBindValue(goodsId);

    if (!query.exec() || !query.next()) {
        qCritical() << "获取物品发布者SQL执行失败（物品ID=" << goodsId << "），原因：" << query.lastError().text();
        return -1;
    }

    // 打印卖家ID详情，排查自定义物品问题
    int sellerId = query.value("seller_id").toInt();
    qDebug() << "获取物品发布者成功（物品ID=" << goodsId << "，卖家ID=" << sellerId << "）";

    // 额外校验：卖家ID是否存在于User表
    QSqlQuery userCheckQuery(db);
    userCheckQuery.prepare("SELECT user_id FROM User WHERE user_id = ?");
    userCheckQuery.addBindValue(sellerId);
    if (!userCheckQuery.exec() || !userCheckQuery.next()) {
        qWarning() << "警告：物品ID=" << goodsId << "的卖家ID=" << sellerId << "不存在于User表，无法联系卖家";
    }

    return sellerId;
}

// 更新物品
bool DBHelper::updateGoods(int goodsId, int sellerId, const QMap<QString, QString> &newData)
{
    QSqlDatabase db = getThreadSafeDatabase();
    if (!db.isOpen()) {
        qCritical() << "更新物品失败：线程连接未打开";
        return false;
    }

    // 简单实现：更新物品名称、分类、价格、描述
    QSqlQuery query(db);
    QString updateSql = "UPDATE Goods SET goods_name = ?, category = ?, price = ?, description = ? WHERE goods_id = ? AND seller_id = ?";
    query.prepare(updateSql);
    // 适配下划线/驼峰字段，增强兼容性
    query.addBindValue(newData.value("goodsName", newData.value("goods_name")));
    query.addBindValue(newData.value("category", ""));
    query.addBindValue(newData.value("price", ""));
    query.addBindValue(newData.value("description", newData.value("desc", "")));
    query.addBindValue(goodsId);
    query.addBindValue(sellerId);

    if (!query.exec()) {
        qCritical() << "更新物品SQL执行失败，原因：" << query.lastError().text();
        return false;
    }

    return query.numRowsAffected() > 0;
}

// 下架物品
bool DBHelper::downGoods(int goodsId, int sellerId)
{
    QSqlDatabase db = getThreadSafeDatabase();
    if (!db.isOpen()) {
        qCritical() << "下架物品失败：线程连接未打开";
        return false;
    }

    QSqlQuery query(db);
    query.prepare("UPDATE Goods SET status = '已下架' WHERE goods_id = ? AND seller_id = ? AND status = '待售'");
    query.addBindValue(goodsId);
    query.addBindValue(sellerId);

    if (!query.exec()) {
        qCritical() << "下架物品SQL执行失败，原因：" << query.lastError().text();
        return false;
    }

    return query.numRowsAffected() > 0;
}

// 获取聊天记录【修改：修复SQL条件优先级，确保物品ID过滤生效】
QList<QMap<QString, QString>> DBHelper::getChatHistory(int userId1, int userId2, int goodsId)
{
    QList<QMap<QString, QString>> chatHistory;
    QSqlDatabase db = getThreadSafeDatabase();
    if (!db.isOpen()) {
        qCritical() << "获取聊天记录失败：线程连接未打开";
        return chatHistory;
    }

    QSqlQuery query(db);
    // 关键修复：调整括号位置，确保「物品ID」与「双向用户」条件同时生效
    // 原问题：AND goods_id = ? 优先级高于 OR，导致物品ID过滤失效
    query.prepare(R"(
        SELECT sender_id, content, send_time
        FROM Messages
        WHERE goods_id = ?
        AND ((sender_id = ? AND receiver_id = ?) OR (sender_id = ? AND receiver_id = ?))
        ORDER BY send_time ASC
    )");
    // 优化参数绑定顺序：先物品ID，再双向用户（更符合SQL逻辑，便于调试）
    query.addBindValue(goodsId);
    query.addBindValue(userId1);
    query.addBindValue(userId2);
    query.addBindValue(userId2);
    query.addBindValue(userId1);

    // 打印调试信息，便于排查查询条件问题
    qDebug() << "=== 查询聊天记录 ===";
    qDebug() << "物品ID：" << goodsId << "，用户对：" << userId1 << "<->" << userId2;

    if (!query.exec()) {
        qCritical() << "获取聊天记录SQL执行失败，原因：" << query.lastError().text();
        return chatHistory;
    }

    // 统计查询结果数量，辅助调试
    int msgCount = 0;
    while (query.next()) {
        QMap<QString, QString> msg;
        msg["sender_id"] = query.value("sender_id").toString();
        msg["content"] = query.value("content").toString();
        msg["send_time"] = query.value("send_time").toString();
        chatHistory.append(msg);
        msgCount++;
    }

    qDebug() << "查询到" << msgCount << "条聊天记录";
    return chatHistory;
}

// 获取物品买家ID
int DBHelper::getGoodsRelatedBuyerId(int goodsId)
{
    QSqlDatabase db = getThreadSafeDatabase();
    if (!db.isOpen()) {
        qCritical() << "获取物品买家ID失败：线程连接未打开";
        return -1;
    }

    QSqlQuery query(db);
    query.prepare("SELECT buyer_id FROM Orders WHERE goods_id = ?");
    query.addBindValue(goodsId);

    if (!query.exec() || !query.next()) {
        qCritical() << "获取物品买家ID SQL执行失败，原因：" << query.lastError().text();
        return -1;
    }

    return query.value("buyer_id").toInt();
}
