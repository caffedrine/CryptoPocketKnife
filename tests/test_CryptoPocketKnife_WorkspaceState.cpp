// Tests of what the workspace keeps of the tabs of the window: the tabs of the window come back as they were, and each
// tool saves what the user entered (WidgetState) and gets it back. Saved and read as the workspace does it, through JSON.
//
// The tabs are the real ones of the application (MainWidget). The preferences of this run are in a temporary folder of
// its own (<project name>_USERDATA_DIR), never the ones of the machine. Run offscreen

#include <QtTest>
#include <QApplication>
#include <QComboBox>
#include <QJsonDocument>
#include <QLineEdit>
#include <QMainWindow>
#include <QPushButton>
#include <QStatusBar>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTextEdit>
#include <QSpinBox>
#include <QGlobals/QAppInfo.h>
#include <QSecurity/Crypto/Providers/BuiltInProviders.h>
#include <QWidgets/QTabWidgetExtended/QTabWidgetExtended.h>
#include <QUtils/QSerializableObject.h>

#include "UserSettings.h"
#include "Utils/WidgetState.h"
#include "ui/MainWidget.h"
#include "ui/Certificates/UiCertificates.h"
#include "ui/Ciphers/UiAesCipher.h"
#include "ui/DSA/UiDsaSECP.h"
#include "ui/Encoding/UiEncoding.h"
#include "ui/Hashes/UiHashes.h"
#include "ui/KeyExchange/UiKexX25519.h"
#include "ui/Mac/UiHmacSha.h"
#include "ui/OSINT/UiShodan.h"
#include "ui/Web/UiWebScrapper.h"

namespace
{
const QString PROJECT_NAME = "CryptoPocketKnifeWorkspaceTest";
const QString AES_KEY = "00112233445566778899aabbccddeeff";
const QString SHODAN_API_KEY = "TEST-ONLY-API-KEY";
const QString SHA256_OF_ABC = "BA 78 16 BF 8F 01 CF EA 41 41 40 DE 5D AE 22 23 B0 03 61 A3 96 17 7A 9C B4 10 FF 61 F2 00 15 AD";

// A window as MainWindow makes it: a tab widget of MainWidget pages, made by its factory
class Window
{
public:
    Window()
    {
        this->window.setObjectName("MainWindow");
        this->tabs->setObjectName("tabWidget");
        this->window.setCentralWidget(this->tabs);
        this->window.setStatusBar(this->statusBar);
        this->tabs->RegisterTabFactory([this](const QString &) -> QPair<QWidget *, QVariant> {
            return {new MainWidget(this->statusBar, &this->window), QVariantMap()};
        });
    }

    QMainWindow window;
    QStatusBar *statusBar = new QStatusBar(&this->window);
    QTabWidgetExtended *tabs = new QTabWidgetExtended(&this->window);

    MainWidget *Page(int index) const { return qobject_cast<MainWidget *>(this->tabs->widget(index)); }

    // Saved as the workspace saves it, and read back from its JSON
    SerializedObjectsTree Save()
    {
        const QByteArray json = QSerializableObject::SaveChildrenObjectsState(&this->window).toJsonDocument().toJson();
        return SerializedObjectsTree::fromJsonDocument(QJsonDocument::fromJson(json));
    }

    QStringList Restore(const SerializedObjectsTree &tree)
    {
        QSerializedTreeRestorer restorer(&this->window, tree);
        while( restorer.Step() ) {}
        return restorer.Problems();
    }
};

// The widget of a tool on a page: names repeat from one tool to another
template<class Tool, class Widget>
Widget *Find(QWidget *page, const char *name)
{
    Tool *tool = page->findChild<Tool *>();
    return (tool != nullptr) ? tool->template findChild<Widget *>(name) : nullptr;
}
}

class TestWorkspaceState : public QObject
{
    Q_OBJECT

    QTemporaryDir userData;

private slots:
    void initTestCase();
    void testWindowTabsComeBack();
    void testToolsComeBack();
    void testToolsInTabPagesComeBack();
    void testSecretIsNotSaved();
    void testEncodingBoxesAreMadeFromTheBytes();
    void testClearedEncodingStaysCleared();
    void testUnknownVersionIsRefused();
    void testValueOfTheWrongTypeIsLeftOut();
    void testEmptyInputsRestoreQuietly();
    void testSpinBoxTakesWholeNumbersOnly();
};

