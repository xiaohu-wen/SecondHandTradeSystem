#ifndef GOODSEDITDIALOG_H
#define GOODSEDITDIALOG_H

#include <QDialog>
#include <QMap>
#include <QString>

// 前向声明，减少头文件依赖，提升编译效率
// 对应cpp中要用到的所有界面控件，无遗漏、无冗余
class QLineEdit;
class QComboBox;
class QTextEdit;
class QPushButton;

class GoodsEditDialog : public QDialog
{
    Q_OBJECT // 必须保留，支持Qt信号槽机制，缺失会导致信号槽绑定失败、编译报错

public:
    /**
     * @brief 构造函数：初始化物品编辑对话框，填充原有物品信息
     * @param goodsId 待编辑物品的唯一ID（从数据库获取，用于后续更新操作）
     * @param goodsDetail 物品原有详情（从DBHelper::getGoodsDetail获取，用于填充表单默认值）
     * @param parent 父窗口指针，用于窗口层级管理，避免内存泄漏
     */
    explicit GoodsEditDialog(int goodsId, const QMap<QString, QString> &goodsDetail, QWidget *parent = nullptr);

    /**
     * @brief 析构函数：释放所有动态分配的控件内存，规范内存管理
     */
    ~GoodsEditDialog() override;

private slots:
    /**
     * @brief 确认修改按钮点击槽函数：验证表单、提交修改到数据库
     */
    void on_submitBtn_clicked();

    /**
     * @brief 取消按钮点击槽函数：关闭对话框，不保存任何修改
     */
    void on_cancelBtn_clicked();

private:
    // 核心数据成员（用于存储编辑所需的关键信息，贯穿对话框生命周期）
    int m_goodsId;                     // 待编辑物品ID（用于数据库更新的WHERE条件）
    QMap<QString, QString> m_goodsDetail; // 物品原有详情（用于填充表单默认值，对比修改内容）

    // 界面控件成员（所有动态创建的控件，声明为指针，便于cpp中初始化和释放）
    QLineEdit *m_nameEdit;             // 物品名称输入框（对应Goods表goods_name）
    QComboBox *m_categoryCbo;          // 物品分类下拉框（对应Goods表category）
    QLineEdit *m_priceEdit;            // 物品价格输入框（对应Goods表price）
    QTextEdit *m_descEdit;             // 物品描述文本框（对应Goods表description）
    QPushButton *m_submitBtn;          // 确认修改按钮（提交表单数据）
    QPushButton *m_cancelBtn;          // 取消按钮（放弃修改，关闭窗口）

    // 私有辅助方法（内部逻辑封装，提高代码可读性和可维护性）
    /**
     * @brief 初始化界面控件：创建控件、设置样式、填充默认值
     */
    void initUI();

    /**
     * @brief 初始化布局：排列控件，构建对话框的界面结构
     */
    void initLayout();

    /**
     * @brief 表单验证：检查输入内容的合法性，返回验证结果
     * @return bool 验证通过返回true，失败返回false
     */
    bool validateForm();
};

#endif // GOODSEDITDIALOG_H
