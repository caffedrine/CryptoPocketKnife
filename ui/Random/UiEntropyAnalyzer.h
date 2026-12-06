#ifndef CRYPTOPOCKETKNIFE_UIENTROPYANALYZER_H
#define CRYPTOPOCKETKNIFE_UIENTROPYANALYZER_H

#include <QMainWindow>
#include <QUtils/QSerializableObject.h>

QT_BEGIN_NAMESPACE
namespace Ui {
class UiEntropyAnalyzer;
}
QT_END_NAMESPACE

class UiEntropyAnalyzer: public QMainWindow, public QSerializableObject
{
Q_OBJECT

public:
    explicit UiEntropyAnalyzer(QWidget *parent = nullptr);
    ~UiEntropyAnalyzer() override;

    // The tool in the workspace: what the user entered, see WidgetState
    SerializedObject SaveObjectState() override;
    bool RestoreObjectState(const SerializedObject &previousState) override;

private:
    Ui::UiEntropyAnalyzer *ui;

protected slots:
    void on_pushButton_AnalyzeInput_clicked();
    void on_pushButton_LoadFiles_clicked();
    void OnRawDataFileDragged(QString filename);
};


#endif //CRYPTOPOCKETKNIFE_UIENTROPYANALYZER_H
