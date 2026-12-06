#include <QTextDocument>
#include <QFileDialog>
#include <QElapsedTimer>
#include <QSaveFile>
#include <QUtils/QUtils.h>
#include <QWidgets/QWidgetsUtils.h>

#include "UiEncoding.h"
#include "ui_UiEncoding.h"
#include <BigNum/BigNum.h>
#include "Utils/WidgetState.h"

namespace
{
    // The bytes the general boxes show, in the state of the tool
    constexpr QLatin1StringView STATE_KEY_BYTES("bytes");
}


UiEncoding::UiEncoding(QWidget *parent): QWidget(parent), ui(new Ui::UiEncoding)
{
    ui->setupUi(this);

    // Connect encoding/decoding boxes
    QObject::connect(this->ui->textEdit_EncodeDecode_General_Number, SIGNAL(textChanged()), this, SLOT(on_textEdit_EncodeDecode_General_Number_textChanged()), Qt::UniqueConnection);

    // Enable drops for raw data to drop file and display its content
    this->setAcceptDrops(false);

    this->ui->textEdit_EncodeDecode_General_RawData->setAcceptDrops(true);
    QObject::connect(this->ui->textEdit_EncodeDecode_General_RawData, SIGNAL( OnDraggedFile(QString) ), this, SLOT(OnRawDataFileDragged(QString)) );
}

UiEncoding::~UiEncoding()
{
    delete ui;
}

/*   ______                     _ _
    |  ____|                   | (_)
    | |__   _ __   ___ ___   __| |_ _ __   __ _
    |  __| | '_ \ / __/ _ \ / _` | | '_ \ / _` |
    | |____| | | | (_| (_) | (_| | | | | | (_| |
    |______|_| |_|\___\___/ \__,_|_|_| |_|\__, |
                                           __/ |
                                          |___/
*/
void UiEncoding::OnRawDataFileDragged(QString filename)
{
    QFile file(filename);
    if (!file.open(QIODevice::ReadOnly))
        return;
    this->EncodeDecode_General_UpdateAllFieldsFromQByteArray(file.readAll(), "");
    file.close();
}

void UiEncoding::EncodeDecode_General_UpdateAllFieldsFromQByteArray(QByteArray bytes, const QString& exception)
{
    QElapsedTimer globalTimer;
    globalTimer.start();
    this->CurrentBytes = bytes;

    // Disable triggering "OnTextChange" event for the boxes that are being updated since this is a programatically triggered event.
    this->BypassOnChangeEventFlag = true;

    if( exception != "ascii" )
    {
        this->ui->textEdit_EncodeDecode_General_Ascii->setPlainText(Base::Utils::ByteArrays::BytesToPrintableAsciiString(&bytes));
    }

    if( exception != "hex" )
    {
        this->ui->textEdit_EncodeDecode_General_HEX->setText(  bytes.toHex(' ') );
    }

    if( exception != "bin" )
    {
        this->ui->textEdit_EncodeDecode_General_BIN->setText( Base::Utils::ByteArrays::BytesToBinaryString(&bytes) );
    }

    if( exception != "dec" )
    {
        this->ui->textEdit_EncodeDecode_General_DEC->setText( Base::Utils::ByteArrays::BytesToDECString(&bytes) );
    }

    if( exception != "base64" )
    {
        this->ui->textEdit_EncodeDecode_General_Base64->setText(bytes.toBase64());
    }

    if( exception != "alnum" )
    {
        this->ui->textEdit_EncodeDecode_General_AlphanumericStrings->setText(Base::Utils::ByteArrays::BytesToAlphanumericString(&bytes));
    }

    if( exception != "number" )
    {
        // Currently handling of very very big numbers does not work :(
        if( bytes.size() <= 20000 )
        {
            Base::BigNum::BigNum n( bytes.toHex().toStdString(), 16 );
            this->ui->textEdit_EncodeDecode_General_Number->setText(QString::fromStdString(n.to_string(10)));
        }
        else
        {
            this->ui->textEdit_EncodeDecode_General_Number->setText("Can't handle that big numbers :(");
        }
    }

    if( exception != "raw" )
    {
        this->ui->textEdit_EncodeDecode_General_RawData->setPlainText( QString(bytes) );
    }

    // Calculate hashes and CRC
    if( bytes.isEmpty() )
    {
        // clear if empty
        this->ui->encoding_lineEdit_MD5->clear();
        this->ui->encoding_lineEdit_SHA512->clear();
        this->ui->encoding_lineEdit_SHA3_512->clear();
        this->ui->encoding_lineEdit_KECCAK512->clear();
//        this->ui->encoding_lineEdit_CRC16->clear();
//        this->ui->encoding_lineEdit_CRC32->clear();
    }
    else
    {
        // Hashing
        this->ui->encoding_lineEdit_MD5->setText(QCryptographicHash::hash(bytes, QCryptographicHash::Md5).toHex());
        this->ui->encoding_lineEdit_SHA512->setText(QCryptographicHash::hash(bytes, QCryptographicHash::Sha512).toHex());
        this->ui->encoding_lineEdit_SHA3_512->setText(QCryptographicHash::hash(bytes, QCryptographicHash::Sha3_512).toHex());
        this->ui->encoding_lineEdit_KECCAK512->setText(QCryptographicHash::hash(bytes, QCryptographicHash::Keccak_512).toHex());

        // Calculate quick checksums
//#pragma GCC diagnostic push
//#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
//        this->ui->encoding_lineEdit_CRC16->setText(QString::number(qChecksum(bytes.data(), bytes.length(), Qt::ChecksumType::ChecksumIso3309), 16));
//        this->ui->encoding_lineEdit_CRC32->setText(QString::number(qChecksum(bytes.data(), bytes.length(), Qt::ChecksumType::ChecksumItuV41), 16));
//#pragma GCC diagnostic pop

        // Set cursor to initial positions for cursor. Show results from the beginning
        this->ui->encoding_lineEdit_MD5->setCursorPosition(0);
        this->ui->encoding_lineEdit_SHA512->setCursorPosition(0);
        this->ui->encoding_lineEdit_SHA3_512->setCursorPosition(0);
        this->ui->encoding_lineEdit_KECCAK512->setCursorPosition(0);
//        this->ui->encoding_lineEdit_CRC16->setCursorPosition(0);
//        this->ui->encoding_lineEdit_CRC32->setCursorPosition(0);
    }

    // Since the boxes were updated, enable event back. As any further change will be a user change.
    this->BypassOnChangeEventFlag = false;

    // Show the size in human readable format
    QString sizeHumanReadbaleFormat = this->locale().formattedDataSize(bytes.length());
    if( bytes.length() > 1024 )
        sizeHumanReadbaleFormat += " (" + locale().toString(bytes.length()) +  " bytes)";

    this->ui->label_ElapsedTime->setText( "Processed " + sizeHumanReadbaleFormat + " in " + QString::number( (float)((float)globalTimer.elapsed() / 1000.0)) + "s"  );
}

