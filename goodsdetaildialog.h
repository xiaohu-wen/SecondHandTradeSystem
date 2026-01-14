#ifndef GOODSDETAILDIALOG_H
#define GOODSDETAILDIALOG_H

#include <QDialog>
#include <QString> // 新增：兼容QString成员变量，避免编译报错

class QLabel;
class QPushButton;
class QVBoxLayout;
class QHBoxLayout;
class QSpacerItem;

class GoodsDetailDialog : public QDialog
{
    Q_OBJECT
public:
    explicit GoodsDetailDialog(int currentUserId, int goodsId, QWidget *parent = nullptr);
    ~GoodsDetailDialog() override;

private:
    // 核心数据成员：补充默认初始化，避免野值（符合业务逻辑）
    int m_currentUserId = 0;          // 当前登录用户ID，默认0表示无效
    int m_sellerId = -1;              // 物品卖家ID，默认-1表示未获取/无效
    int m_goodsId = 0;                // 当前物品ID，默认0表示无效
    QString m_goodsName = "";         // 物品名称，默认空字符串表示未知

    // 界面控件成员：补充默认初始化nullptr，避免野指针
    QPushButton *m_contactBtn = nullptr;
    QLabel *m_goodsNameLab = nullptr;
    QLabel *m_goodsCategoryLab = nullptr; // 分类标签，默认nullptr
    QLabel *m_goodsPriceLab = nullptr;
    QLabel *m_goodsDescLab = nullptr;

    // 私有辅助方法（保持原有声明，与CPP实现对应）
    void initUI();
    void initLayout();
};

#endif // GOODSDETAILDIALOG_H
