#include "goodsmodel.h"
#include <QFont>
#include <QVariant> // 补充：明确QVariant依赖，提升编译兼容性

GoodsModel::GoodsModel(QObject *parent)
    : QAbstractTableModel(parent)
{
}

int GoodsModel::rowCount(const QModelIndex &parent) const
{
    Q_UNUSED(parent); // 标记参数未使用，避免编译器告警
    return m_goodsList.size();
}

int GoodsModel::columnCount(const QModelIndex &parent) const
{
    Q_UNUSED(parent); // 标记参数未使用，避免编译器告警
    return Column_Count;
}

QVariant GoodsModel::data(const QModelIndex &index, int role) const
{
    // 1. 完善索引有效性校验（原有只校验行，新增列索引校验，避免列越界崩溃）
    if (!index.isValid()
        || index.row() >= m_goodsList.size()
        || index.column() >= Column_Count) {
        return QVariant();
    }

    // 2. 优化数据访问：用at()替代[]，const环境下更安全（at()有越界校验，[]无）
    const auto &goods = m_goodsList.at(index.row());

    // 3. 保留原有所有功能：文本展示、居中对齐、微软雅黑字体
    if (role == Qt::DisplayRole) {
        switch (index.column()) {
        case Column_GoodsId:
            // 优化：转为字符串返回，避免数字格式在TableView中展示异常
            return goods["goods_id"].toString();
        case Column_GoodsName:
            return goods["goods_name"].toString();
        case Column_Category:
            return goods["category"].toString();
        case Column_Price:
            // 保留原有功能：价格拼接“元”，确保格式统一
            return goods["price"].toString() + " 元";
        case Column_Status:
            return goods["status"].toString();
        case Column_PublishTime:
            return goods["publish_time"].toString();
        default:
            return QVariant();
        }
    } else if (role == Qt::TextAlignmentRole) {
        // 保留原有功能：所有单元格文本居中对齐
        return Qt::AlignCenter;
    } else if (role == Qt::FontRole) {
        // 保留原有功能：设置微软雅黑字体，字号10
        return QFont("微软雅黑", 10);
    }

    // 未知角色返回空值，符合QAbstractTableModel规范
    return QVariant();
}

QVariant GoodsModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    // 保留原有功能：水平表头展示列标题
    if (orientation == Qt::Horizontal && role == Qt::DisplayRole) {
        switch (section) {
        case Column_GoodsId:
            return "物品ID";
        case Column_GoodsName:
            return "物品名称";
        case Column_Category:
            return "分类";
        case Column_Price:
            return "价格";
        case Column_Status:
            return "状态";
        case Column_PublishTime:
            return "发布时间";
        default:
            return QVariant();
        }
    }

    // 其他情况调用父类实现，符合Qt编码规范（不丢弃父类原有逻辑）
    return QAbstractTableModel::headerData(section, orientation, role);
}

void GoodsModel::loadGoodsData(const QList<QMap<QString, QVariant>> &goodsList)
{
    // 保留原有核心功能：重置模型数据，通知View刷新
    beginResetModel(); // Model/View架构必备：通知View数据即将变更
    m_goodsList = goodsList; // 加载新数据，替换原有数据
    endResetModel(); // Model/View架构必备：通知View数据变更完成，可刷新展示
}

// 关键修改：添加const修饰，与头文件声明保持一致，符合C++常量方法规范
int GoodsModel::getGoodsId(int row) const
{
    // 完善行号有效性校验，边界判断更严谨
    if (row < 0 || row >= m_goodsList.size()) {
        return -1;
    }

    // 优化数据访问：用at()替代[]，const环境下更安全，避免意外修改数据
    return m_goodsList.at(row)["goods_id"].toInt();
}