void UiEncoding::on_textEdit_EncodeDecode_General_Ascii_textChanged()
{
    // Skip updating the other boxes to prevent a infinite loop updates
    if(BypassOnChangeEventFlag)
        return;

    // Convert content to bytes array
    QByteArray bytes = this->ui->textEdit_EncodeDecode_General_Ascii->toPlainText().toUtf8();

    // Set only bytes hex, there all the other boxes will be converted
    this->EncodeDecode_General_UpdateAllFieldsFromQByteArray(bytes, "ascii");
}

void UiEncoding::on_textEdit_EncodeDecode_General_HEX_textChanged()
{
    // Skip updating the other boxes to prevent a infinite loop updates
    if(BypassOnChangeEventFlag)
        return;

    // Convert content to bytes array
    QByteArray bytes = Base::Utils::ByteArrays::RawHexStrToQByteArr(this->ui->textEdit_EncodeDecode_General_HEX->toPlainText());

    // Set only bytes hex, there all the other boxes will be converted
    this->EncodeDecode_General_UpdateAllFieldsFromQByteArray(bytes, "hex");
}

void UiEncoding::on_textEdit_EncodeDecode_General_BIN_textChanged()
{
    // Skip updating the other boxes to prevent a infinite loop updates
    if(BypassOnChangeEventFlag)
        return;

    // Read current string from the ui
    QString content = this->ui->textEdit_EncodeDecode_General_BIN->toPlainText().simplified().remove(" ").remove("0b");

    // Convert content to bytes array
    QByteArray bytes;
    if( !content.isEmpty() )
    {
        // Process 8 bits at a time
        for (int i = 0; i < content.length(); i += 8)
        {
            // Get a substring of up to 8 bits
            QString byte = content.mid(i, 8);

            // Skip if empty
            if (byte.isEmpty())
                continue;

            // Convert binary string to decimal
            bool ok;
            int value = byte.toInt(&ok, 2);

            // Add to byte array only if conversion succeeded
            if (ok)
                bytes.append(static_cast<char>(value));
            else
                qWarning().nospace().noquote() << "Invalid binary data detected";
        }
    }

    this->EncodeDecode_General_UpdateAllFieldsFromQByteArray(bytes, "bin");
}

void UiEncoding::on_textEdit_EncodeDecode_General_Base64_textChanged()
{
    // Skip updating the other boxes to prevent a infinite loop updates
    if(BypassOnChangeEventFlag)
        return;

    // Convert content to bytes array
    QByteArray bytes = QByteArray::fromBase64(this->ui->textEdit_EncodeDecode_General_Base64->toPlainText().toUtf8());

    this->EncodeDecode_General_UpdateAllFieldsFromQByteArray(bytes, "base64");
}

