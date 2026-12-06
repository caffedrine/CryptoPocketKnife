#include "UiDsaSECP.h"
#include "ui_UiDsaSECP.h"
#include <optional>
#include <QUtils/QUtils.h>
#include <QWidgets/QWidgetsUtils.h>
#include <QSecurity/Crypto/Keys.h>
#include <QSecurity/Crypto/Signature.h>
#include "src/Utils/CryptoBytes.h"
#include "Utils/WidgetState.h"

namespace
{
    // The message is signed as it is, as a digest: the hash whose digest has its size. Empty when no hash has it
    std::optional<Base::Crypto::HashAlgorithm> DigestHashOfSize(qsizetype size)
    {
        switch( size )
        {
            case 20: return Base::Crypto::HashAlgorithm::Sha1;
            case 28: return Base::Crypto::HashAlgorithm::Sha224;
            case 32: return Base::Crypto::HashAlgorithm::Sha256;
            case 48: return Base::Crypto::HashAlgorithm::Sha384;
            case 64: return Base::Crypto::HashAlgorithm::Sha512;
            default: return std::nullopt;
        }
    }

    // ECDSA signatures as r || s. With no prehash the message already is a digest over hash
    Base::Crypto::SignatureSpec EcdsaSpec(Base::Crypto::HashAlgorithm hash, bool inputIsDigest)
    {
        Base::Crypto::SignatureSpec spec = Base::Crypto::SignatureSpec::Ecdsa(hash, Base::Crypto::SignatureEncoding::Raw);
        spec.InputIsDigest = inputIsDigest;
        return spec;
    }

    const QString DigestSizesText = "20 (SHA-1), 28 (SHA-224), 32 (SHA-256), 48 (SHA-384) or 64 (SHA-512) bytes";
}
UiDsaSECP::UiDsaSECP(QWidget *parent): QWidget(parent), ui(new Ui::UiDsaSECP)
{
    ui->setupUi(this);

    // Prehash options: None signs the message as a digest
    using Base::Crypto::HashAlgorithm;
    const QList<QPair<QString, HashAlgorithm>> prehashes = {
            {"None", HashAlgorithm::None},
            {"SHA-1", HashAlgorithm::Sha1},
            {"SHA-224", HashAlgorithm::Sha224},
            {"SHA-256", HashAlgorithm::Sha256},
            {"SHA-384", HashAlgorithm::Sha384},
            {"SHA-512", HashAlgorithm::Sha512},
            {"SHA3-224", HashAlgorithm::Sha3_224},
            {"SHA3-256", HashAlgorithm::Sha3_256},
            {"SHA3-384", HashAlgorithm::Sha3_384},
            {"SHA3-512", HashAlgorithm::Sha3_512},
    };
    for( const auto &prehash : prehashes )
        this->ui->comboBox_Prehash->addItem(prehash.first, static_cast<int>(prehash.second));
    this->ui->comboBox_Prehash->setCurrentIndex(0);

    this->on_comboBox_AlgoName_currentTextChanged();
    this->ui->comboBox_AlgoName->setCurrentIndex(4); // secp521r1 vby default

    // Make sure sizes are updated in case there is initial text
    on_textEdit_privateKey_textChanged("");
    on_textEdit_Message_textChanged();
}

UiDsaSECP::~UiDsaSECP()
{
    delete ui;
}

std::optional<Base::Crypto::SignatureSpec> UiDsaSECP::CurrentSpec(qsizetype messageSize, const QString &action) const
{
    const auto prehash = static_cast<Base::Crypto::HashAlgorithm>(this->ui->comboBox_Prehash->currentData().toInt());
    if( prehash != Base::Crypto::HashAlgorithm::None )
        return EcdsaSpec(prehash, false);

    // No prehash: the message is the digest, the hash is the one with its size
    const std::optional<Base::Crypto::HashAlgorithm> hash = DigestHashOfSize(messageSize);
    if( !hash )
    {
        Base::Utils::Widgets::AlertPopup("Invalid input", QString("With no prehash the message (%1 bytes) is %2 as a digest: hash it first or select a prehash. It must be %3")
                                                                  .arg(messageSize).arg(action, DigestSizesText));
        return std::nullopt;
    }
    return EcdsaSpec(*hash, true);
}

