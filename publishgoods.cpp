#include "publishgoods.h"
#include "dbhelper.h"
#include <QMessageBox>
#include <QFont>

// 构造函数：初始化业务数据+界面+布局
PublishGoods::PublishGoods(int sellerId, QWidget *parent)
    : QDialog(parent)
    , m_sellerId(sellerId)
{
    // 基础窗口设置
    this->setWindowTitle("发布二手物品");
    this->setFixedSize(400, 500); // 固定窗口大小，避免拉伸变形
    this->setFont(QFont("微软雅黑", 10)); // 统一字体，符合整体风格

    // 初始化控件+布局
    initUI();
    initLayout();
}

// 析构函数：无需手动释放控件（Qt父子对象机制自动释放）
PublishGoods::~PublishGoods()
{
}

// 私有函数：初始化所有界面控件（纯代码创建，设置属性）
void PublishGoods::initUI()
{
    // 1. 物品名称相关
    m_nameLabel = new QLabel("物品名称：", this);
    m_nameEdit = new QLineEdit(this);
    m_nameEdit->setPlaceholderText("请输入物品名称（必填）");
    m_nameEdit->setClearButtonEnabled(true); // 增加清除按钮，提升体验

    // 2. 物品分类相关
    m_categoryLabel = new QLabel("物品分类：", this);
    m_categoryCbo = new QComboBox(this);
    // 初始化分类列表（和主界面保持一致）
    m_categoryCbo->addItems({"数码产品", "书籍教材", "生活用品", "运动器材"});

    // 3. 物品价格相关
    m_priceLabel = new QLabel("物品价格（元）：", this);
    m_priceEdit = new QLineEdit(this);
    m_priceEdit->setPlaceholderText("请输入数字（如25、49.9，必填）");
    m_priceEdit->setClearButtonEnabled(true);

    // 4. 物品描述相关
    m_descLabel = new QLabel("物品描述：", this);
    m_descEdit = new QTextEdit(this);
    m_descEdit->setPlaceholderText("请输入物品详细描述（可选，如成色、使用时长等）");

    // 5. 按钮相关
    m_confirmBtn = new QPushButton("确认发布", this);
    m_cancelBtn = new QPushButton("取消", this);
    // 按钮样式优化（和主界面按钮风格统一）
    m_confirmBtn->setStyleSheet(R"(
        QPushButton {
            background-color: #4CAF50;
            color: white;
            border: none;
            border-radius: 4px;
            padding: 8px 0;
        }
        QPushButton:hover {
            background-color: #45a049;
        }
    )");
    m_cancelBtn->setStyleSheet(R"(
        QPushButton {
            background-color: #f0f0f0;
            color: #333;
            border: 1px solid #ccc;
            border-radius: 4px;
            padding: 8px 0;
        }
        QPushButton:hover {
            background-color: #e0e0e0;
        }
    )");

    // 绑定信号与槽（替代.ui文件的自动关联）
    connect(m_confirmBtn, &QPushButton::clicked, this, &PublishGoods::on_confirmBtn_clicked);
    connect(m_cancelBtn, &QPushButton::clicked, this, &PublishGoods::on_cancelBtn_clicked);
}

// 私有函数：纯代码布局（核心，替代.ui文件的可视化布局）
void PublishGoods::initLayout()
{
    // 1. 创建主布局（垂直布局，整个对话框的核心布局）
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(15); // 控件之间的间距
    mainLayout->setContentsMargins(30, 30, 30, 30); // 对话框内边距（上下左右）

    // 2. 按钮布局（水平布局，让两个按钮并排显示，更美观）
    QHBoxLayout *btnLayout = new QHBoxLayout();
    btnLayout->setSpacing(20); // 按钮之间的间距
    btnLayout->addWidget(m_confirmBtn);
    btnLayout->addWidget(m_cancelBtn);

    // 3. 依次将控件添加到主布局（从上到下的显示顺序）
    mainLayout->addWidget(m_nameLabel);
    mainLayout->addWidget(m_nameEdit);
    mainLayout->addWidget(m_categoryLabel);
    mainLayout->addWidget(m_categoryCbo);
    mainLayout->addWidget(m_priceLabel);
    mainLayout->addWidget(m_priceEdit);
    mainLayout->addWidget(m_descLabel);
    mainLayout->addWidget(m_descEdit, 1); // 给文本框设置拉伸因子1，占据剩余空间

    // 4. 添加按钮布局（用 spacer 让按钮靠下显示，更美观）
    mainLayout->addSpacerItem(new QSpacerItem(20, 40, QSizePolicy::Minimum, QSizePolicy::Expanding));
    mainLayout->addLayout(btnLayout);

    // 5. 设置对话框的主布局（无需手动设置父子，QDialog::setLayout会自动关联）
    this->setLayout(mainLayout);
}

// 槽函数：确认发布（保留原有业务逻辑，仅修改控件引用为手动声明的成员）
void PublishGoods::on_confirmBtn_clicked()
{
    QString name = m_nameEdit->text().trimmed();
    QString category = m_categoryCbo->currentText();
    QString price = m_priceEdit->text().trimmed();
    QString desc = m_descEdit->toPlainText().trimmed();

    // 输入验证（和原有逻辑一致）
    if (name.isEmpty() || price.isEmpty()) {
        QMessageBox::warning(this, "提示", "物品名称和价格不能为空！");
        return;
    }

    // 插入数据库（保留原有逻辑）
    bool success = DBHelper::getInstance()->insertGoods(m_sellerId, name, category, price, desc);
    if (success) {
        QMessageBox::information(this, "提示", "物品发布成功！");
        this->accept(); // 关闭对话框，返回Accepted状态
    } else {
        QMessageBox::warning(this, "提示", "物品发布失败，请重试！");
    }
}

// 槽函数：取消发布（保留原有逻辑）
void PublishGoods::on_cancelBtn_clicked()
{
    this->reject(); // 关闭对话框，返回Rejected状态
}