void UiEncoding::on_textEdit_EncodeDecode_General_AlphanumericStrings_textChanged()
{
    // Skip updating the other boxes to prevent a infinite loop updates
    if(BypassOnChangeEventFlag )
        return;

    // Convert content to bytes array
    QByteArray bytes = this->ui->textEdit_EncodeDecode_General_AlphanumericStrings->toPlainText().toUtf8();

    // Set only bytes hex, there all the other boxes will be converted
    this->EncodeDecode_General_UpdateAllFieldsFromQByteArray(bytes, "alnum");
}

void UiEncoding::on_textEdit_EncodeDecode_General_DEC_textChanged()
{
    // Skip updating the other boxes to prevent a infinite loop updates
    if(BypassOnChangeEventFlag )
        return;

    // Convert content to bytes array
    QByteArray bytes;
    QStringList ints = this->ui->textEdit_EncodeDecode_General_DEC->toPlainText().simplified().split(" ");
    for(int i = 0; i < ints.count(); i++)
    {
        bytes.append( QString(ints.at(i)).toInt(nullptr, 10) );
    }

    // Set only bytes hex, there all the other boxes will be converted
    this->EncodeDecode_General_UpdateAllFieldsFromQByteArray(bytes, "dec");
}

void UiEncoding::on_textEdit_EncodeDecode_General_Number_textChanged()
{
    // Skip updating the other boxes to prevent a infinite loop updates
    if(BypassOnChangeEventFlag )
        return;

    // Convert content to bytes array
    QByteArray bytes;

    // Read only digits as string form UI
    QString number = "";
    for (const QChar c : this->ui->textEdit_EncodeDecode_General_Number->toPlainText())
    {
        if (c.isDigit())
            number.append(c);
    }

    if( number.isEmpty() )
    {
        this->EncodeDecode_General_UpdateAllFieldsFromQByteArray(QByteArray(), "number");
        return;
    }

    Base::BigNum::BigNum n( number.toStdString() );
    bytes = Base::Utils::ByteArrays::RawHexStrToQByteArr( QString::fromStdString(n.to_string(16)) );

    // Set only bytes hex, there all the other boxes will be converted
    this->EncodeDecode_General_UpdateAllFieldsFromQByteArray(bytes, "number");
}

void UiEncoding::on_pushButton_EncodeDecode_General_ClearAll_clicked()
{
    // No bytes any more: none to save, none kept in the workspace
    this->CurrentBytes.clear();

    // Set this flag to prevent boxes updating each other
    this->BypassOnChangeEventFlag = true;

    // Clear boxes
    this->ui->textEdit_EncodeDecode_General_HEX->clear();
    this->ui->textEdit_EncodeDecode_General_Base64->clear();
    this->ui->textEdit_EncodeDecode_General_Ascii->clear();
    this->ui->textEdit_EncodeDecode_General_BIN->clear();
    this->ui->textEdit_EncodeDecode_General_AlphanumericStrings->clear();
    this->ui->textEdit_EncodeDecode_General_RawData->clear();
    this->ui->textEdit_EncodeDecode_General_DEC->clear();

    // Set the flag back so the other boxes can update each other again
    this->BypassOnChangeEventFlag = false;
}

void UiEncoding::on_pushButton_EncodeDecode_General_LoadBinary_clicked()
{
    QString fileName =  QFileDialog::getOpenFileName(this, tr("Load binary file"), "", "");

    // Open file and create reading stream
    QFile f(fileName);
    if (!f.open(QFile::ReadOnly))
        return;

    // Read file bytes
    QByteArray fileContent = f.readAll();

    // Read content into UI
    this->EncodeDecode_General_UpdateAllFieldsFromQByteArray(fileContent, "none");

    // Close file
    f.close();
}

void UiEncoding::on_textEdit_EncodeDecode_UrlEncoded_textChanged()
{
    // Skip updating the other boxes to prevent a infinite loop updates
    if(BypassOnChangeEventFlag )
        return;

    this->BypassOnChangeEventFlag = true;
    this->ui->textEdit_EncodeDecode_UrlDecoded->setText( QUrl::toPercentEncoding(this->ui->textEdit_EncodeDecode_UrlEncoded->toPlainText()) );
    this->BypassOnChangeEventFlag = false;
}

