#include "UiAeAesCcm.h"
#include "ui_UiAeAesCcm.h"

#include <QUtils/QUtils.h>
#include <QWidgets/QWidgetsUtils.h>

#include <QSecurity/Crypto/Aead.h>
#include "src/Utils/CryptoBytes.h"
#include "Utils/WidgetState.h"

namespace
{
    constexpr int AES_CCM_KEY_SIZE_128 = 16;
    constexpr int AES_CCM_NONCE_MIN_LEN = 7;    // RFC 3610
    constexpr int AES_CCM_NONCE_MAX_LEN = 13;
}

UiAeAesCcm::UiAeAesCcm(QWidget *parent): QMainWindow(parent), ui(new Ui::UiAeAesCcm)
{
    ui->setupUi(this);
}

UiAeAesCcm::~UiAeAesCcm()
{
    delete ui;
}


void UiAeAesCcm::on_textEdit_InputDataEncDec_textChanged()
{
    this->inputEncDecBytes = Base::Utils::ByteArrays::RawHexStrToQByteArr(this->ui->textEdit_InputDataEncDec->toPlainText());
    this->ui->label_InputEncDec->setText( QString("Input encrypt/decrypt data (%1 bytes)").arg(this->inputEncDecBytes.length()) );
}

void UiAeAesCcm::on_textEdit_InputDataAuth_textChanged()
{
    this->inputBytesAad = Base::Utils::ByteArrays::RawHexStrToQByteArr(this->ui->textEdit_InputDataAuth->toPlainText());
    this->ui->label_InputAuth->setText( QString("AAD - Authenticated data (%1 bytes)").arg(this->inputBytesAad.length()) );
}

void UiAeAesCcm::on_textEdit_OutputData_textChanged()
{
    this->outputBytes = Base::Utils::ByteArrays::RawHexStrToQByteArr(this->ui->textEdit_OutputData->toPlainText());
    this->ui->label_OutputData->setText( QString("Output (%1 bytes)").arg(this->outputBytes.length()) );
}

void UiAeAesCcm::on_lineEdit_Tag_textChanged()
{
    this->tag = Base::Utils::ByteArrays::RawHexStrToQByteArr(this->ui->lineEdit_Tag->text());
    this->ui->label_Mac->setText( QString("TAG (%1 bytes) - Only needed when decrypting").arg(this->tag.length()) );
}

void UiAeAesCcm::on_comboBox_TagSize_currentTextChanged(const QString& text)
{
    this->tagSize = text.toInt();
}

void UiAeAesCcm::on_lineEdit_Key_textChanged()
{
    this->key = Base::Utils::ByteArrays::RawHexStrToQByteArr(this->ui->lineEdit_Key->text());
    this->ui->label_Key->setText( QString("KEY (%1 bytes)").arg(this->key.length()) );
}

void UiAeAesCcm::on_lineEdit_Nonce_textChanged()
{
    this->nonce = Base::Utils::ByteArrays::RawHexStrToQByteArr(this->ui->lineEdit_Nonce->text());
    this->ui->label_Nonce->setText( QString("Nonce (%1 bytes)").arg(this->nonce.length()) );
}

bool UiAeAesCcm::CheckPreconditions()
{
    // Only AES-128 is offered by the mode list
    if( this->ui->comboBox_Mode->currentIndex() != 0 )
    {
        Base::Utils::Widgets::AlertPopup("Invalid AES algo", "Invalid algo");
        return false;
    }
    if( this->key.length() != AES_CCM_KEY_SIZE_128 )
    {
        Base::Utils::Widgets::AlertPopup("Invalid key length", "AES128-CCM Key length must be 16 bytes");
        return false;
    }

    if( (this->nonce.length() < AES_CCM_NONCE_MIN_LEN) || (this->nonce.length() > AES_CCM_NONCE_MAX_LEN) )
    {
        Base::Utils::Widgets::AlertPopup("Invalid nonce length", QString("Nonce length needs to be %1-%2 bytes (see RFC 3610)").arg(AES_CCM_NONCE_MIN_LEN).arg(AES_CCM_NONCE_MAX_LEN));
        return false;
    }

    return true;
}

void UiAeAesCcm::on_pushButton_Encrypt_clicked()
{
    if( !this->CheckPreconditions() )
        return;

    // The ciphertext followed by the tag (RFC 5116)
    const Base::Crypto::Result<Base::Crypto::Bytes> result = Base::Crypto::AeadEncryptor::Encrypt(
            Base::Crypto::AeadSpec::Ccm(Base::Crypto::CipherAlgorithm::Aes, this->tagSize),
            CryptoBytes::View(this->key), CryptoBytes::View(this->nonce),
            CryptoBytes::View(this->inputEncDecBytes), CryptoBytes::View(this->inputBytesAad));
    if( !result )
    {
        Base::Utils::Widgets::AlertPopup("Calculation failed", "Encryption failed: " + CryptoBytes::ErrorText(result.Error()));
        return;
    }

    const QByteArray output = CryptoBytes::ToQByteArray(result.Value());
    const qsizetype cipherLen = output.size() - this->tagSize;
    this->ui->textEdit_OutputData->setText( output.left(cipherLen).toHex(' ') );
    this->ui->lineEdit_Tag->setText( output.mid(cipherLen).toHex(' ') );
}

void UiAeAesCcm::on_pushButton_Decrypt_clicked()
{
    if( !this->CheckPreconditions() )
        return;

    if( this->tag.length() != this->tagSize )
    {
        Base::Utils::Widgets::AlertPopup("Invalid tag length", QString("The TAG must be %1 bytes, the selected tag size").arg(this->tagSize));
        return;
    }

    const QByteArray cipherAndTag = this->inputEncDecBytes + this->tag;
    const Base::Crypto::Result<Base::Crypto::SecureBytes> result = Base::Crypto::AeadDecryptor::Decrypt(
            Base::Crypto::AeadSpec::Ccm(Base::Crypto::CipherAlgorithm::Aes, this->tagSize),
            CryptoBytes::View(this->key), CryptoBytes::View(this->nonce),
            CryptoBytes::View(cipherAndTag), CryptoBytes::View(this->inputBytesAad));

    if( result )
    {
        this->ui->textEdit_OutputData->setText( CryptoBytes::ToQByteArray(result.Value()).toHex(' ') );
    }
    else if( result.Error() == Base::Crypto::Status::AuthenticationFailed )
    {
        Base::Utils::Widgets::AlertPopup("Auth failed", QString("Incorrect TAG"));
        this->ui->textEdit_OutputData->clear();
    }
    else
    {
        Base::Utils::Widgets::AlertPopup("Calculation failed", "Decryption failed: " + CryptoBytes::ErrorText(result.Error()));
        this->ui->textEdit_OutputData->clear();
    }
}

SerializedObject UiAeAesCcm::SaveObjectState()
{
    return WidgetState::SaveObject(this);
}

bool UiAeAesCcm::RestoreObjectState(const SerializedObject &previousState)
{
    return WidgetState::RestoreObject(this, previousState);
}
