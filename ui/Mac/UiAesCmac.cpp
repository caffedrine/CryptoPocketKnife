#include "UiAesCmac.h"
#include "ui_UiAesCmac.h"

#include <QUtils/QUtils.h>
#include <QWidgets/QWidgetsUtils.h>
#include <QSecurity/Crypto/Mac.h>
#include "src/Utils/CryptoBytes.h"
#include "Utils/WidgetState.h"

namespace
{
    constexpr int AES_CMAC_MAC_SIZE = 16;
}

UiAesCmac::UiAesCmac(QWidget *parent) : QMainWindow(parent), ui(new Ui::UiAesCmac)
{
    ui->setupUi(this);
}

UiAesCmac::~UiAesCmac()
{
    delete ui;
}

void UiAesCmac::on_textEdit_InputData_textChanged()
{
    this->inputBytes = Base::Utils::ByteArrays::RawHexStrToQByteArr(this->ui->textEdit_InputData->toPlainText());
    this->ui->label_Input->setText( QString("Input (%1 bytes)").arg(this->inputBytes.length()) );
}

void UiAesCmac::on_lineEdit_Mac_textChanged()
{
    this->mac = Base::Utils::ByteArrays::RawHexStrToQByteArr(this->ui->lineEdit_Mac->text());
    this->ui->label_Mac->setText( QString("MAC (%1 bytes)").arg(this->mac.length()) );
}

void UiAesCmac::on_lineEdit_Key_textChanged()
{
    this->key = Base::Utils::ByteArrays::RawHexStrToQByteArr(this->ui->lineEdit_Key->text());
    this->ui->label_Key->setText( QString("KEY (%1 bytes)").arg(this->key.length()) );
}



// Shows the result of checking a tag
static void ShowCheckResult(Base::Crypto::Status status)
{
    if( status == Base::Crypto::Status::Ok )
        Base::Utils::Widgets::MsgBoxPopup("MAC Result", "MAC is OK");
    else if( status == Base::Crypto::Status::AuthenticationFailed )
        Base::Utils::Widgets::AlertPopup("MAC Result", QString("MAC is NOT ok."));
    else
        Base::Utils::Widgets::AlertPopup("Calculation failed", "MAC verification failed: " + CryptoBytes::ErrorText(status));
}

void UiAesCmac::on_pushButton_CalcMac_clicked()
{
    if( !this->CheckPreconditions() )
        return;

    const Base::Crypto::Result<Base::Crypto::Bytes> result = Base::Crypto::Mac::Of(Base::Crypto::MacSpec::Cmac(),
            CryptoBytes::View(this->key), CryptoBytes::View(this->inputBytes));
    if( result )
        this->ui->lineEdit_Mac->setText( CryptoBytes::ToQByteArray(result.Value()).toHex(' ') );
    else
        Base::Utils::Widgets::AlertPopup("Calculation failed", "MAC generation failed: " + CryptoBytes::ErrorText(result.Error()));
}

void UiAesCmac::on_pushButton_VerifyMac_clicked()
{
    if( !this->CheckPreconditions() )
        return;

    if( this->mac.length() != AES_CMAC_MAC_SIZE )
    {
        Base::Utils::Widgets::AlertPopup("Invalid mac length", QString("AES-CMAC MAC length must be %1 bytes").arg(AES_CMAC_MAC_SIZE));
        return;
    }

    ShowCheckResult( Base::Crypto::Mac::Check(Base::Crypto::MacSpec::Cmac(), CryptoBytes::View(this->key),
                                              CryptoBytes::View(this->inputBytes), CryptoBytes::View(this->mac)) );
}

bool UiAesCmac::CheckPreconditions()
{
    // The mode list: AES-128, AES-256
    static const int keySizes[] = {16, 32};
    const int aesVersion = this->ui->comboBox_Mode->currentIndex();
    if( (aesVersion < 0) || (aesVersion > 1) )
    {
        Base::Utils::Widgets::AlertPopup("Invalid aes algo", "Invalid algo");
        return false;
    }
    if( this->key.length() != keySizes[aesVersion] )
    {
        Base::Utils::Widgets::AlertPopup("Invalid key length", QString("AES%1-CMAC Key length must be %2 bytes").arg(keySizes[aesVersion] * 8).arg(keySizes[aesVersion]));
        return false;
    }

    return true;
}

SerializedObject UiAesCmac::SaveObjectState()
{
    return WidgetState::SaveObject(this);
}

bool UiAesCmac::RestoreObjectState(const SerializedObject &previousState)
{
    return WidgetState::RestoreObject(this, previousState);
}
