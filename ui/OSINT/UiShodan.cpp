#include "UiShodan.h"
#include "ui_UiShodan.h"

#include <QApplication>
#include <QClipboard>
#include <QMessageBox>
#include <QUtils/QUtils.h>
#include <QWidgets/QWidgetsUtils.h>
#include "Shodan/Shodan.h"
#include "Utils/WidgetState.h"

UiShodan::UiShodan(QWidget *parent): QWidget(parent), ui(new Ui::UiShodan)
{
    ui->setupUi(this);
    QObject::connect(this->ui->pushButton_shodanSettings_SaveKey, SIGNAL(clicked()), this, SLOT(pushButton_shodanSettings_SaveKey_clicked()));
    QObject::connect(this->ui->pushButton_shodanSettings_TestApiKey, SIGNAL(clicked()), this, SLOT(pushButton_shodanSettings_TestApiKey_clicked()));
    QObject::connect(this->ui->pushButton_shodanSettings_GetSearchFilters, SIGNAL(clicked()), this, SLOT(pushButton_shodanSettings_GetSearchFilters_clicked()));

    QObject::connect(this->ui->pushButton_ManualQuery_GetResults, SIGNAL(clicked()), this, SLOT(pushButton_ManualQuery_GetResults_clicked()));
    QObject::connect(this->ui->pushButton_ManualQuery_Count, SIGNAL(clicked()), this, SLOT(pushButton_ManualQuery_Count_clicked()));


    this->ui->lineEdit_shodanSettings_ApiKey->setText( UserSettings::ShodanApiKey->GetVal().toString() );
}

UiShodan::~UiShodan()
{
    delete ui;
}

void UiShodan::pushButton_shodanSettings_SaveKey_clicked()
{
    UserSettings::ShodanApiKey->SetVal( this->ui->lineEdit_shodanSettings_ApiKey->text() );
}

void UiShodan::pushButton_shodanSettings_TestApiKey_clicked()
{
    Base::Utils::Widgets::push_button::PushButtonStartLoading( this->ui->pushButton_shodanSettings_TestApiKey );

    Shodan shodan( UserSettings::ShodanApiKey->GetVal().toString() );
    Base::Utils::Widgets::MsgBoxPopup("Shodan reply", shodan.GetAccountInfo());

    Base::Utils::Widgets::push_button::PushButtonEndLoading( this->ui->pushButton_shodanSettings_TestApiKey );
}

void UiShodan::pushButton_shodanSettings_GetSearchFilters_clicked()
{
    Base::Utils::Widgets::push_button::PushButtonStartLoading( this->ui->pushButton_shodanSettings_GetSearchFilters );

    Shodan shodan( UserSettings::ShodanApiKey->GetVal().toString() );
    Base::Utils::Widgets::RichTextBoxPopup("Shodan reply", shodan.GetSearchFilters());

    Base::Utils::Widgets::push_button::PushButtonEndLoading( this->ui->pushButton_shodanSettings_GetSearchFilters );
}

void UiShodan::pushButton_ManualQuery_GetResults_clicked()
{
    const int RetryAttempts = 5;
    QString pushButtonOrigText = this->ui->pushButton_ManualQuery_GetResults->text();

    //QMap<QString, QMap<QString, QString>>
    this->ui->plainTextEdit_ManualQuery_Results->clear();
    this->ui->lineEdit_ManualQuery_Count->clear();

    Base::Utils::Widgets::push_button::PushButtonStartLoading( this->ui->pushButton_ManualQuery_GetResults );

    QString header = "ip,timestamp,product,country,isp,hostname,asn";
    this->ui->plainTextEdit_ManualQuery_Results->setPlainText(header);

    Shodan shodan( UserSettings::ShodanApiKey->GetVal().toString() );
    int resultsCount = shodan.GetCountByQuery(this->ui->lineEdit_ManualQuery_Query->text()).toInt();
    this->ui->lineEdit_ManualQuery_Count->setText(QString::number(resultsCount));

    int CurrentAttempts = 0;
    for( int i = 1; i <= resultsCount/100 + 1; i++ )
    {
        if( CurrentAttempts > RetryAttempts )
        {
            qDebug().noquote().nospace() << "Maximum attempts reached for page " << i << ". Breaking the execution";
            break;
        }

        this->ui->pushButton_ManualQuery_GetResults->setText(pushButtonOrigText + " " + QString::number(i) + "/" + QString::number((resultsCount/100) + 1));
        quint64 startTimestamp = QDateTime::currentMSecsSinceEpoch();
        QMap<QString, QJsonDocument> results = shodan.GetResultsByByQuery(this->ui->lineEdit_ManualQuery_Query->text(), i);
        if(results.contains("error"))
        {
            Base::Utils::Widgets::AlertPopup("Shodan error detected", results["error"].object().value("error").toString());
            i -= 1;
            CurrentAttempts++;
            continue;
        }

        for(auto r: results.toStdMap())
        {
            QString line = r.second.object().value("ip_str").toString();
            line += "," + r.second.object().value("timestamp").toString();
            line += "," + r.second.object().value("product").toString().toUtf8().replace('\0', "");
            line += "," + r.second.object().value("location").toObject().value("country_code").toString();
            line += "," + r.second.object().value("isp").toString();
            line += "," +  (!r.second.object().value("hostnames").toArray().isEmpty() ? r.second.object().value("hostnames").toArray()[0].toString() : "");
            line += "," + r.second.object().value("asn").toString();
            this->ui->plainTextEdit_ManualQuery_Results->appendPlainText(line);
        }

        CurrentAttempts = 0;

        while( QDateTime::currentMSecsSinceEpoch() - startTimestamp <= 2000 )
        {
            QCoreApplication::processEvents(QEventLoop::AllEvents, 100);
            Base::Utils::Time::SleepMs(10);
        }
    }

    Base::Utils::Widgets::push_button::PushButtonEndLoading( this->ui->pushButton_ManualQuery_GetResults );
    this->ui->pushButton_ManualQuery_GetResults->setText(pushButtonOrigText);
}

void UiShodan::pushButton_ManualQuery_Count_clicked()
{
    Base::Utils::Widgets::push_button::PushButtonStartLoading( this->ui->pushButton_ManualQuery_Count );

    Shodan shodan( UserSettings::ShodanApiKey->GetVal().toString() );
    QString total = shodan.GetCountByQuery(this->ui->lineEdit_ManualQuery_Query->text());
    this->ui->lineEdit_ManualQuery_Count->setText(total);

    Base::Utils::Widgets::push_button::PushButtonEndLoading( this->ui->pushButton_ManualQuery_Count );
}

void UiShodan::on_pushButton_ManualQuery_CopyOutputData_clicked()
{
    QString text = this->ui->plainTextEdit_ManualQuery_Results->toPlainText();
    text = text.right( text.length() - text.indexOf('\n') - 1 );

    QApplication::clipboard()->setText(text);
}

SerializedObject UiShodan::SaveObjectState()
{
    // The API key is a secret, kept in the user settings: not in the workspace
    return WidgetState::SaveObject(this, {this->ui->lineEdit_shodanSettings_ApiKey->objectName()});
}

bool UiShodan::RestoreObjectState(const SerializedObject &previousState)
{
    return WidgetState::RestoreObject(this, previousState);
}
