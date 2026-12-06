#ifndef CRYPTOPOCKETKNIFE_UIDSASECP_H
#define CRYPTOPOCKETKNIFE_UIDSASECP_H

#include <QWidget>
#include <QUtils/QSerializableObject.h>
#include <optional>
#include <QSecurity/Crypto/Common/Algorithms.h>
#include <QSecurity/Crypto/Signature.h>

QT_BEGIN_NAMESPACE
namespace Ui { class UiDsaSECP; }
QT_END_NAMESPACE

struct UiDsaSecp_CurrAlgo
{
    UiDsaSecp_CurrAlgo() = default;
    UiDsaSecp_CurrAlgo(QString name, quint32 privKeySizeBytes, quint32 pubKeySizeBytes, Base::Crypto::EllipticCurve curve) :
            name(std::move(name)), privKeySizeBytes(privKeySizeBytes), pubKeySizeBytes(pubKeySizeBytes), curve(curve) {};

    QString name = "";
    quint32 privKeySizeBytes = 0;
    quint32 pubKeySizeBytes = 0;
    Base::Crypto::EllipticCurve curve = Base::Crypto::EllipticCurve::None;
};

class UiDsaSECP: public QWidget, public QSerializableObject
{
Q_OBJECT

public:
    explicit UiDsaSECP(QWidget *parent = nullptr);
    ~UiDsaSECP() override;

    // The tool in the workspace: what the user entered, see WidgetState
    SerializedObject SaveObjectState() override;
    bool RestoreObjectState(const SerializedObject &previousState) override;

private slots:
    void on_textEdit_privateKey_textChanged(const QString &arg1);
    void on_textEdit_publicKey_textChanged(const QString &arg1);
    void on_textEdit_Signature_textChanged(const QString &arg1);
    void on_textEdit_Message_textChanged();

    void on_pushButton_GenerateKeysPair_clicked();
    void on_pushButton_Clear_clicked();
    void on_pushButton_CalculateSignature_clicked();
    void on_pushButton_VerifySignature_clicked();
    void on_comboBox_AlgoName_currentTextChanged();

private:
    // The signature spec for the selected prehash; empty (after telling the user) when the message does not fit it
    std::optional<Base::Crypto::SignatureSpec> CurrentSpec(qsizetype messageSize, const QString &action) const;

    Ui::UiDsaSECP *ui;
    UiDsaSecp_CurrAlgo currAlgo;
};


#endif //CRYPTOPOCKETKNIFE_UIDSASECP_H
