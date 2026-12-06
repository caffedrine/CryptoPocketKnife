#ifndef CRYPTOPOCKETKNIFE_UIKEXSECP_H
#define CRYPTOPOCKETKNIFE_UIKEXSECP_H

#include <QWidget>
#include <QUtils/QSerializableObject.h>


QT_BEGIN_NAMESPACE
namespace Ui
{
    class UiKexSecp;
}
QT_END_NAMESPACE

class UiKexSecp: public QWidget, public QSerializableObject
{
Q_OBJECT

public:
    explicit UiKexSecp(QWidget *parent = nullptr);

    ~UiKexSecp() override;

    // The tool in the workspace: what the user entered, see WidgetState
    SerializedObject SaveObjectState() override;
    bool RestoreObjectState(const SerializedObject &previousState) override;

private:
    Ui::UiKexSecp *ui;
    void Status_EndWithError(QString err_msg);
    void Status_EndWithSuccess(QString err_msg);
    void Status_Clear();

private slots:
    void on_pushButton_GenerateEphemeralKeys_clicked();
    void on_pushButton_CalculateSharedSecret_clicked();
    void on_pushButton_Clear_clicked();
};


#endif //CRYPTOPOCKETKNIFE_UIKEXSECP_H
