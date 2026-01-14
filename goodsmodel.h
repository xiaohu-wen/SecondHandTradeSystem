#ifndef GOODSMODEL_H
#define GOODSMODEL_H

#include <QAbstractTableModel>
#include <QList>
#include <QMap>
#include <QVariant>
#include <QModelIndex>  // 补充：明确依赖QModelIndex，避免编译歧义
#include <Qt>           // 补充：用于Qt::Orientation、Qt::DisplayRole等枚举

// 物品列表的列索引（保持你原有顺序，补充注释提升可读性）
enum GoodsColumn {
    Column_GoodsId,      // 第0列：物品唯一ID
    Column_GoodsName,    // 第1列：物品名称
    Column_Category,     // 第2列：物品分类
    Column_Price,        // 第3列：物品价格
    Column_Status,       // 第4列：物品状态（待售/已售/已下架）
    Column_PublishTime,  // 第5列：发布时间
    Column_Count         // 列总数（用于边界校验，不对应实际展示列）
};

class GoodsModel : public QAbstractTableModel
{
    Q_OBJECT  // 保留Qt信号槽支持，后续数据实时更新可扩展

public:
    // 构造函数（保持原有声明，补充注释）
    explicit GoodsModel(QObject *parent = nullptr);

    // 重写QAbstractTableModel纯虚函数（必须实现，支撑QTableView数据展示）
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    int columnCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;

    // 自定义业务方法（保持原有接口，优化健壮性）
    void loadGoodsData(const QList<QMap<QString, QVariant>> &goodsList);
    int getGoodsId(int row) const;  // 关键修改：添加const修饰，标记为常量方法（不修改类成员）

private:
    // 物品数据列表（仅存储数据，不接触任何UI，贴合Model/View解耦思想）
    QList<QMap<QString, QVariant>> m_goodsList;
};

#endif // GOODSMODEL_H