void TestWorkspaceState::initTestCase()
{
    // The preferences of this run, in a folder of its own: the tools read their defaults from them
    QVERIFY(this->userData.isValid());
    QAppInfo::SetProjectInfo(PROJECT_NAME, "");
    qputenv(PROJECT_NAME.toUpper().toLatin1() + "_USERDATA_DIR", this->userData.path().toLocal8Bit());
    UserSettings::Init();

    // As the application starts: the tools hash and encrypt with them
    QVERIFY(Base::Crypto::RegisterBuiltInProviders() == Base::Crypto::Status::Ok);
}

void TestWorkspaceState::testWindowTabsComeBack()
{
    Window saved;
    QVERIFY(saved.tabs->CreateNewTab("First") >= 0);
    QVERIFY(saved.tabs->CreateNewTab("Second") >= 0);
    // A widget of MainWidget itself, on a page of one of its tab widgets
    saved.Page(0)->findChild<QLineEdit *>("lineEdit_Utils_DateTime")->setText("2026-12-06 12:00:00");
    saved.Page(1)->findChild<QLineEdit *>("lineEdit_Utils_LinuxTimestamp")->setText("1796572800");
    saved.tabs->setCurrentIndex(1);

    // The tab widgets made in the designer, without a tab factory, are restored as well: no problem anywhere
    Window restored;
    const QStringList problems = restored.Restore(saved.Save());
    QVERIFY2(problems.isEmpty(), qPrintable(problems.join("; ")));

    QCOMPARE(restored.tabs->count(), 2);
    QCOMPARE(restored.tabs->tabText(0), QString("First"));
    QCOMPARE(restored.tabs->tabText(1), QString("Second"));
    QCOMPARE(restored.tabs->currentIndex(), 1);
    QVERIFY(restored.Page(0) != nullptr && restored.Page(1) != nullptr);
    QCOMPARE(restored.Page(0)->findChild<QLineEdit *>("lineEdit_Utils_DateTime")->text(), QString("2026-12-06 12:00:00"));
    QCOMPARE(restored.Page(1)->findChild<QLineEdit *>("lineEdit_Utils_LinuxTimestamp")->text(), QString("1796572800"));
}

void TestWorkspaceState::testToolsComeBack()
{
    // Each tool on its own: what it saves, a new one of its kind restores
    UiAesCipher aes;
    aes.findChild<QLineEdit *>("lineEdit_Key")->setText(AES_KEY);
    aes.findChild<QComboBox *>("comboBox_AesMode")->setCurrentIndex(1);
    aes.findChild<QTextEdit *>("textEdit_Input")->setPlainText("cafebabe");
    UiAesCipher aesRestored;
    QVERIFY(aesRestored.RestoreObjectState(aes.SaveObjectState()));
    QCOMPARE(aesRestored.findChild<QLineEdit *>("lineEdit_Key")->text(), AES_KEY);
    QCOMPARE(aesRestored.findChild<QComboBox *>("comboBox_AesMode")->currentText(), aes.findChild<QComboBox *>("comboBox_AesMode")->currentText());
    QCOMPARE(aesRestored.findChild<QTextEdit *>("textEdit_Input")->toPlainText(), QString("cafebabe"));

    // An output the tool computes from its input
    UiHashes hashes;
    hashes.findChild<QTextEdit *>("textBrowser_SHA2_InputBytes")->setPlainText("616263");
    UiHashes hashesRestored;
    QVERIFY(hashesRestored.RestoreObjectState(hashes.SaveObjectState()));
    QCOMPARE(hashesRestored.findChild<QLineEdit *>("lineEdit_SHA2_256_OUTPUT")->text(), SHA256_OF_ABC);

    UiHmacSha hmac;
    hmac.findChild<QLineEdit *>("lineEdit_Key")->setText("6b6579");
    UiHmacSha hmacRestored;
    QVERIFY(hmacRestored.RestoreObjectState(hmac.SaveObjectState()));
    QCOMPARE(hmacRestored.findChild<QLineEdit *>("lineEdit_Key")->text(), QString("6b6579"));

    UiKexX25519 kex;
    kex.findChild<QLineEdit *>("textEdit_ownPrivateKey")->setText("77076d0a");
    UiKexX25519 kexRestored;
    QVERIFY(kexRestored.RestoreObjectState(kex.SaveObjectState()));
    QCOMPARE(kexRestored.findChild<QLineEdit *>("textEdit_ownPrivateKey")->text(), QString("77076d0a"));

    UiDsaSECP secp;
    secp.findChild<QComboBox *>("comboBox_AlgoName")->setCurrentIndex(2);
    UiDsaSECP secpRestored;
    QVERIFY(secpRestored.RestoreObjectState(secp.SaveObjectState()));
    QCOMPARE(secpRestored.findChild<QComboBox *>("comboBox_AlgoName")->currentText(), secp.findChild<QComboBox *>("comboBox_AlgoName")->currentText());

    UiShodan shodan;
    shodan.findChild<QLineEdit *>("lineEdit_ManualQuery_Query")->setText("port:22");
    UiShodan shodanRestored;
    QVERIFY(shodanRestored.RestoreObjectState(shodan.SaveObjectState()));
    QCOMPARE(shodanRestored.findChild<QLineEdit *>("lineEdit_ManualQuery_Query")->text(), QString("port:22"));

    // Table rows
    UiWebScrapper scrapper;
    QTableWidget *table = scrapper.findChild<QTableWidget *>("tableWidget_WebScraper");
    table->setRowCount(1);
    table->setItem(0, 1, new QTableWidgetItem("example.com"));
    UiWebScrapper scrapperRestored;
    QVERIFY(scrapperRestored.RestoreObjectState(scrapper.SaveObjectState()));
    table = scrapperRestored.findChild<QTableWidget *>("tableWidget_WebScraper");
    QCOMPARE(table->rowCount(), 1);
    QVERIFY(table->item(0, 1) != nullptr);
    QCOMPARE(table->item(0, 1)->text(), QString("example.com"));
}

