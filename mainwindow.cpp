#include "mainwindow.h"
#include "dbhelper.h"
#include "maininterface.h" // 引入主界面头文件
#include <QMessageBox>
#include <QFont>
#include <QGraphicsDropShadowEffect>
#include <QFormLayout>
#include <QLinearGradient>
#include <QPainter>

// 自定义标题标签（实现渐变色文字，适配浅色主题：修改渐变色为深绿系）
class GradientLabel : public QLabel {
public:
    GradientLabel(const QString &text, QWidget *parent = nullptr) : QLabel(text, parent) {}
protected:
    void paintEvent(QPaintEvent *event) override {
        Q_UNUSED(event);
        QPainter painter(this);
        // 【修改1】文字渐变色（深绿→更深绿，适配浅色背景，更醒目）
        QLinearGradient gradient(0, 0, width(), 0);
        gradient.setColorAt(0, QColor(40, 160, 40));
        gradient.setColorAt(1, QColor(20, 120, 20));
        painter.setPen(QPen(gradient, 0));
        painter.setFont(font());
        painter.drawText(rect(), alignment(), text());
    }
};

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    // 1. 主窗口设置：【修改2】浅色背景（浅灰，替代极深灰，适配系统浅色模式）
    this->setWindowTitle("校园二手物品交易系统 - 登录");
    this->setFixedSize(500, 380);
    this->setStyleSheet("background-color: #F8F9FA;");

    // 初始化数据库
    DBHelper::getInstance()->openDatabase();

    // 初始化界面+布局
    initUI();
    initLayout();
}

MainWindow::~MainWindow()
{
    // 析构时：关闭所有已打开的独立主界面窗口，避免内存泄漏
    foreach (MainInterface *wnd, m_mainWndList) {
        if (wnd && wnd->isVisible()) {
            wnd->close();
        }
    }
    m_mainWndList.clear();
}

void MainWindow::initUI()
{
    // 中心容器
    m_centralWidget = new QWidget(this);
    this->setCentralWidget(m_centralWidget);

    // 2. 登录卡片容器（核心：区分层次）
    m_loginCard = new QWidget(this);
    m_loginCard->setFixedSize(420, 300);
    m_loginCard->setStyleSheet(R"(
        QWidget {
            background-color: #FFFFFF;
            border-radius: 12px;
            border: 1px solid #E0E0E0;
        }
    )");
    QGraphicsDropShadowEffect *cardShadow = new QGraphicsDropShadowEffect(this);
    cardShadow->setColor(QColor(0,0,0, 50));
    cardShadow->setBlurRadius(10);
    cardShadow->setOffset(0, 3);
    m_loginCard->setGraphicsEffect(cardShadow);

    // 3. 标题：自定义渐变色标签【修改：去掉标题边框】
    m_titleLabel = new GradientLabel("校园二手物品交易系统", this);
    QFont titleFont = m_titleLabel->font();
    titleFont.setPointSize(20);
    titleFont.setBold(true);
    m_titleLabel->setFont(titleFont);
    m_titleLabel->setAlignment(Qt::AlignCenter);
    // 标题去掉边框（核心设置）
    m_titleLabel->setStyleSheet("border: none;");

    // 4. 学号/密码控件：细化样式
    m_studentIdLabel = new QLabel("学号：", this);
    m_studentIdLabel->setStyleSheet("color: #222222; font-size: 14px; font-weight: bold; border: none;");

    m_studentIdEdit = new QLineEdit(this);
    m_studentIdEdit->setPlaceholderText("请输入8位数字");
    m_studentIdEdit->setFixedSize(280, 42);
    // 【修改：输入框添加边框（恢复边框）】
    m_studentIdEdit->setStyleSheet(R"(
        QLineEdit {
            background-color: #F5F5F5;
            color: #333333;
            border: 1px solid #5CB85C; /* 输入框显示边框 */
            border-radius: 8px;
            padding-left: 15px;
            font-size: 13px;
        }
        QLineEdit:focus {
            border: 2px solid #81C784; /* 聚焦时边框加粗 */
            background-color: #FFFFFF;
            outline: none;
        }
        QLineEdit::placeholder {
            color: #999999;
        }
    )");

    m_passwordLabel = new QLabel("密码：", this);
    m_passwordLabel->setStyleSheet("color: #222222; font-size: 14px; font-weight: bold; border: none;");

    m_passwordEdit = new QLineEdit(this);
    m_passwordEdit->setPlaceholderText("请输入数字");
    m_passwordEdit->setEchoMode(QLineEdit::Password);
    m_passwordEdit->setFixedSize(280, 42);
    m_passwordEdit->setStyleSheet(m_studentIdEdit->styleSheet());

    // 5. 登录按钮：保持原样式
    m_loginBtn = new QPushButton("登录", this);
    m_loginBtn->setFixedSize(200, 45);
    m_loginBtn->setStyleSheet(R"(
        QPushButton {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #81C784, stop:1 #4CAF50);
            color: white;
            border: none;
            border-radius: 10px;
            font-size: 15px;
            font-weight: bold;
        }
        QPushButton:hover {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #A5D6A7, stop:1 #81C784);
        }
        QPushButton:pressed {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #4CAF50, stop:1 #388E3C);
        }
    )");
    QGraphicsDropShadowEffect *btnShadow = new QGraphicsDropShadowEffect(this);
    btnShadow->setColor(QColor(0,0,0, 60));
    btnShadow->setBlurRadius(6);
    btnShadow->setOffset(0, 3);
    m_loginBtn->setGraphicsEffect(btnShadow);

    // 绑定信号槽
    connect(m_loginBtn, &QPushButton::clicked, this, &MainWindow::on_loginBtn_clicked);
}

