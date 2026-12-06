#include "UiAesGmac.h"
#include "ui_UiAesGmac.h"

#include <QUtils/QUtils.h>
#include <QWidgets/QWidgetsUtils.h>
#include <QSecurity/Crypto/Mac.h>
#include "src/Utils/CryptoBytes.h"
#include "Utils/WidgetState.h"

namespace
{
    constexpr int AES_GMAC_TAG_LENGTH = 16;
}

UiAesGmac::UiAesGmac(QWidget *parent): QMainWindow(parent), ui(new Ui::UiAesGmac)
{
    ui->setupUi(this);
}

UiAesGmac::~UiAesGmac()
{
    delete ui;
}

void UiAesGmac::on_textEdit_InputData_textChanged()
{
    this->inputBytes = Base::Utils::ByteArrays::RawHexStrToQByteArr(this->ui->textEdit_InputData->toPlainText());
    this->ui->label_Input->setText( QString("Input (%1 bytes)").arg(this->inputBytes.length()) );
}

void UiAesGmac::on_lineEdit_Mac_textChanged()
{
    this->mac = Base::Utils::ByteArrays::RawHexStrToQByteArr(this->ui->lineEdit_Mac->text());
    this->ui->label_Mac->setText( QString("MAC (%1 bytes)").arg(this->mac.length()) );
}

void UiAesGmac::on_lineEdit_Key_textChanged()
{
    this->key = Base::Utils::ByteArrays::RawHexStrToQByteArr(this->ui->lineEdit_Key->text());
    this->ui->label_Key->setText( QString("KEY (%1 bytes)").arg(this->key.length()) );
}

void UiAesGmac::on_lineEdit_IV_textChanged()
{
    this->iv = Base::Utils::ByteArrays::RawHexStrToQByteArr(this->ui->lineEdit_IV->text());
    this->ui->label_IV->setText( QString("IV (%1 bytes)").arg(this->iv.length()) );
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

void UiAesGmac::on_pushButton_CalcMac_clicked()
{
    if( !this->CheckPreconditions() )
        return;

    const Base::Crypto::Result<Base::Crypto::Bytes> result = Base::Crypto::Mac::Of(Base::Crypto::MacSpec::Gmac(),
            CryptoBytes::View(this->key), CryptoBytes::View(this->inputBytes), CryptoBytes::View(this->iv));
    if( result )
        this->ui->lineEdit_Mac->setText( CryptoBytes::ToQByteArray(result.Value()).toHex(' ') );
    else
        Base::Utils::Widgets::AlertPopup("Calculation failed", "MAC generation failed: " + CryptoBytes::ErrorText(result.Error()));
}

void UiAesGmac::on_pushButton_VerifyMac_clicked()
{
    if( !this->CheckPreconditions() )
        return;

    if( this->mac.length() != AES_GMAC_TAG_LENGTH )
    {
        Base::Utils::Widgets::AlertPopup("Invalid MAC length", QString("AES-GMAC tag length must be %1 bytes").arg(AES_GMAC_TAG_LENGTH));
        return;
    }

    ShowCheckResult( Base::Crypto::Mac::Check(Base::Crypto::MacSpec::Gmac(), CryptoBytes::View(this->key),
                                              CryptoBytes::View(this->inputBytes), CryptoBytes::View(this->mac),
                                              CryptoBytes::View(this->iv)) );
}

bool UiAesGmac::CheckPreconditions()
{
    // The mode list: AES-128, AES-192, AES-256
    static const int keySizes[] = {16, 24, 32};
    const int aesVersion = this->ui->comboBox_Mode->currentIndex();
    if( (aesVersion < 0) || (aesVersion > 2) )
    {
        Base::Utils::Widgets::AlertPopup("Invalid aes algo", "Invalid algo");
        return false;
    }
    if( this->key.length() != keySizes[aesVersion] )
    {
        Base::Utils::Widgets::AlertPopup("Invalid key length", QString("AES%1-GMAC Key length must be %2 bytes").arg(keySizes[aesVersion] * 8).arg(keySizes[aesVersion]));
        return false;
    }

    // Validate IV
    if( this->iv.isEmpty() )
    {
        Base::Utils::Widgets::AlertPopup("Invalid IV length", "IV length cannot be 0");
        return false;
    }

    return true;
}

SerializedObject UiAesGmac::SaveObjectState()
{
    return WidgetState::SaveObject(this);
}

bool UiAesGmac::RestoreObjectState(const SerializedObject &previousState)
{
    return WidgetState::RestoreObject(this, previousState);
}
