#ifndef CRYPTOPOCKETKNIFE_UIHASHES_H
#define CRYPTOPOCKETKNIFE_UIHASHES_H

#include <QWidget>
#include <QUtils/QSerializableObject.h>

QT_BEGIN_NAMESPACE
namespace Ui
{
    class UiHashes;
}
QT_END_NAMESPACE

class UiHashes: public QWidget, public QSerializableObject
{
Q_OBJECT

public:
    explicit UiHashes(QWidget *parent = nullptr);
    ~UiHashes() override;

    // The tool in the workspace: what the user entered, see WidgetState
    SerializedObject SaveObjectState() override;
    bool RestoreObjectState(const SerializedObject &previousState) override;
    void setCurrentIndex(int idx) {};

private:
    Ui::UiHashes *ui;

private slots:
    void on_textBrowser_SHA2_InputBytes_textChanged();
    void on_textBrowser_SHA1_InputBytes_textChanged();
    void on_textBrowser_MD5_InputBytes_textChanged();
    void on_textBrowser_SHA3_InputBytes_textChanged();
    void on_textBrowser_BLAKE2_InputBytes_textChanged();
    void on_textBrowser_KECCAK_InputBytes_textChanged();
};


#endif //CRYPTOPOCKETKNIFE_UIHASHES_H
