#ifndef CRYPTOPOCKETKNIFE_UIXMLTREE_H
#define CRYPTOPOCKETKNIFE_UIXMLTREE_H

#include <QWidget>
#include <QUtils/QSerializableObject.h>
#include <QDataStructures/QDomModel.h>

QT_BEGIN_NAMESPACE
namespace Ui
{
    class UiXmlTree;
}
QT_END_NAMESPACE

class UiXmlTree: public QWidget, public QSerializableObject
{
Q_OBJECT

public:
    explicit UiXmlTree(QWidget *parent = nullptr, QString dom_data = "");
    ~UiXmlTree() override;

    // The tool in the workspace: what the user entered, see WidgetState
    SerializedObject SaveObjectState() override;
    bool RestoreObjectState(const SerializedObject &previousState) override;

protected slots:
    void on_plainTextEdit_textChanged();

private:
    Ui::UiXmlTree *ui;
    QDomModel *model = nullptr;
};


#endif //CRYPTOPOCKETKNIFE_UIXMLTREE_H
