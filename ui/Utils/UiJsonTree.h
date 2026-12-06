#ifndef CRYPTOPOCKETKNIFE_UIJSONTREE_H
#define CRYPTOPOCKETKNIFE_UIJSONTREE_H

#include <QWidget>
#include <QUtils/QSerializableObject.h>
#include <QJsonModel/QJsonModel.h>

QT_BEGIN_NAMESPACE
namespace Ui
{
    class UiJsonTree;
}
QT_END_NAMESPACE

class UiJsonTree: public QWidget, public QSerializableObject
{
Q_OBJECT

public:
    explicit UiJsonTree(QWidget *parent = nullptr, QString RawJson = "");
    ~UiJsonTree() override;

    // The tool in the workspace: what the user entered, see WidgetState
    SerializedObject SaveObjectState() override;
    bool RestoreObjectState(const SerializedObject &previousState) override;

protected slots:
    void on_plainTextEdit_textChanged();

private:
    Ui::UiJsonTree *ui;
    QJsonModel *model = nullptr;
};


#endif //CRYPTOPOCKETKNIFE_UIJSONTREE_H