void MainWindow::initLayout()
{
    // 表单布局：标签+输入框（布局逻辑不变，无需修改）
    QFormLayout *formLayout = new QFormLayout();
    formLayout->setSpacing(12);
    formLayout->setLabelAlignment(Qt::AlignRight);
    formLayout->setFieldGrowthPolicy(QFormLayout::FieldsStayAtSizeHint);
    formLayout->addRow(m_studentIdLabel, m_studentIdEdit);
    formLayout->addRow(m_passwordLabel, m_passwordEdit);

    // 卡片内布局：标题+表单+按钮（布局逻辑不变，无需修改）
    QVBoxLayout *cardLayout = new QVBoxLayout(m_loginCard);
    cardLayout->setSpacing(25);
    cardLayout->setContentsMargins(40, 30, 40, 30);
    cardLayout->addWidget(m_titleLabel);
    cardLayout->addLayout(formLayout);
    cardLayout->addWidget(m_loginBtn, 0, Qt::AlignCenter);

    // 主布局：居中卡片（布局逻辑不变，无需修改）
    QVBoxLayout *mainLayout = new QVBoxLayout(m_centralWidget);
    mainLayout->addWidget(m_loginCard, 0, Qt::AlignCenter);
}

void MainWindow::on_loginBtn_clicked()
{
    QString studentId = m_studentIdEdit->text().trimmed();
    QString password = m_passwordEdit->text().trimmed();

    if (studentId.isEmpty() || password.isEmpty()) {
        QMessageBox::warning(this, "提示", "学号和密码不能为空！");
        return;
    }

    int userId = DBHelper::getInstance()->userLogin(studentId, password);
    if (userId == -1) {
        QMessageBox::warning(this, "提示", "学号或密码错误！");
        return;
    }

    // 【核心修改1】：新建独立主界面窗口，父对象设为nullptr（不依赖登录窗口，独立顶级窗口）
    MainInterface *newMainWnd = new MainInterface(userId, nullptr);
    if (newMainWnd) {
        // 核心：窗口关闭时自动销毁自身，避免内存泄漏（多窗口必备）
        newMainWnd->setAttribute(Qt::WA_DeleteOnClose);
        // 优化：窗口标题显示当前登录学号，方便区分多个用户窗口
        newMainWnd->setWindowTitle(QString("用户%1 - 校园二手物品交易系统").arg(studentId));
        // 非模态显示主界面（独立存在，不阻塞登录窗口）
        newMainWnd->show();

        // 【核心修改2】：将新窗口加入管理列表，用于后续统一销毁
        m_mainWndList.append(newMainWnd);
        // 绑定信号：主界面窗口关闭时，自动从列表中移除（避免野指针）
        connect(newMainWnd, &MainInterface::destroyed, this, [=]() {
            m_mainWndList.removeOne(newMainWnd);
        });

        // 【核心修改3】：重置登录窗口，不隐藏，允许再次登录其他用户
        m_studentIdEdit->clear();
        m_passwordEdit->clear();
        m_studentIdEdit->setFocus(); // 聚焦学号输入框，提升操作体验

        // 提示登录成功，告知用户已打开新窗口
        QMessageBox::information(this, "成功", QString("用户%1登录成功，已打开独立操作窗口！").arg(studentId));
    }

    // 【移除原有逻辑】：不再隐藏登录窗口，不再使用单个主界面成员变量
    // 原代码：m_mainInterface = new MainInterface(userId, this);
    // 原代码：m_mainInterface->show();
    // 原代码：this->hide();
}