void TestWorkspaceState::testToolsInTabPagesComeBack()
{
    Window saved;
    QVERIFY(saved.tabs->CreateNewTab("First") >= 0);
    QVERIFY(saved.tabs->CreateNewTab("Second") >= 0);
    MainWidget *first = saved.Page(0);
    MainWidget *second = saved.Page(1);
    QVERIFY(first != nullptr && second != nullptr);

    // Tools on the pages of the inner tab widgets, at several depths
    Find<UiAesCipher, QLineEdit>(first, "lineEdit_Key")->setText(AES_KEY);
    Find<UiAesCipher, QComboBox>(first, "comboBox_AesMode")->setCurrentIndex(1);
    const QString aesMode = Find<UiAesCipher, QComboBox>(first, "comboBox_AesMode")->currentText();
    Find<UiAesCipher, QTextEdit>(first, "textEdit_Input")->setPlainText("cafebabe");
    Find<UiHashes, QTextEdit>(first, "textBrowser_SHA2_InputBytes")->setPlainText("616263");
    Find<UiHmacSha, QLineEdit>(first, "lineEdit_Key")->setText("6b6579");
    Find<UiKexX25519, QLineEdit>(first, "textEdit_ownPrivateKey")->setText("77076d0a");
    Find<UiDsaSECP, QComboBox>(first, "comboBox_AlgoName")->setCurrentIndex(2);
    const QString curve = Find<UiDsaSECP, QComboBox>(first, "comboBox_AlgoName")->currentText();
    Find<UiShodan, QLineEdit>(first, "lineEdit_ManualQuery_Query")->setText("port:22");
    QTableWidget *table = Find<UiWebScrapper, QTableWidget>(first, "tableWidget_WebScraper");
    table->setRowCount(1);
    table->setItem(0, 1, new QTableWidgetItem("example.com"));
    // A widget of MainWidget itself, and the tool it shows
    first->findChild<QLineEdit *>("lineEdit_Utils_DateTime")->setText("2026-12-06 12:00:00");
    first->findChild<QTabWidget *>("tabWidget_MainTabs")->setCurrentIndex(3);
    Find<UiEncoding, QTextEdit>(second, "textEdit_EncodeDecode_General_Ascii")->setPlainText("second tab");
    saved.tabs->setCurrentIndex(1);

    Window restored;
    const QStringList problems = restored.Restore(saved.Save());
    QVERIFY2(problems.isEmpty(), qPrintable(problems.join("; ")));

    QCOMPARE(restored.tabs->count(), 2);
    QCOMPARE(restored.tabs->tabText(0), QString("First"));
    QCOMPARE(restored.tabs->tabText(1), QString("Second"));
    QCOMPARE(restored.tabs->currentIndex(), 1);
    first = restored.Page(0);
    second = restored.Page(1);
    QVERIFY(first != nullptr && second != nullptr);

    QCOMPARE((Find<UiAesCipher, QLineEdit>(first, "lineEdit_Key")->text()), AES_KEY);
    QCOMPARE((Find<UiAesCipher, QComboBox>(first, "comboBox_AesMode")->currentText()), aesMode);
    QCOMPARE((Find<UiAesCipher, QTextEdit>(first, "textEdit_Input")->toPlainText()), QString("cafebabe"));
    QCOMPARE((Find<UiHashes, QLineEdit>(first, "lineEdit_SHA2_256_OUTPUT")->text()), SHA256_OF_ABC);
    QCOMPARE((Find<UiHmacSha, QLineEdit>(first, "lineEdit_Key")->text()), QString("6b6579"));
    QCOMPARE((Find<UiKexX25519, QLineEdit>(first, "textEdit_ownPrivateKey")->text()), QString("77076d0a"));
    QCOMPARE((Find<UiDsaSECP, QComboBox>(first, "comboBox_AlgoName")->currentText()), curve);
    QCOMPARE((Find<UiShodan, QLineEdit>(first, "lineEdit_ManualQuery_Query")->text()), QString("port:22"));
    table = Find<UiWebScrapper, QTableWidget>(first, "tableWidget_WebScraper");
    QCOMPARE(table->rowCount(), 1);
    QVERIFY(table->item(0, 1) != nullptr);
    QCOMPARE(table->item(0, 1)->text(), QString("example.com"));
    QCOMPARE(first->findChild<QLineEdit *>("lineEdit_Utils_DateTime")->text(), QString("2026-12-06 12:00:00"));
    QCOMPARE(first->findChild<QTabWidget *>("tabWidget_MainTabs")->currentIndex(), 3);
    QCOMPARE((Find<UiEncoding, QTextEdit>(second, "textEdit_EncodeDecode_General_Ascii")->toPlainText()), QString("second tab"));
}

