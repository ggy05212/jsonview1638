#ifndef DROPAREAWIDGET_H
#define DROPAREAWIDGET_H

#include <QWidget>
#include <QTreeWidget>
#include <QMenu>
#include <QLineEdit>
#include <QLabel>
#include <QPushButton>
#include "DataManager.h"

enum UndoType { Drop, Delete, EditValue };
struct UndoAction {
    UndoType type;
    QString parentPath;
    int index = -1;
    QStringList texts;
    QString oldValue;
    QString newValue;
};

class DropAreaWidget : public QWidget
{
    Q_OBJECT
public:
    explicit DropAreaWidget(QWidget *parent = nullptr);

public slots:
    void saveDropState(const QStringList&, QTreeWidgetItem*, int);

protected:
    bool eventFilter(QObject*, QEvent*) override;

private slots:
    void saveNodeValue();
    void deleteSelectedNode();
    void undoLastAction();

private:
    QString getItemPath(QTreeWidgetItem* item);
    QTreeWidgetItem* getItemByPath(const QString& path);
    void saveDeleteState(QTreeWidgetItem*);
    void saveEditState(QTreeWidgetItem*, const QString&, const QString&);

    QTreeWidget* m_tree;
    QLabel* m_nodeNameLabel;
    QLineEdit* m_valueEdit;
    QPushButton* m_saveBtn;
    QMenu* m_menu;
    QList<UndoAction> m_undoStack;
};

#endif // DROPAREAWIDGET_H
