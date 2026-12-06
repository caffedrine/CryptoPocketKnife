#ifndef CRYPTOPOCKETKNIFE_UIAEAESGCM_H
#define CRYPTOPOCKETKNIFE_UIAEAESGCM_H

#include <QMainWindow>
#include <QUtils/QSerializableObject.h>


QT_BEGIN_NAMESPACE
namespace Ui {
class UiAeAesGcm;
}
QT_END_NAMESPACE

class UiAeAesGcm: public QMainWindow, public QSerializableObject
{
Q_OBJECT

public:
    explicit UiAeAesGcm(QWidget *parent = nullptr);
    ~UiAeAesGcm() override;

    // The tool in the workspace: what the user entered, see WidgetState
    SerializedObject SaveObjectState() override;
    bool RestoreObjectState(const SerializedObject &previousState) override;

public slots:
    void on_textEdit_InputDataEncDec_textChanged();
    void on_textEdit_InputDataAuth_textChanged();
    void on_textEdit_OutputData_textChanged();
    void on_lineEdit_Mac_textChanged();
    void on_lineEdit_Key_textChanged();
    void on_lineEdit_IV_textChanged();
    void on_pushButton_Encrypt_clicked();
    void on_pushButton_Decrypt_clicked();

private:
    Ui::UiAeAesGcm *ui;

    QByteArray inputEncDecBytes, inputAuthBytes, outputBytes, mac, key, iv;

    bool CheckPreconditions();
};


#endif //CRYPTOPOCKETKNIFE_UIAEAESGCM_H
