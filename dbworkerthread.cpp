#include "DbWorkerThread.h"
#include "dbhelper.h"
#include <QThread>
#include <QDebug>
#include <QSqlDatabase> // 补充：用于数据库连接状态检查

// 构造函数1：初始化「加载物品列表」参数（无关键词，仅分类筛选）
DbWorkerThread::DbWorkerThread(const QString &category, QObject *parent)
    : QThread(parent)
    , m_category(category)
    , m_keyword("")
    , m_isSearch(false)
{
    qDebug() << "DbWorkerThread::构造函数（加载）- 初始化完成，分类：" << (category.isEmpty() ? "全部" : category);
}

// 构造函数2：初始化「搜索物品」参数（支持分类+关键词双重筛选）
DbWorkerThread::DbWorkerThread(const QString &category, const QString &keyword, QObject *parent)
    : QThread(parent)
    , m_category(category)
    , m_keyword(keyword)
    , m_isSearch(true)
{
    qDebug() << "DbWorkerThread::构造函数（搜索）- 初始化完成，分类：" << (category.isEmpty() ? "全部" : category)
             << "，关键词：" << keyword;
}

// 子线程执行入口：耗时数据库操作隔离在此（线程安全，不阻塞主线程UI）
void DbWorkerThread::run()
{
    QList<QMap<QString, QVariant>> resultList; // 存储最终查询结果
    qDebug() << "\nDbWorkerThread::run() - 子线程启动，线程ID：" << QThread::currentThreadId();

    // 步骤1：获取DBHelper单例（线程安全，双重检查锁定）
    DBHelper *dbHelper = DBHelper::getInstance();
    if (!dbHelper) {
        qCritical() << "DbWorkerThread::run() - 错误：DBHelper单例获取失败，无法执行数据库操作";
        sendEmptyResultSignal(); // 发送空结果，通知主线程处理异常
        return;
    }
    qDebug() << "DbWorkerThread::run() - DBHelper单例获取成功，开始执行" << (m_isSearch ? "搜索" : "加载") << "操作";

    // 步骤2：执行耗时数据库操作（调用DBHelper线程安全方法，无需手动管理连接）
    try {
        if (m_isSearch) {
            // 搜索物品：内部自动获取当前子线程专属连接，无线程冲突
            resultList = dbHelper->searchGoods(m_category, m_keyword);
            qDebug() << "DbWorkerThread::run() - 搜索操作完成，匹配物品数量：" << resultList.size();
        } else {
            // 加载物品列表：内部自动处理连接创建/复用/销毁
            resultList = dbHelper->loadGoods(m_category);
            qDebug() << "DbWorkerThread::run() - 加载操作完成，待售物品数量：" << resultList.size();
        }
    } catch (...) {
        qCritical() << "DbWorkerThread::run() - 异常：数据库操作执行失败（未知错误）";
        sendEmptyResultSignal();
        return;
    }

    // 步骤3：精细化处理空结果（辅助调试，快速定位问题根源）
    if (resultList.isEmpty()) {
        QString operationType = m_isSearch ? "搜索" : "加载";
        QString basicReason = m_isSearch ? "无匹配关键词的物品" : "无待售物品（或分类下无数据）";
        qDebug() << "DbWorkerThread::run() - " << operationType << "结果为空，基础原因：" << basicReason;

        // 额外检查数据库连接状态，进一步排查问题
        QSqlDatabase db = dbHelper->getThreadSafeDatabase();
        if (!db.isOpen()) {
            qWarning() << "DbWorkerThread::run() - 警告：数据库连接未正常打开，可能是文件路径错误或权限不足";
        } else if (m_isSearch && m_keyword.isEmpty()) {
            qWarning() << "DbWorkerThread::run() - 警告：搜索操作未传入关键词，建议检查调用参数";
        } else if (!m_isSearch && !m_category.isEmpty()) {
            qWarning() << "DbWorkerThread::run() - 警告：指定分类[" << m_category << "]下无数据，可尝试查询全部分类";
        }
    }

    // 步骤4：发送结果信号（Qt跨线程信号安全，主线程通过槽函数接收并更新UI）
    if (m_isSearch) {
        emit goodsSearched(resultList);
    } else {
        emit goodsListLoaded(resultList);
    }

    qDebug() << "DbWorkerThread::run() - 子线程执行结束，已成功发送结果信号（线程ID：" << QThread::currentThreadId() << "）";
}

// 辅助函数：统一发送空结果信号（减少代码冗余，保证信号发送一致性）
void DbWorkerThread::sendEmptyResultSignal()
{
    QList<QMap<QString, QVariant>> emptyList;
    if (m_isSearch) {
        emit goodsSearched(emptyList);
    } else {
        emit goodsListLoaded(emptyList);
    }
    qDebug() << "DbWorkerThread::sendEmptyResultSignal() - 已发送空结果信号，通知主线程处理异常";
}