void TestWorkspaceState::testSecretIsNotSaved()
{
    Window saved;
    QVERIFY(saved.tabs->CreateNewTab() >= 0);
    Find<UiShodan, QLineEdit>(saved.Page(0), "lineEdit_shodanSettings_ApiKey")->setText(SHODAN_API_KEY);

    const QByteArray json = QSerializableObject::SaveChildrenObjectsState(&saved.window).toJsonDocument().toJson();
    QVERIFY(!json.contains(SHODAN_API_KEY.toLatin1()));
}

void TestWorkspaceState::testEncodingBoxesAreMadeFromTheBytes()
{
    UiEncoding saved;
    saved.findChild<QTextEdit *>("textEdit_EncodeDecode_General_Ascii")->setPlainText("hello world");
    saved.findChild<QTextEdit *>("textEdit_EncodeDecode_UrlDecoded")->setPlainText("a b&c");
    const QString urlEncoded = saved.findChild<QTextEdit *>("textEdit_EncodeDecode_UrlEncoded")->toPlainText();

    UiEncoding restored;
    QVERIFY(restored.RestoreObjectState(saved.SaveObjectState()));
    QCOMPARE(restored.findChild<QTextEdit *>("textEdit_EncodeDecode_General_HEX")->toPlainText(), QString("68 65 6c 6c 6f 20 77 6f 72 6c 64"));
    QCOMPARE(restored.findChild<QTextEdit *>("textEdit_EncodeDecode_General_Ascii")->toPlainText(), QString("hello world"));
    QCOMPARE(restored.findChild<QTextEdit *>("textEdit_EncodeDecode_General_RawData")->toPlainText(), QString("hello world"));
    QCOMPARE(restored.findChild<QTextEdit *>("textEdit_EncodeDecode_UrlDecoded")->toPlainText(), QString("a b&c"));
    QCOMPARE(restored.findChild<QTextEdit *>("textEdit_EncodeDecode_UrlEncoded")->toPlainText(), urlEncoded);
}