void UiEncoding::on_textEdit_EncodeDecode_UrlDecoded_textChanged()
{
    // Skip updating the other boxes to prevent a infinite loop updates
    if(BypassOnChangeEventFlag )
        return;

    this->BypassOnChangeEventFlag = true;
    this->ui->textEdit_EncodeDecode_UrlEncoded->setText( QUrl::fromPercentEncoding(this->ui->textEdit_EncodeDecode_UrlDecoded->toPlainText().toLatin1()) );
    this->BypassOnChangeEventFlag = false;
}

void UiEncoding::on_textEdit_EncodeDecode_HtmlEncoded_textChanged()
{
    // Skip updating the other boxes to prevent a infinite loop updates
    if(BypassOnChangeEventFlag )
        return;

    this->BypassOnChangeEventFlag = true;
    QTextDocument doc;
    doc.setHtml(this->ui->textEdit_EncodeDecode_HtmlEncoded->toPlainText());
    this->ui->textEdit_EncodeDecode_HtmlDecoded->setText( doc.toPlainText() );
    this->BypassOnChangeEventFlag = false;
}

void UiEncoding::on_textEdit_EncodeDecode_HtmlDecoded_textChanged()
{
    // Skip updating the other boxes to prevent a infinite loop updates
    if(BypassOnChangeEventFlag )
        return;

    this->BypassOnChangeEventFlag = true;

    QString tmp = this->ui->textEdit_EncodeDecode_HtmlDecoded->toPlainText().toHtmlEscaped();

    this->ui->textEdit_EncodeDecode_HtmlEncoded->setText( tmp );
    this->BypassOnChangeEventFlag = false;
}

void UiEncoding::on_pushButton_SaveAs_clicked()
{
    QString fileName = QFileDialog::getSaveFileName(this, tr("Save File"),
                                                    "dump.bin",
                                                    tr("Binary format (*.bin);;Text format (*.txt)"));

    if( fileName.isEmpty() )
        return;

    // Write data to file
    QSaveFile file(fileName);
    file.open(QIODevice::WriteOnly);
    file.write(this->CurrentBytes);
    // Calling commit() is mandatory, otherwise nothing will be written.
    file.commit();
}

QStringList UiEncoding::GeneralBoxesNames() const
{
    return {this->ui->textEdit_EncodeDecode_General_Ascii->objectName(), this->ui->textEdit_EncodeDecode_General_HEX->objectName(),
            this->ui->textEdit_EncodeDecode_General_BIN->objectName(), this->ui->textEdit_EncodeDecode_General_DEC->objectName(),
            this->ui->textEdit_EncodeDecode_General_Base64->objectName(), this->ui->textEdit_EncodeDecode_General_AlphanumericStrings->objectName(),
            this->ui->textEdit_EncodeDecode_General_Number->objectName(), this->ui->textEdit_EncodeDecode_General_RawData->objectName(),
            this->ui->encoding_lineEdit_MD5->objectName(), this->ui->encoding_lineEdit_SHA512->objectName(),
            this->ui->encoding_lineEdit_SHA3_512->objectName(), this->ui->encoding_lineEdit_KECCAK512->objectName()};
}

SerializedObject UiEncoding::SaveObjectState()
{
    // The general boxes all show the same bytes, some of them not whole (the alphanumeric strings): the bytes are kept, the
    // boxes are made from them again. The other boxes are kept as they are
    QJsonObject state = WidgetState::Save(this, this->GeneralBoxesNames());
    state[STATE_KEY_BYTES] = QString::fromLatin1(this->CurrentBytes.toBase64());

    SerializedObject object;
    object.objName = this->objectName();
    object.serializedObj = state;
    return object;
}

bool UiEncoding::RestoreObjectState(const SerializedObject &previousState)
{
    // Nothing saved: the tool as it was made is the state
    if( previousState.serializedObj.isNull() )
        return true;
    if( !previousState.serializedObj.canConvert<QJsonObject>() )
    {
        qWarning().noquote().nospace() << "State of " << this->objectName() << " is not an object";
        return false;
    }
    const QJsonObject state = previousState.serializedObj.toJsonObject();

    // Each box of a pair (URL, HTML) would update the other: both are restored as they were saved
    this->BypassOnChangeEventFlag = true;
    const bool restored = WidgetState::Restore(this, state);
    this->BypassOnChangeEventFlag = false;
    if( !restored )
        return false;

    const QByteArray::FromBase64Result bytes = QByteArray::fromBase64Encoding(state.value(STATE_KEY_BYTES).toString().toLatin1(),
                                                                              QByteArray::AbortOnBase64DecodingErrors);
    if( !state.value(STATE_KEY_BYTES).isString() || !bytes )
    {
        qWarning().noquote().nospace() << "Bytes of " << this->objectName() << " not restored: not base64";
        return false;
    }
    if( !bytes.decoded.isEmpty() )
        this->EncodeDecode_General_UpdateAllFieldsFromQByteArray(bytes.decoded, QString());
    return true;
}
