#include "dropareawidget.h"
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QLabel>
#include <QMimeData>
#include <QDataStream>
#include <QMessageBox>
#include <QKeyEvent>
#include <QFrame>
#include <QApplication>

// 匿名命名空间：内部工具类与函数，外部不可访问
namespace {

/**
 * @brief 从拖拽数据流中递归读取节点路径，创建界面节点
 * @param ds 拖拽传入的数据流
 * @return 构建好的界面树节点
 * 注意：只构建UI节点，真实数据存在 DataManager 中
 */
static QTreeWidgetItem* readPathItem(QDataStream& ds) {
    QString path;  // 节点完整路径 如：data/byt/code
    int cnt;       // 子节点数量
    ds >> path >> cnt;

    auto item = new QTreeWidgetItem;
    // 取路径最后一段作为节点显示名称
    QString name = path.split('/').last();
    item->setText(0, name);   // 第0列：节点名
    item->setText(1, "");    // 第1列：值（初始空）

    // 递归创建子节点
    for (int i = 0; i < cnt; ++i) {
        item->addChild(readPathItem(ds));
    }
    return item;
}

/**
 * @brief 自定义接收拖放的树控件
 * 功能：只接收拖入，不允许拖出，专门用于右侧拖放区域
 */
class DropTree : public QTreeWidget {
public:
    explicit DropTree(QWidget* p = nullptr) : QTreeWidget(p) {
        setAcceptDrops(true);               // 允许接收拖放
        setDropIndicatorShown(true);        // 显示插入位置提示线
        setDragDropMode(QAbstractItemView::DropOnly);  // 只接收，不拖出
    }

protected:
    // 接收拖放数据
    bool dropMimeData(QTreeWidgetItem* parent, int idx, const QMimeData* data, Qt::DropAction action) override;
    // 声明支持的拖放数据类型
    QStringList mimeTypes() const override;
};

/**
 * @brief 接收拖放数据的核心实现
 * @param parent 要插入到的父节点
 * @param idx 插入位置索引
 * @param data 拖放携带的数据（只含路径）
 * @return 处理成功返回true
 */
bool DropTree::dropMimeData(QTreeWidgetItem* parent, int idx, const QMimeData* data, Qt::DropAction action) {
    Q_UNUSED(action);
    // 只识别我们自定义的拖放格式
    if (!data->hasFormat("application/x-treewidget-items"))
        return false;

    // 读取数据流
    QByteArray ba = data->data("application/x-treewidget-items");
    QDataStream ds(ba);
    quint8 ver;    // 版本号
    ds >> ver;
    int count;     // 拖放的节点数量
    ds >> count;

    QStringList texts;
    int pos = idx;

    // 逐个创建节点
    for (int i = 0; i < count; ++i) {
        auto item = readPathItem(ds);
        texts << item->text(0);

        // 插入到对应位置
        if (parent)
            parent->insertChild(pos++, item);
        else
            insertTopLevelItem(pos++, item);
    }

    // 通知主界面保存撤销记录
    auto owner = qobject_cast<DropAreaWidget*>(parentWidget());
    if (owner) {
        owner->saveDropState(texts, parent, idx);
    }

    return true;
}

/**
 * @brief 返回支持的拖放MIME类型（与发送端一致）
 */
QStringList DropTree::mimeTypes() const {
    return {"application/x-treewidget-items"};
}

} // namespace

// ============================================================
// 以下是 DropAreaWidget 主界面实现
// ============================================================

/**
 * @brief 构造函数：初始化拖放区域界面、布局、信号槽
 */
