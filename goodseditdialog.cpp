#include "GoodsEditDialog.h"
#include "dbhelper.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QComboBox>
#include <QTextEdit>
#include <QPushButton>
#include <QMessageBox>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QFont>

GoodsEditDialog::GoodsEditDialog(int goodsId, const QMap<QString, QString> &goodsDetail, QWidget *parent)
    : QDialog(parent)
    , m_goodsId(goodsId)
    , m_goodsDetail(goodsDetail)
    , m_nameEdit(nullptr)
    , m_categoryCbo(nullptr)
    , m_priceEdit(nullptr)
    , m_descEdit(nullptr)
    , m_submitBtn(nullptr)
    , m_cancelBtn(nullptr)
{
    // 初始化界面控件和布局
    initUI();
    initLayout();
}

GoodsEditDialog::~GoodsEditDialog()
{
    // 手动释放动态创建的控件内存（Qt父子对象机制可自动释放，此处为规范开发，便于内存排查）
    delete m_nameEdit;
    delete m_categoryCbo;
    delete m_priceEdit;
    delete m_descEdit;
    delete m_submitBtn;
    delete m_cancelBtn;
}

void GoodsEditDialog::initUI()
{
    // 窗口基础属性设置
    this->setWindowTitle("编辑物品");
    this->setFixedSize(450, 400); // 固定窗口大小，避免拉伸导致布局混乱
    this->setFont(QFont("微软雅黑", 10)); // 统一全局字体，与项目风格保持一致

    // 1. 物品名称输入框：填充原有名称，添加占位提示
    m_nameEdit = new QLineEdit(this);
    m_nameEdit->setText(m_goodsDetail["goodsName"]);
    m_nameEdit->setFixedSize(300, 35);
    m_nameEdit->setPlaceholderText("请输入物品名称（不能为空）");
    m_nameEdit->setStyleSheet(R"(
        QLineEdit {
            border: 1px solid #BDC3C7;
            border-radius: 4px;
            padding-left: 10px;
            background-color: #F8F9FA;
        }
        QLineEdit:focus {
            border-color: #4CAF50;
            background-color: white;
            outline: none;
        }
    )");

    // 2. 物品分类下拉框：填充原有分类，添加预设选项
    m_categoryCbo = new QComboBox(this);
    m_categoryCbo->addItems({"数码产品", "书籍教材", "生活用品", "运动器材"});
    m_categoryCbo->setCurrentText(m_goodsDetail["category"]);
    m_categoryCbo->setFixedSize(300, 35);
    m_categoryCbo->setStyleSheet(R"(
        QComboBox {
            border: 1px solid #BDC3C7;
            border-radius: 4px;
            padding-left: 10px;
            background-color: #F8F9FA;
        }
        QComboBox:focus {
            border-color: #4CAF50;
            background-color: white;
            outline: none;
        }
    )");

    // 3. 物品价格输入框：填充原有价格，添加正则验证（仅允许整数和两位小数）
    m_priceEdit = new QLineEdit(this);
    m_priceEdit->setText(m_goodsDetail["price"]);
    m_priceEdit->setFixedSize(300, 35);
    m_priceEdit->setPlaceholderText("请输入数字，支持两位小数（不能为空）");
    m_priceEdit->setStyleSheet(m_nameEdit->styleSheet()); // 复用名称输入框样式，保持统一
    // 价格正则表达式：匹配正整数、正小数（最多两位小数）
    QRegularExpression priceRegExp("^[0-9]+(\\.[0-9]{1,2})?$");
    m_priceEdit->setValidator(new QRegularExpressionValidator(priceRegExp, this));

    // 4. 物品描述文本框：填充原有描述，添加占位提示
    m_descEdit = new QTextEdit(this);
    m_descEdit->setText(m_goodsDetail["description"]);
    m_descEdit->setFixedSize(300, 120);
    m_descEdit->setPlaceholderText("请输入物品详细描述（如新旧程度、功能介绍、配件清单等）");
    m_descEdit->setStyleSheet(R"(
        QTextEdit {
            border: 1px solid #BDC3C7;
            border-radius: 4px;
            padding: 10px;
            background-color: #F8F9FA;
        }
        QTextEdit:focus {
            border-color: #4CAF50;
            background-color: white;
            outline: none;
        }
    )");

    // 5. 确认修改按钮：设置样式，绑定点击事件
    m_submitBtn = new QPushButton("确认修改", this);
    m_submitBtn->setFixedSize(100, 35);
    m_submitBtn->setStyleSheet(R"(
        QPushButton {
            background-color: #4CAF50;
            color: white;
            border: none;
            border-radius: 4px;
        }
        QPushButton:hover {
            background-color: #45a049;
        }
        QPushButton:pressed {
            background-color: #3d8b40;
        }
        QPushButton:disabled {
            background-color: #9CCC65;
            color: #EFEFEF;
        }
    )");

    // 6. 取消按钮：设置样式，绑定点击事件
    m_cancelBtn = new QPushButton("取消", this);
    m_cancelBtn->setFixedSize(100, 35);
    m_cancelBtn->setStyleSheet(R"(
        QPushButton {
            background-color: #F5F5F5;
            color: #333;
            border: 1px solid #CCC;
            border-radius: 4px;
        }
        QPushButton:hover {
            background-color: #E0E0E0;
        }
        QPushButton:pressed {
            background-color: #D0D0D0;
        }
    )");

    // 绑定信号槽：按钮点击触发对应业务逻辑
    connect(m_submitBtn, &QPushButton::clicked, this, &GoodsEditDialog::on_submitBtn_clicked);
    connect(m_cancelBtn, &QPushButton::clicked, this, &GoodsEditDialog::on_cancelBtn_clicked);
}

