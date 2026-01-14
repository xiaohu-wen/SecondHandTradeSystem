#ifndef PUBLISHGOODS_H
#define PUBLISHGOODS_H

#include <QDialog>
#include <QLabel>
#include <QLineEdit>
#include <QComboBox>
#include <QTextEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QSpacerItem>

// 无需引入ui_publishgoods.h，完全脱离.ui文件
class PublishGoods : public QDialog
{
    Q_OBJECT

public:
    PublishGoods(int sellerId, QWidget *parent = nullptr);
    ~PublishGoods() override; // 显式声明override，更规范

private slots:
    void on_confirmBtn_clicked(); // 确认发布槽函数
    void on_cancelBtn_clicked(); // 取消发布槽函数

private:
    // 核心业务成员：发布者ID（保留原有逻辑）
    int m_sellerId;

    // 手动声明所有界面控件（替代.ui文件中的控件）
    QLabel *m_nameLabel;      // 物品名称标签
    QLineEdit *m_nameEdit;    // 物品名称输入框
    QLabel *m_categoryLabel;  // 物品分类标签
    QComboBox *m_categoryCbo; // 物品分类下拉框
    QLabel *m_priceLabel;     // 物品价格标签
    QLineEdit *m_priceEdit;   // 物品价格输入框
    QLabel *m_descLabel;      // 物品描述标签
    QTextEdit *m_descEdit;    // 物品描述多行输入框
    QPushButton *m_confirmBtn;// 确认发布按钮
    QPushButton *m_cancelBtn; // 取消发布按钮

    // 辅助：初始化界面控件（抽离为私有函数，让构造函数更简洁）
    void initUI();
    // 辅助：初始化界面布局（纯代码布局核心）
    void initLayout();
};

#endif // PUBLISHGOODS_H
