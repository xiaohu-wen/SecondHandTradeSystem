#ifndef DBWORKERTHREAD_H
#define DBWORKERTHREAD_H

#include <QThread>
#include <QList>
#include <QMap>
#include <QVariant>
#include <QString>

// 工作线程类：仅负责执行耗时数据库操作，不接触任何UI/Model，线程安全
// 核心职责：隔离耗时操作，避免阻塞主线程UI，通过信号槽与主线程通信
class DbWorkerThread : public QThread
{
    Q_OBJECT // 必须添加，启用Qt信号槽机制（需执行qmake生成moc文件）

public:
    // 构造函数1：用于「加载物品列表」（传递分类参数，空字符串表示全部分类）
    explicit DbWorkerThread(const QString &category, QObject *parent = nullptr);

    // 构造函数2：用于「搜索物品」（传递分类+关键词参数，支持精准筛选）
    explicit DbWorkerThread(const QString &category, const QString &keyword, QObject *parent = nullptr);

protected:
    // 重写run()方法：子线程的执行入口，所有耗时数据库操作均放在此方法中
    // 说明：该方法自动在新线程中执行，无需手动调用，调用start()即可触发
    void run() override;

signals:
    // 信号1：加载物品列表完成，传递查询结果给主线程（跨线程通信安全）
    // 参数：goodsList - 待售物品列表数据，主线程通过槽函数接收并更新UI
    void goodsListLoaded(const QList<QMap<QString, QVariant>> &goodsList);

    // 信号2：搜索物品完成，传递查询结果给主线程（扩展功能，兼容关键词筛选）
    // 参数：goodsList - 匹配关键词的物品列表数据，主线程槽函数统一处理
    void goodsSearched(const QList<QMap<QString, QVariant>> &goodsList);

private:
    // 辅助函数：统一发送空结果信号（减少代码冗余，保证异常场景下信号发送一致性）
    void sendEmptyResultSignal();

    // 子线程私有参数：仅存储初始化时传递的参数，避免跨线程访问UI控件获取数据
    QString m_category;  // 物品分类筛选条件（空字符串表示查询全部分类）
    QString m_keyword;   // 搜索关键词筛选条件（仅搜索操作有效，空字符串表示无关键词筛选）
    bool m_isSearch;     // 操作类型标记：true=搜索操作，false=加载物品列表操作
};

#endif // DBWORKERTHREAD_H