void TestWorkspaceState::testClearedEncodingStaysCleared()
{
    UiEncoding saved;
    saved.findChild<QTextEdit *>("textEdit_EncodeDecode_General_Ascii")->setPlainText("gone");
    QTest::mouseClick(saved.findChild<QPushButton *>("pushButton_EncodeDecode_General_ClearAll"), Qt::LeftButton);

    UiEncoding restored;
    QVERIFY(restored.RestoreObjectState(saved.SaveObjectState()));
    QVERIFY(restored.findChild<QTextEdit *>("textEdit_EncodeDecode_General_Ascii")->toPlainText().isEmpty());
    QVERIFY(restored.findChild<QTextEdit *>("textEdit_EncodeDecode_General_HEX")->toPlainText().isEmpty());
}

void TestWorkspaceState::testUnknownVersionIsRefused()
{
    UiAesCipher tool;
    QLineEdit *key = tool.findChild<QLineEdit *>("lineEdit_Key");
    key->setText(AES_KEY);
    QJsonObject state = WidgetState::Save(&tool);
    state["version"] = 2;
    key->clear();

    QTest::ignoreMessage(QtWarningMsg, QRegularExpression("unknown version"));
    QVERIFY(!WidgetState::Restore(&tool, state));
    QVERIFY(key->text().isEmpty());
}

void TestWorkspaceState::testValueOfTheWrongTypeIsLeftOut()
{
    UiAesCipher tool;
    QLineEdit *key = tool.findChild<QLineEdit *>("lineEdit_Key");
    QLineEdit *iv = tool.findChild<QLineEdit *>("lineEdit_IV");
    QComboBox *mode = tool.findChild<QComboBox *>("comboBox_AesMode");
    const int modeBefore = mode->currentIndex();
    key->setText(AES_KEY);
    QJsonObject state = WidgetState::Save(&tool);

    // A workspace file is input like any other: one value that does not fit says nothing about the others
    QJsonObject values = state["values"].toObject();
    values["lineEdit_IV"] = 42;
    values["comboBox_AesMode"] = "no such mode";
    values["no_such_widget"] = "ignored";
    state["values"] = values;
    key->clear();
    iv->setText("kept");

    QTest::ignoreMessage(QtWarningMsg, QRegularExpression("lineEdit_IV not restored"));
    QTest::ignoreMessage(QtWarningMsg, QRegularExpression("comboBox_AesMode not restored"));
    QVERIFY(WidgetState::Restore(&tool, state));
    QCOMPARE(key->text(), AES_KEY);
    QCOMPARE(iv->text(), QString("kept"));
    QCOMPARE(mode->currentIndex(), modeBefore);
}

namespace
{
// Errors the tools log while a test runs
QStringList g_criticals;
void CollectCriticals(QtMsgType type, const QMessageLogContext &, const QString &message)
{
    if( type == QtCriticalMsg )
        g_criticals.append(message);
}
}

void TestWorkspaceState::testEmptyInputsRestoreQuietly()
{
    // Restoring empty inputs is no change: a tool that parses its input on every change has nothing to complain about
    UiCertificates saved;
    UiCertificates restored;
    const SerializedObject state = saved.SaveObjectState();

    g_criticals.clear();
    const QtMessageHandler previous = qInstallMessageHandler(CollectCriticals);
    const bool ok = restored.RestoreObjectState(state);
    qInstallMessageHandler(previous);

    QVERIFY(ok);
    QVERIFY2(g_criticals.isEmpty(), qPrintable(g_criticals.join("; ")));
}

void TestWorkspaceState::testSpinBoxTakesWholeNumbersOnly()
{
    QWidget tool;
    tool.setObjectName("tool");
    QSpinBox *spinBox = new QSpinBox(&tool);
    spinBox->setObjectName("spinBox");
    spinBox->setRange(0, 100);

    // JSON keeps every number as a double: a fraction or a number no int holds is not the value of a spin box
    for( const double number: {2.5, 1e12} )
    {
        spinBox->setValue(9);
        QJsonObject state = WidgetState::Save(&tool);
        QJsonObject values = state["values"].toObject();
        values["spinBox"] = number;
        state["values"] = values;
        QTest::ignoreMessage(QtWarningMsg, QRegularExpression("tool/spinBox not restored"));
        QVERIFY(WidgetState::Restore(&tool, state));
        QCOMPARE(spinBox->value(), 9);
    }

    spinBox->setValue(42);
    const QJsonObject state = WidgetState::Save(&tool);
    spinBox->setValue(0);
    QVERIFY(WidgetState::Restore(&tool, state));
    QCOMPARE(spinBox->value(), 42);
}

QTEST_MAIN(TestWorkspaceState)
#include "test_CryptoPocketKnife_WorkspaceState.moc"