void UiDsaSECP::on_comboBox_AlgoName_currentTextChanged()
{
    // Secp keys sizes
    static QList secpKeysInfo = {
            // secp r1 sizes
            UiDsaSecp_CurrAlgo("secp160r1 (P-160)", 20, 40, Base::Crypto::EllipticCurve::Secp160r1),
            UiDsaSecp_CurrAlgo("secp224r1 (P-224)", 28, 56, Base::Crypto::EllipticCurve::Secp224r1),
            UiDsaSecp_CurrAlgo("secp256r1 (P-256)", 32, 64, Base::Crypto::EllipticCurve::Secp256r1),
            UiDsaSecp_CurrAlgo("secp384r1 (P-384)", 48, 96, Base::Crypto::EllipticCurve::Secp384r1),
            UiDsaSecp_CurrAlgo("secp521r1 (P-521)", 66, 132, Base::Crypto::EllipticCurve::Secp521r1),

            // secp K1 sizes
            UiDsaSecp_CurrAlgo("secp192k1", 24, 48, Base::Crypto::EllipticCurve::Secp192k1),
            UiDsaSecp_CurrAlgo("secp224k1", 28, 56, Base::Crypto::EllipticCurve::Secp224k1),
            UiDsaSecp_CurrAlgo("secp256k1", 32, 64, Base::Crypto::EllipticCurve::Secp256k1)
    };

    // find the match in combobox and populate output strings
    bool found = false;
    for(auto it = secpKeysInfo.begin(); it != secpKeysInfo.end(); ++it)
    {
        if( this->ui->comboBox_AlgoName->currentText().toLower().contains(it->name.toLower()) )
        {
            this->currAlgo = *it;
            found = true;
            break;
        }
    }

    // Algo not found?
    if( !found )
    {
        this->currAlgo.name = "";
        this->currAlgo.pubKeySizeBytes = 0;
        this->currAlgo.privKeySizeBytes = 0;
        this->currAlgo.curve = Base::Crypto::EllipticCurve::None;
    }

    // Update the ui
    this->on_textEdit_privateKey_textChanged( this->ui->textEdit_privateKey->text() );
    this->on_textEdit_publicKey_textChanged( this->ui->textEdit_publicKey->text() );
}

void UiDsaSECP::on_textEdit_privateKey_textChanged(const QString &arg1)
{
    QByteArray currBytes = Base::Utils::ByteArrays::RawHexStrToQByteArr(this->ui->textEdit_privateKey->text());
    QString currSize = QString::number(currBytes.length());
    QString targetSize = QString::number(this->currAlgo.privKeySizeBytes);
    this->ui->label_PrivateKey->setText( QString("Private key (%1/%2 bytes)").arg(currSize, targetSize) );
}

void UiDsaSECP::on_textEdit_publicKey_textChanged(const QString &arg1)
{
    QByteArray currBytes = Base::Utils::ByteArrays::RawHexStrToQByteArr(this->ui->textEdit_publicKey->text());
    QString currSize = QString::number(currBytes.length());
    QString targetSize = QString::number(this->currAlgo.pubKeySizeBytes);
    this->ui->label_PublicKey->setText( QString("Public key (%1/%2 bytes)").arg(currSize, targetSize) );
}

void UiDsaSECP::on_textEdit_Signature_textChanged(const QString &arg1)
{
    QByteArray currBytes = Base::Utils::ByteArrays::RawHexStrToQByteArr(this->ui->textEdit_Signature->text());
    QString currSize = QString::number(currBytes.length());
    this->ui->label_Signature->setText( QString("Signature (%1 bytes)").arg(currSize) );
}

