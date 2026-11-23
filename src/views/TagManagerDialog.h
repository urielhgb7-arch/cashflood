/**
 * @file TagManagerDialog.h
 * @brief Dialogue de gestion des étiquettes colorées (B4).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_VIEWS_TAGMANAGERDIALOG_H
#define CASHFLOOD_VIEWS_TAGMANAGERDIALOG_H

#include <QDialog>

class AppContext;
class QLineEdit;
class QListView;
class QPushButton;
class TagListModel;

class TagManagerDialog : public QDialog
{
    Q_OBJECT

public:
    explicit TagManagerDialog(AppContext &context, QWidget *parent = nullptr);

private slots:
    void onAdd();
    void onDelete();

private:
    AppContext &m_context;
    TagListModel *m_model = nullptr;
    QListView *m_listView = nullptr;
    QLineEdit *m_nameEdit = nullptr;
    QPushButton *m_colorBtn = nullptr;
    QString m_color = QStringLiteral("#2563EB");
};

#endif // CASHFLOOD_VIEWS_TAGMANAGERDIALOG_H
