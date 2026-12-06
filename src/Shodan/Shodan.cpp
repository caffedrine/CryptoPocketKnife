#include <QCoreApplication>
#include <QFileInfo>
#include "Shodan.h"

Shodan::Shodan(QString apiKey): ApiKey(apiKey)
{
    this->http = new HttpJsonClient();
    this->http->GetHttpHandler()->setHeaders({
        { "User-Agent", QFileInfo(QCoreApplication::applicationFilePath()).completeBaseName().toUtf8() },
        { "Content-Type", "application/json" }
    });
    this->http->GetHttpHandler()->setTimeout(10000);
}

Shodan::~Shodan()
{
    delete this->http;
    this->http = nullptr;
}

QString Shodan::MaskApiKey(QString text) const
{
    // An empty key would put "xxx" between every character
    return this->ApiKey.isEmpty() ? text : text.replace(this->ApiKey, "xxx");
}

QJsonDocument Shodan::CallApi(QNetworkAccessManager::Operation method, const QString& endpoint)
{
    if( method != QNetworkAccessManager::Operation::GetOperation )
    {
        qDebug() << "Wrong method!";
        return QJsonDocument();
    }

    const QString url = this->BASE_PATH + endpoint;
    qDebug().noquote().nospace() << "SHODAN REQUEST: GET " << this->MaskApiKey(url);

    // Waits for the response. A failed request gives {"error": "<description>"}
    QJsonDocument output = this->http->CallApiSync("GET", url);

    // The API key is part of the URL: keep it out of the error shown to the user
    if( output.isObject() && output.object().contains("error") )
    {
        const QString error = this->MaskApiKey(output.object().value("error").toString());
        qDebug().noquote().nospace() << "SHODAN ERROR: " << error;
        output = QJsonDocument(QJsonObject{{ "error", error }});
    }

    return output;
}