void UiDsaSECP::on_textEdit_Message_textChanged()
{
    QByteArray currBytes = Base::Utils::ByteArrays::RawHexStrToQByteArr(this->ui->textEdit_Message->toPlainText());
    QString currSize = QString::number(currBytes.length());
    this->ui->label_Message->setText( QString("Message in HEX format (%1 bytes)").arg(currSize) );
}

void UiDsaSECP::on_pushButton_GenerateKeysPair_clicked()
{
    if( this->currAlgo.curve == Base::Crypto::EllipticCurve::None )
    {
        Base::Utils::Widgets::AlertPopup("Invalid curve", "Select a curve first");
        return;
    }

    QByteArray currBytes = Base::Utils::ByteArrays::RawHexStrToQByteArr(this->ui->textEdit_privateKey->text());
    if( !currBytes.isEmpty() && currBytes.length() != this->currAlgo.privKeySizeBytes)
    {
        Base::Utils::Widgets::AlertPopup("Invalid input",
              QString("Invalid private key length: got %1 bytes, expected %2").arg(currBytes.length()).arg(this->currAlgo.privKeySizeBytes) );
        return;
    }

    const Base::Crypto::KeyParams params = Base::Crypto::KeyParams::Ec(this->currAlgo.curve);
    Base::Crypto::Result<Base::Crypto::PublicKey> publicKey = Base::Crypto::Status::InvalidState;
    if( currBytes.isEmpty() )
    {
        // Generate a new pair if no private key is given
        const Base::Crypto::Result<Base::Crypto::KeyPair> pair = Base::Crypto::Keys::Generate(params);
        if( !pair )
        {
            Base::Utils::Widgets::AlertPopup("Key generation failed", CryptoBytes::ErrorText(pair.Error()));
            return;
        }
        this->ui->textEdit_privateKey->setText(CryptoBytes::ToQByteArray(pair.Value().Private.Data).toHex(' '));
        publicKey = pair.Value().Public;
    }
    else
    {
        // Calculate the public key of the given private key
        const Base::Crypto::Result<Base::Crypto::PrivateKey> privateKey = Base::Crypto::Keys::ImportPrivateKey(Base::Crypto::KeyFormat::Canonical, CryptoBytes::View(currBytes), params);
        if( !privateKey )
        {
            Base::Utils::Widgets::AlertPopup("Invalid private key", CryptoBytes::ErrorText(privateKey.Error()));
            return;
        }
        publicKey = Base::Crypto::Keys::PublicKeyOf(privateKey.Value());
    }

    // The public key as X || Y, without the 04 prefix
    const Base::Crypto::Result<Base::Crypto::Bytes> publicXY = publicKey ? Base::Crypto::Keys::ExportPublicKey(publicKey.Value(), Base::Crypto::KeyFormat::EcXY)
                                                                         : Base::Crypto::Result<Base::Crypto::Bytes>(publicKey.Error());
    if( !publicXY )
    {
        Base::Utils::Widgets::AlertPopup("Public key calculation failed", CryptoBytes::ErrorText(publicXY.Error()));
        return;
    }

    // Send it to the ui
    this->ui->textEdit_publicKey->setText(CryptoBytes::ToQByteArray(publicXY.Value()).toHex(' '));
    this->ui->textEdit_privateKey->setCursorPosition(QTextCursor::Start);
    this->ui->textEdit_publicKey->setCursorPosition(QTextCursor::Start);
}

void UiDsaSECP::on_pushButton_Clear_clicked()
{
    this->ui->textEdit_privateKey->clear();
    this->ui->textEdit_publicKey->clear();
}