void GoodsEditDialog::initLayout()
{
    // 主布局：垂直布局，管理整个对话框的控件排列
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(18); // 控件之间的垂直间距
    mainLayout->setContentsMargins(40, 30, 40, 30); // 对话框内边距，避免控件贴边

    // 辅助：设置标签固定宽度，确保输入框对齐整齐
    int labelFixedWidth = 80;

    // 1. 物品名称行：水平布局（标签+输入框）
    QHBoxLayout *nameLayout = new QHBoxLayout();
    QLabel *nameLab = new QLabel("物品名称：");
    nameLab->setFixedWidth(labelFixedWidth); // 固定标签宽度，对齐更整齐
    nameLayout->addWidget(nameLab);
    nameLayout->addStretch(); // 标签与输入框之间自动留白
    nameLayout->addWidget(m_nameEdit);
    mainLayout->addLayout(nameLayout);

    // 2. 物品分类行：水平布局（标签+下拉框）
    QHBoxLayout *categoryLayout = new QHBoxLayout();
    QLabel *categoryLab = new QLabel("物品分类：");
    categoryLab->setFixedWidth(labelFixedWidth);
    categoryLayout->addWidget(categoryLab);
    categoryLayout->addStretch();
    categoryLayout->addWidget(m_categoryCbo);
    mainLayout->addLayout(categoryLayout);

    // 3. 物品价格行：水平布局（标签+输入框）
    QHBoxLayout *priceLayout = new QHBoxLayout();
    QLabel *priceLab = new QLabel("物品价格：");
    priceLab->setFixedWidth(labelFixedWidth);
    priceLayout->addWidget(priceLab);
    priceLayout->addStretch();
    priceLayout->addWidget(m_priceEdit);
    mainLayout->addLayout(priceLayout);

    // 4. 物品描述行：垂直布局（标签+文本框）
    QVBoxLayout *descLayout = new QVBoxLayout();
    QLabel *descLab = new QLabel("物品描述：");
    descLab->setFixedWidth(labelFixedWidth);
    descLayout->addWidget(descLab);
    descLayout->addWidget(m_descEdit);
    mainLayout->addLayout(descLayout);

    // 5. 按钮行：水平布局（居中显示两个按钮）
    QHBoxLayout *btnLayout = new QHBoxLayout();
    btnLayout->addStretch(); // 左侧自动留白
    btnLayout->addWidget(m_submitBtn);
    btnLayout->addSpacing(40); // 两个按钮之间的固定间距
    btnLayout->addWidget(m_cancelBtn);
    btnLayout->addStretch(); // 右侧自动留白
    mainLayout->addLayout(btnLayout);

    // 设置对话框的主布局，完成界面构建
    this->setLayout(mainLayout);
}

bool GoodsEditDialog::validateForm()
{
    // 1. 验证物品名称：非空检查
    QString goodsName = m_nameEdit->text().trimmed();
    if (goodsName.isEmpty()) {
        QMessageBox::warning(this, "输入验证失败", "物品名称不能为空，请填写有效名称！");
        m_nameEdit->setFocus(); // 聚焦到空输入框，方便用户直接修改
        return false;
    }

    // 2. 验证物品价格：非空检查（格式由正则验证器保证，此处仅检查是否为空）
    QString goodsPrice = m_priceEdit->text().trimmed();
    if (goodsPrice.isEmpty()) {
        QMessageBox::warning(this, "输入验证失败", "物品价格不能为空，请填写有效金额！");
        m_priceEdit->setFocus(); // 聚焦到空输入框，方便用户直接修改
        return false;
    }

    // 3. 额外验证：价格不能为0（可选，提升业务合理性）
    if (goodsPrice.toDouble() <= 0) {
        QMessageBox::warning(this, "输入验证失败", "物品价格不能为0，请填写合理售价！");
        m_priceEdit->setFocus();
        return false;
    }

    // 所有验证通过
    return true;
}

void GoodsEditDialog::on_submitBtn_clicked()
{
    // 第一步：表单验证，不通过则直接返回
    if (!validateForm()) {
        return;
    }

    // 第二步：禁用提交按钮，避免用户重复点击提交
    m_submitBtn->setEnabled(false);

    // 第三步：整理修改后的物品数据，封装为Map传递给数据库接口
    QMap<QString, QString> newGoodsData;
    newGoodsData["goodsName"] = m_nameEdit->text().trimmed();
    newGoodsData["category"] = m_categoryCbo->currentText();
    newGoodsData["price"] = m_priceEdit->text().trimmed();
    newGoodsData["description"] = m_descEdit->toPlainText().trimmed();

    // 第四步：调用数据库接口，执行物品信息更新操作
    bool updateSuccess = DBHelper::getInstance()->updateGoods(
        m_goodsId,
        m_goodsDetail["sellerId"].toInt(), // 仅物品发布者可修改，传入卖家ID做权限验证
        newGoodsData
        );

    // 第五步：处理更新结果，给出用户提示
    if (updateSuccess) {
        QMessageBox::information(this, "操作成功", "物品信息修改成功！已同步到数据库。");
        this->accept(); // 关闭对话框，返回Accepted状态，通知调用方更新成功
    } else {
        QMessageBox::critical(this, "操作失败", "物品信息修改失败！可能是物品已售或权限不足，请稍后重试。");
        m_submitBtn->setEnabled(true); // 重新启用提交按钮，允许用户再次尝试
    }
}

void GoodsEditDialog::on_cancelBtn_clicked()
{
    // 弹出确认框，防止用户误操作（可选，提升用户体验）
    int ret = QMessageBox::question(this, "确认取消", "是否确定取消本次物品编辑？未保存的修改将丢失。",
                                    QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (ret == QMessageBox::Yes) {
        this->reject(); // 关闭对话框，返回Rejected状态，不保存任何修改
    }
}
