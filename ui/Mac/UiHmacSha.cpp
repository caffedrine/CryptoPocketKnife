#include "UiHmacSha.h"
#include "ui_UiHmacSha.h"

#include <QUtils/QUtils.h>
#include <QWidgets/QWidgetsUtils.h>
#include <QSecurity/Crypto/Mac.h>
#include "src/Utils/CryptoBytes.h"
#include "Utils/WidgetState.h"

UiHmacSha::UiHmacSha(QWidget *parent): QMainWindow(parent), ui(new Ui::UiHmacSha)
{
    ui->setupUi(this);
}

UiHmacSha::~UiHmacSha()
{
    delete ui;
}

void UiHmacSha::on_textEdit_InputData_textChanged()
{
    this->inputBytes = Base::Utils::ByteArrays::RawHexStrToQByteArr(this->ui->textEdit_InputData->toPlainText());
    this->ui->label_Input->setText( QString("Input (%1 bytes)").arg(this->inputBytes.length()) );
}

void UiHmacSha::on_lineEdit_Mac_textChanged()
{
    this->mac = Base::Utils::ByteArrays::RawHexStrToQByteArr(this->ui->lineEdit_Mac->text());
    this->ui->label_Mac->setText( QString("MAC (%1 bytes)").arg(this->mac.length()) );
}

void UiHmacSha::on_lineEdit_Key_textChanged()
{
    this->key = Base::Utils::ByteArrays::RawHexStrToQByteArr(this->ui->lineEdit_Key->text());
    this->ui->label_Key->setText( QString("Key (%1 bytes)").arg(this->key.length()) );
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

bool UiHmacSha::CheckPreconditions()
{
    // Validate key
    if(this->key.length() == 0)
    {
        Base::Utils::Widgets::AlertPopup("Invalid key length", "Key length cannot be empty");
        return false;
    }

    return true;
}

Base::Crypto::MacSpec UiHmacSha::GetMacSpec() const
{
    // The mode list: HMAC-SHA1, HMAC-SHA256, HMAC-SHA384
    switch( this->ui->comboBox_Mode->currentIndex() )
    {
        case 0:  return Base::Crypto::MacSpec::Hmac(Base::Crypto::HashAlgorithm::Sha1);
        case 1:  return Base::Crypto::MacSpec::Hmac(Base::Crypto::HashAlgorithm::Sha256);
        default: return Base::Crypto::MacSpec::Hmac(Base::Crypto::HashAlgorithm::Sha384);
    }
}

void UiHmacSha::on_pushButton_CalcMac_clicked()
{
    if( !this->CheckPreconditions() )
        return;

    const Base::Crypto::Result<Base::Crypto::Bytes> result = Base::Crypto::Mac::Of(this->GetMacSpec(),
            CryptoBytes::View(this->key), CryptoBytes::View(this->inputBytes));
    if( result )
        this->ui->lineEdit_Mac->setText( CryptoBytes::ToQByteArray(result.Value()).toHex(' ') );
    else
        Base::Utils::Widgets::AlertPopup("Calculation failed", "MAC generation failed: " + CryptoBytes::ErrorText(result.Error()));
}

void UiHmacSha::on_pushButton_VerifyMac_clicked()
{
    if( !this->CheckPreconditions() )
        return;

    ShowCheckResult( Base::Crypto::Mac::Check(this->GetMacSpec(), CryptoBytes::View(this->key),
                                              CryptoBytes::View(this->inputBytes), CryptoBytes::View(this->mac)) );
}

SerializedObject UiHmacSha::SaveObjectState()
{
    return WidgetState::SaveObject(this);
}

bool UiHmacSha::RestoreObjectState(const SerializedObject &previousState)
{
    return WidgetState::RestoreObject(this, previousState);
}