DropAreaWidget::DropAreaWidget(QWidget *parent) : QWidget(parent) {
    // 设置样式：虚线边框 + 淡灰色背景
    setStyleSheet(R"(
        DropAreaWidget { border:2px dashed #666; background:#f8f8f8; }
    )");

    // 主布局：左右结构
    QHBoxLayout* mainLayout = new QHBoxLayout(this);
    mainLayout->setContentsMargins(20,20,20,20);
    mainLayout->setSpacing(15);

    // ==================== 左侧：拖放树区域 ====================
    QVBoxLayout* dropLayout = new QVBoxLayout;
    dropLayout->addWidget(new QLabel("拖放区域（节点 | 值）", this));

    // 创建接收拖放的树（2列：节点名、值）
    m_tree = new DropTree(this);
    m_tree->setColumnCount(2);
    m_tree->setHeaderLabels({"节点","值"});
    m_tree->setSelectionMode(QAbstractItemView::ExtendedSelection); // 支持多选
    dropLayout->addWidget(m_tree);
    mainLayout->addLayout(dropLayout,7);  // 占比70%宽度

    // ==================== 右侧：值编辑区域 ====================
    QVBoxLayout* valueLayout = new QVBoxLayout;
    valueLayout->addWidget(new QLabel("<b>节点值设置</b>", this));

    // 水平分隔线
    QFrame* line = new QFrame;
    line->setFrameShape(QFrame::HLine);
    valueLayout->addWidget(line);

    // 当前选中节点名称显示
    valueLayout->addWidget(new QLabel("当前节点：", this));
    m_nodeNameLabel = new QLabel("未选中节点", this);
    valueLayout->addWidget(m_nodeNameLabel);

    // 值编辑输入框
    valueLayout->addWidget(new QLabel("设置值：", this));
    m_valueEdit = new QLineEdit(this);
    valueLayout->addWidget(m_valueEdit);

    // 保存按钮
    m_saveBtn = new QPushButton("保存值", this);
    valueLayout->addWidget(m_saveBtn);
    valueLayout->addStretch(); // 底部占位弹簧
    mainLayout->addLayout(valueLayout,3); // 占比30%宽度

    // ==================== 右键菜单 ====================
    m_menu = new QMenu(this);
    QAction* del = new QAction("删除节点", this);
    connect(del, &QAction::triggered, this, &DropAreaWidget::deleteSelectedNode);
    m_menu->addAction(del);

    // 右键菜单触发
    m_tree->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(m_tree, &QTreeWidget::customContextMenuRequested, [this](QPoint p) {
        auto item = m_tree->itemAt(p);
        if (!item) return;

        // 选中当前节点并同步显示到编辑区
        m_tree->setCurrentItem(item);
        m_nodeNameLabel->setText(item->text(0));
        m_valueEdit->setText(item->text(1));
        m_menu->exec(m_tree->mapToGlobal(p)); // 弹出菜单
    });

    // 点击节点时同步显示名称和值
    connect(m_tree, &QTreeWidget::itemClicked, [this](QTreeWidgetItem* item) {
        if (!item) return;
        m_nodeNameLabel->setText(item->text(0));
        m_valueEdit->setText(item->text(1));
    });

    // 保存按钮 → 保存节点值
    connect(m_saveBtn, &QPushButton::clicked, this, &DropAreaWidget::saveNodeValue);

    // 安装全局事件过滤器，监听 Ctrl+Z 撤销快捷键
    qApp->installEventFilter(this);
}

/**
 * @brief 全局事件过滤器：捕获 Ctrl+Z 执行撤销
 */
bool DropAreaWidget::eventFilter(QObject* w, QEvent* e) {
    if (e->type() == QEvent::KeyPress) {
        QKeyEvent* ke = static_cast<QKeyEvent*>(e);
        if (ke->matches(QKeySequence::Undo)) { // 匹配系统撤销快捷键
            undoLastAction();
            return true;
        }
    }
    return QWidget::eventFilter(w,e);
}

/**
 * @brief 保存编辑框中的值到当前选中节点
 * 同时将数据同步到 DataManager（数据与界面分离）
 */
void DropAreaWidget::saveNodeValue() {
    auto item = m_tree->currentItem();
    if (!item) {
        QMessageBox::warning(this,"","请先选中节点！");
        return;
    }

    QString oldVal = item->text(1);
    QString newVal = m_valueEdit->text().trimmed();

    // 值未变化，无需保存
    if (oldVal == newVal) return;

    // 记录撤销操作
    saveEditState(item, oldVal, newVal);
    // 更新界面显示
    item->setText(1, newVal);
}

/**
 * @brief 删除当前选中的节点
 * 同时从 DataManager 中删除对应的数据
 */
void DropAreaWidget::deleteSelectedNode() {
    auto item = m_tree->currentItem();
    if (!item) return;

    // 确认删除
    if (QMessageBox::question(this,"","确认删除？") != QMessageBox::Yes)
        return;

    // 获取节点路径，从数据管理器删除对应数据
    QString path = getItemPath(item);
    DataManager::instance()->removeByPath(path);

    // 记录撤销并删除界面节点
    saveDeleteState(item);
    delete item;

    // 清空编辑区
    m_nodeNameLabel->setText("未选中节点");
    m_valueEdit->clear();
}

/**
 * @brief 撤销最近一步操作（支持拖放、删除、编辑）
 */
void DropAreaWidget::undoLastAction() {
    if (m_undoStack.isEmpty()) {
        QMessageBox::information(this,"","无操作可撤销");
        return;
    }

    // 取出最后一步操作并出栈
    auto act = m_undoStack.last();
    m_undoStack.pop_back();

    if (act.type == Drop) {
        // 撤销拖放：删除拖入的节点
        auto parent = getItemByPath(act.parentPath);
        for (int i=0;i<act.texts.size();++i) {
            if (parent)
                delete parent->takeChild(act.index+i);
            else
                delete m_tree->takeTopLevelItem(act.index+i);
        }
    }
    else if (act.type == Delete) {
        // 撤销删除：恢复节点
        auto parent = getItemByPath(act.parentPath);
        auto item = new QTreeWidgetItem;
        item->setText(0, act.texts[0]);
        if (parent)
            parent->insertChild(act.index, item);
        else
            m_tree->insertTopLevelItem(act.index, item);
    }
    else if (act.type == EditValue) {
        // 撤销编辑：恢复旧值
        auto item = getItemByPath(act.parentPath);
        if (item) {
            item->setText(1, act.oldValue);
            m_valueEdit->setText(act.oldValue);
        }
    }
}

/**
 * @brief 获取节点的完整路径（用于唯一标识数据）
 * 例如：data/byt/code
 */
QString DropAreaWidget::getItemPath(QTreeWidgetItem* item) {
    if (!item) return "";
    QString path = item->text(0);
    while (item->parent()) {
        item = item->parent();
        path = item->text(0) + "/" + path;
    }
    return path;
}

/**
 * @brief 根据路径字符串反向查找树节点
 */
QTreeWidgetItem* DropAreaWidget::getItemByPath(const QString& path) {
    if (path.isEmpty()) return nullptr;
    auto parts = path.split('/');
    QTreeWidgetItem* cur = nullptr;

    // 查找顶层节点
    for (int i=0;i<m_tree->topLevelItemCount();++i) {
        if (m_tree->topLevelItem(i)->text(0) == parts[0]) {
            cur = m_tree->topLevelItem(i);
            break;
        }
    }
    if (!cur) return nullptr;

    // 逐层查找子节点
    for (int i=1;i<parts.size();++i) {
        bool ok = false;
        for (int k=0;k<cur->childCount();++k) {
            if (cur->child(k)->text(0) == parts[i]) {
                cur = cur->child(k);
                ok = true;
                break;
            }
        }
        if (!ok) return nullptr;
    }
    return cur;
}

/**
 * @brief 保存拖放操作，用于撤销
 */
void DropAreaWidget::saveDropState(const QStringList& t, QTreeWidgetItem* p, int i) {
    UndoAction act;
    act.type = Drop;
    act.texts = t;
    act.parentPath = getItemPath(p);
    act.index = i;
    m_undoStack.append(act);
}

/**
 * @brief 保存删除操作，用于撤销
 */
void DropAreaWidget::saveDeleteState(QTreeWidgetItem* item) {
    UndoAction act;
    act.type = Delete;
    act.texts << item->text(0);
    act.parentPath = getItemPath(item->parent());
    act.index = item->parent() ? item->parent()->indexOfChild(item)
                              : m_tree->indexOfTopLevelItem(item);
    m_undoStack.append(act);
}

/**
 * @brief 保存值编辑操作，用于撤销
 */
void DropAreaWidget::saveEditState(QTreeWidgetItem* item, const QString& o, const QString& n) {
    UndoAction act;
    act.type = EditValue;
    act.parentPath = getItemPath(item);
    act.oldValue = o;
    act.newValue = n;
    m_undoStack.append(act);
}
