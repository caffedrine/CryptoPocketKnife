#ifndef CRYPTOPOCKETKNIFE_UISHODAN_H
#define CRYPTOPOCKETKNIFE_UISHODAN_H

#include <QWidget>
#include <QUtils/QSerializableObject.h>
#include "UserSettings.h"

QT_BEGIN_NAMESPACE
namespace Ui
{
    class UiShodan;
}
QT_END_NAMESPACE

class UiShodan: public QWidget, public QSerializableObject
{
Q_OBJECT

public:
    explicit UiShodan(QWidget *parent = nullptr);
    ~UiShodan() override;

    // The tool in the workspace: what the user entered, see WidgetState
    SerializedObject SaveObjectState() override;
    bool RestoreObjectState(const SerializedObject &previousState) override;

protected slots:
    void pushButton_shodanSettings_SaveKey_clicked();
    void pushButton_shodanSettings_TestApiKey_clicked();
    void pushButton_shodanSettings_GetSearchFilters_clicked();
    void pushButton_ManualQuery_GetResults_clicked();
    void pushButton_ManualQuery_Count_clicked();
    void on_pushButton_ManualQuery_CopyOutputData_clicked();

private:
    Ui::UiShodan *ui;
};


#endif //CRYPTOPOCKETKNIFE_UISHODAN_H
