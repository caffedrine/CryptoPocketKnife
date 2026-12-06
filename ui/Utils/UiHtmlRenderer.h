#ifndef CRYPTOPOCKETKNIFE_UIHTMLRENDERER_H
#define CRYPTOPOCKETKNIFE_UIHTMLRENDERER_H

#include <QWidget>
#include <QUtils/QSerializableObject.h>
#include <QDataStructures/QDomModel.h>

QT_BEGIN_NAMESPACE
namespace Ui
{
    class UiHtmlRenderer;
}
QT_END_NAMESPACE

class UiHtmlRenderer: public QWidget, public QSerializableObject
{
Q_OBJECT

public:
    explicit UiHtmlRenderer(QWidget *parent = nullptr, QString html_content = "");
    ~UiHtmlRenderer() override;

    // The tool in the workspace: what the user entered, see WidgetState
    SerializedObject SaveObjectState() override;
    bool RestoreObjectState(const SerializedObject &previousState) override;

protected slots:
    void on_plainTextEdit_textChanged();

private:
    Ui::UiHtmlRenderer *ui;
    QDomModel *model = nullptr;
};


#endif //CRYPTOPOCKETKNIFE_UIHTMLRENDERER_H
