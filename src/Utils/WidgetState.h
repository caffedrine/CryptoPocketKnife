#ifndef CRYPTOPOCKETKNIFE_WIDGETSTATE_H
#define CRYPTOPOCKETKNIFE_WIDGETSTATE_H

#include <QJsonObject>
#include <QStringList>
#include <QUtils/QSerializableObject.h>

class QWidget;

// What the user entered in the plain Qt widgets of a tool (texts, choices, the tab shown, table rows), kept in the workspace
// with it. A tool calls it from its SaveObjectState() / RestoreObjectState(): the workspace calls those itself.
//
// The widgets are found by object name, under the tool:
//   - a widget that serializes itself is another tool: it keeps its own widgets, they are left out here;
//   - a tab widget is no tool, even one that serializes itself (it keeps the tools of its pages): the widgets of its pages
//     belong to the tool around it;
//   - widgets without a name, or with a name Qt gave them ("qt_..."), are no input of the tool.
//
// The values are applied in this order: the choices first (combo boxes, check boxes, spin boxes), the texts the user can edit,
// then the read-only ones. A tool computes its outputs when its inputs change: the outputs saved come last, as they were.
// Read-only rich texts are kept as HTML, they may be formatted; every other text is plain.
class WidgetState
{
public:
    // The values of the widgets of root. excluded: object names that are not kept (a secret kept in the settings, a text
    // the tool computes again itself)
    static QJsonObject Save(const QWidget *root, const QStringList &excluded = QStringList());
    // Applies what Save() kept. The workspace is input like any other: a value of the wrong type, or for a widget that is
    // not there any more, is left out. False when state is not one Save() made
    static bool Restore(QWidget *root, const QJsonObject &state);

    // The same, as the state of a QSerializableObject: what a tool without other state returns
    static SerializedObject SaveObject(const QWidget *root, const QStringList &excluded = QStringList());
    static bool RestoreObject(QWidget *root, const SerializedObject &state);
};

#endif //CRYPTOPOCKETKNIFE_WIDGETSTATE_H
