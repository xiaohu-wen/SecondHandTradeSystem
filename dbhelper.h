#ifndef DBHELPER_H
#define DBHELPER_H

// 核心头文件（按需补充，避免编译报错，去除冗余包含）
#include <QSqlDatabase>
#include <QSqlError>
#include <QMap>
#include <QString>
#include <QList>
#include <QVariant>
#include <QMutex>
#include <QThread>
#include <QtGlobal>          // 支持Q_DECL_DEPRECATED_X/QT_VERSION_CHECK宏
#include <QThreadStorage>    // 匹配线程局部存储的使用
#include <QDateTime>         // 支持日期时间处理

// 前置声明，减少头文件依赖（可选，优化编译速度）
class QSqlQuery;

class DBHelper
{
public:
    // ---------------------- 单例相关 ----------------------
    static DBHelper* getInstance();

    // ---------------------- 线程安全核心接口 ----------------------
    QSqlDatabase getThreadSafeDatabase() const;  // 获取当前线程专属数据库连接
    void initDatabaseStructure();                // 初始化数据库表结构
    void insertTestGoods(const QSqlDatabase &db); // 插入测试物品（匹配cpp实现，避免无声明报错）

// ---------------------- 原有核心功能（废弃接口+常规操作） ----------------------
// 废弃接口：版本兼容，低版本Qt自动降级为Q_DECL_DEPRECATED
#if (QT_VERSION >= QT_VERSION_CHECK(5, 15, 0))
    Q_DECL_DEPRECATED_X("Use DBHelper::getThreadSafeDatabase() instead")
#else
    Q_DECL_DEPRECATED("Use DBHelper::getThreadSafeDatabase() instead")
#endif
    bool openDatabase();                          // 废弃：旧式连接获取（保留兼容）

    void closeDatabase();                         // 关闭当前线程数据库连接
    int userLogin(const QString &studentId, const QString &password); // 用户登录
    QMap<QString, QString> getUserInfo(int userId); // 获取用户信息
    void insertTestUser();                        // 插入测试用户（无参数版，兼容旧代码）
    void insertTestUser(const QSqlDatabase &db);  // 插入测试用户（指定连接版，线程安全）
    QList<QMap<QString, QVariant>> loadGoods(const QString &categoryFilter); // 加载物品列表
    QList<QMap<QString, QVariant>> searchGoods(const QString &categoryFilter, const QString &keyword); // 搜索物品
    bool insertGoods(int sellerId, const QString &name, const QString &category, const QString &price, const QString &desc); // 新增物品
    int getUserGoodsCount(int userId);            // 获取用户发布的物品数量
    QList<QMap<QString, QString>> loadUserGoods(int userId); // 加载用户发布的物品
    QList<QMap<QString, QString>> loadUserOrders(int userId); // 加载用户订单
    QString getGoodsStatus(int goodsId);          // 获取物品状态
    int getGoodsPublisher(int goodsId);           // 获取物品发布者ID
    bool buyGoods(int goodsId, int buyerId);      // 购买物品（事务支持）

    // ---------------------- 新增功能 ----------------------
    QMap<QString, QString> getGoodsDetail(int goodsId); // 获取物品详情
    bool updateGoods(int goodsId, int sellerId, const QMap<QString, QString> &newData); // 更新物品信息
    bool downGoods(int goodsId, int sellerId);   // 下架物品
    bool insertChatMsg(int senderId, int receiverId, int goodsId, const QString& content, const QString& sendTime); // 插入聊天消息
    QList<QMap<QString, QString>> getChatHistory(int userId1, int userId2, int goodsId); // 获取聊天记录
    int getGoodsRelatedBuyerId(int goodsId);     // 获取物品对应的买家ID

private:
    // ---------------------- 私有成员（保证单例唯一性+内部数据） ----------------------
    // 私有构造/析构：禁止外部实例化、拷贝、赋值
    DBHelper();
    ~DBHelper();
    DBHelper(const DBHelper&) = delete;
    DBHelper& operator=(const DBHelper&) = delete;

    // 静态成员：单例实例+全局互斥锁（仅用于单例创建）
    static QMutex m_mutex;          // 全局互斥锁（解决多线程单例创建竞争）
    static DBHelper* m_instance;    // 单例实例（唯一数据库助手对象）
    QString m_dbPath = "second_hand_trade.db"; // 数据库文件路径（默认在项目运行目录）
};

#endif // DBHELPER_H