void UiDsaSECP::on_pushButton_CalculateSignature_clicked()
{
    // The message is the digest to sign
    QByteArray message = Base::Utils::ByteArrays::RawHexStrToQByteArr(this->ui->textEdit_Message->toPlainText());
    if (message.isEmpty())
    {
        this->ui->textEdit_Signature->clear();
        return;
    }
    const std::optional<Base::Crypto::SignatureSpec> spec = this->CurrentSpec(message.length(), "signed");
    if( !spec )
        return;

    const QByteArray privKeyBytes = Base::Utils::ByteArrays::RawHexStrToQByteArr(this->ui->textEdit_privateKey->text());
    const Base::Crypto::Result<Base::Crypto::PrivateKey> privateKey = Base::Crypto::Keys::ImportPrivateKey(Base::Crypto::KeyFormat::Canonical, CryptoBytes::View(privKeyBytes), Base::Crypto::KeyParams::Ec(this->currAlgo.curve));
    if( !privateKey )
    {
        Base::Utils::Widgets::AlertPopup("Invalid private key", CryptoBytes::ErrorText(privateKey.Error()));
        return;
    }

    // Perform signature calculation over the digest
    const Base::Crypto::Result<Base::Crypto::Bytes> signature = Base::Crypto::Signer::Sign(*spec, privateKey.Value(), CryptoBytes::View(message));
    if( !signature )
    {
        Base::Utils::Widgets::AlertPopup("Signature failed", CryptoBytes::ErrorText(signature.Error()));
        return;
    }
    this->ui->textEdit_Signature->setText(CryptoBytes::ToQByteArray(signature.Value()).toHex(' '));
    // Move cursor to the beginning
    this->ui->textEdit_Signature->setCursorPosition(QTextCursor::Start);
}

void UiDsaSECP::on_pushButton_VerifySignature_clicked()
{
    QByteArray publicKeyBytes = Base::Utils::ByteArrays::RawHexStrToQByteArr(this->ui->textEdit_publicKey->text());
    if (publicKeyBytes.isEmpty())
    {
        Base::Utils::Widgets::AlertPopup("Invalid public key", "Public key is empty!");
        return;
    }

    QByteArray message = Base::Utils::ByteArrays::RawHexStrToQByteArr(this->ui->textEdit_Message->toPlainText());
    if (message.isEmpty())
    {
        Base::Utils::Widgets::AlertPopup("Invalid message", "Message is empty!");
        return;
    }
    const std::optional<Base::Crypto::SignatureSpec> spec = this->CurrentSpec(message.length(), "verified");
    if( !spec )
        return;

    QByteArray signature = Base::Utils::ByteArrays::RawHexStrToQByteArr(this->ui->textEdit_Signature->text());
    if (signature.isEmpty())
    {
        Base::Utils::Widgets::AlertPopup("Invalid signature", "Signature cannot be empty!");
        return;
    }

    // The public key as X || Y, without the 04 prefix
    const Base::Crypto::Result<Base::Crypto::PublicKey> publicKey = Base::Crypto::Keys::ImportPublicKey(Base::Crypto::KeyFormat::EcXY, CryptoBytes::View(publicKeyBytes), Base::Crypto::KeyParams::Ec(this->currAlgo.curve));
    if( !publicKey )
    {
        Base::Utils::Widgets::AlertPopup("Invalid public key", CryptoBytes::ErrorText(publicKey.Error()));
        return;
    }

    const Base::Crypto::Status status = Base::Crypto::Verifier::Check(*spec, publicKey.Value(), CryptoBytes::View(message), CryptoBytes::View(signature));
    if( status == Base::Crypto::Status::Ok )
    {
        Base::Utils::Widgets::MsgBoxPopup("Signature OK", "Signature matches the public key!");
    }
    else if( status == Base::Crypto::Status::AuthenticationFailed )
    {
        Base::Utils::Widgets::ErrorPopup("Signature NOT ok", "Signature does NOT match the public key!");
    }
    else
    {
        Base::Utils::Widgets::ErrorPopup("Verification failed", CryptoBytes::ErrorText(status));
    }
}

SerializedObject UiDsaSECP::SaveObjectState()
{
    return WidgetState::SaveObject(this);
}

bool UiDsaSECP::RestoreObjectState(const SerializedObject &previousState)
{
    return WidgetState::RestoreObject(this, previousState);
}
