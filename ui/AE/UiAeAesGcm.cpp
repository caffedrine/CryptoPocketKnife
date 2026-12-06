#include "UiAeAesGcm.h"
#include "ui_UiAeAesGcm.h"

#include <QUtils/QUtils.h>
#include <QWidgets/QWidgetsUtils.h>

#include <QSecurity/Crypto/Aead.h>
#include "src/Utils/CryptoBytes.h"
#include "Utils/WidgetState.h"

namespace
{
    constexpr int AES_GCM_TAG_LENGTH = 16;
}

UiAeAesGcm::UiAeAesGcm(QWidget *parent): QMainWindow(parent), ui(new Ui::UiAeAesGcm)
{
    ui->setupUi(this);
}

UiAeAesGcm::~UiAeAesGcm()
{
    delete ui;
}

void UiAeAesGcm::on_textEdit_InputDataEncDec_textChanged()
{
    this->inputEncDecBytes = Base::Utils::ByteArrays::RawHexStrToQByteArr(this->ui->textEdit_InputDataEncDec->toPlainText());
    this->ui->label_InputEncDec->setText( QString("Input encrypt/decrypt data (%1 bytes)").arg(this->inputEncDecBytes.length()) );
}

void UiAeAesGcm::on_textEdit_InputDataAuth_textChanged()
{
    this->inputAuthBytes = Base::Utils::ByteArrays::RawHexStrToQByteArr(this->ui->textEdit_InputDataAuth->toPlainText());
    this->ui->label_InputAuth->setText( QString("Input authenticated data (%1 bytes)").arg(this->inputAuthBytes.length()) );
}

void UiAeAesGcm::on_textEdit_OutputData_textChanged()
{
    this->outputBytes = Base::Utils::ByteArrays::RawHexStrToQByteArr(this->ui->textEdit_OutputData->toPlainText());
    this->ui->label_OutputData->setText( QString("Output (%1 bytes)").arg(this->outputBytes.length()) );
}

void UiAeAesGcm::on_lineEdit_Mac_textChanged()
{
    this->mac = Base::Utils::ByteArrays::RawHexStrToQByteArr(this->ui->lineEdit_Mac->text());
    this->ui->label_Mac->setText( QString("TAG (%1 bytes) - Only needed when decrypting").arg(this->mac.length()) );
}

void UiAeAesGcm::on_lineEdit_Key_textChanged()
{
    this->key = Base::Utils::ByteArrays::RawHexStrToQByteArr(this->ui->lineEdit_Key->text());
    this->ui->label_Key->setText( QString("KEY (%1 bytes)").arg(this->key.length()) );
}

void UiAeAesGcm::on_lineEdit_IV_textChanged()
{
    this->iv = Base::Utils::ByteArrays::RawHexStrToQByteArr(this->ui->lineEdit_IV->text());
    this->ui->label_IV->setText( QString("IV (%1 bytes)").arg(this->iv.length()) );
}

bool UiAeAesGcm::CheckPreconditions()
{
    // The mode list: AES-128, AES-192, AES-256
    static const int keySizes[] = {16, 24, 32};
    const int aesVersion = this->ui->comboBox_Mode->currentIndex();
    if( (aesVersion < 0) || (aesVersion > 2) )
    {
        Base::Utils::Widgets::AlertPopup("Invalid AES algo", "Invalid algo");
        return false;
    }
    if( this->key.length() != keySizes[aesVersion] )
    {
        Base::Utils::Widgets::AlertPopup("Invalid key length", QString("AES%1-GCM Key length must be %2 bytes").arg(keySizes[aesVersion] * 8).arg(keySizes[aesVersion]));
        return false;
    }

    if( this->iv.length() == 0 )
    {
        Base::Utils::Widgets::AlertPopup("Invalid IV length", "IV length cannot be 0");
        return false;
    }

    return true;
}

void UiAeAesGcm::on_pushButton_Encrypt_clicked()
{
    if( !this->CheckPreconditions() )
        return;

    // The ciphertext followed by the full 16-byte tag (RFC 5116)
    const Base::Crypto::Result<Base::Crypto::Bytes> result = Base::Crypto::AeadEncryptor::Encrypt(
            Base::Crypto::AeadSpec::Gcm(), CryptoBytes::View(this->key), CryptoBytes::View(this->iv),
            CryptoBytes::View(this->inputEncDecBytes), CryptoBytes::View(this->inputAuthBytes));
    if( !result )
    {
        Base::Utils::Widgets::AlertPopup("Calculation failed", "Encryption failed: " + CryptoBytes::ErrorText(result.Error()));
        return;
    }

    const QByteArray output = CryptoBytes::ToQByteArray(result.Value());
    const qsizetype cipherLen = output.size() - AES_GCM_TAG_LENGTH;
    this->ui->textEdit_OutputData->setText( output.left(cipherLen).toHex(' ') );
    this->ui->lineEdit_Mac->setText( output.mid(cipherLen).toHex(' ') );
}

void UiAeAesGcm::on_pushButton_Decrypt_clicked()
{
    if( !this->CheckPreconditions() )
        return;

    if( this->mac.length() != AES_GCM_TAG_LENGTH )
    {
        Base::Utils::Widgets::AlertPopup("Invalid tag length", QString("The TAG must be %1 bytes").arg(AES_GCM_TAG_LENGTH));
        return;
    }

    const QByteArray cipherAndTag = this->inputEncDecBytes + this->mac;
    const Base::Crypto::Result<Base::Crypto::SecureBytes> result = Base::Crypto::AeadDecryptor::Decrypt(
            Base::Crypto::AeadSpec::Gcm(), CryptoBytes::View(this->key), CryptoBytes::View(this->iv),
            CryptoBytes::View(cipherAndTag), CryptoBytes::View(this->inputAuthBytes));

    if( result )
    {
        this->ui->textEdit_OutputData->setText( CryptoBytes::ToQByteArray(result.Value()).toHex(' ') );
    }
    else if( result.Error() == Base::Crypto::Status::AuthenticationFailed )
    {
        Base::Utils::Widgets::AlertPopup("Auth failed", QString("Incorrect TAG"));
    }
    else
    {
        Base::Utils::Widgets::AlertPopup("Calculation failed", "Decryption failed: " + CryptoBytes::ErrorText(result.Error()));
    }
}

SerializedObject UiAeAesGcm::SaveObjectState()
{
    return WidgetState::SaveObject(this);
}

bool UiAeAesGcm::RestoreObjectState(const SerializedObject &previousState)
{
    return WidgetState::RestoreObject(this, previousState);
}
