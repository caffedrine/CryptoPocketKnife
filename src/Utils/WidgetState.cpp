#include "WidgetState.h"

#include <QAbstractButton>
#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QJsonArray>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QRadioButton>
#include <QSpinBox>
#include <QSplitter>
#include <QTabWidget>
#include <QTableWidget>
#include <QTextEdit>
#include <QWidget>
#include <QDebug>

#include <cmath>
#include <limits>

namespace
{
    // Keys of the state. The version changes when a saved state cannot be read the same way any more
    constexpr QLatin1StringView STATE_KEY_VERSION("version");
    constexpr QLatin1StringView STATE_KEY_VALUES("values");
    constexpr int STATE_VERSION = 1;

    // The names Qt gives the widgets it makes inside others (a tab bar, a scroll area viewport)
    constexpr QLatin1StringView QT_INTERNAL_NAME_PREFIX("qt_");

    // The order the values are applied in, see the header
    enum class RestoreOrder
    {
        Choice,
        EditableText,
        ReadOnlyText,
        Table,
        NotKept
    };

    bool IsReadOnlyTextEdit(const QWidget *widget)
    {
        const QTextEdit *textEdit = qobject_cast<const QTextEdit *>(widget);
        return (textEdit != nullptr) && textEdit->isReadOnly();
    }

    bool IsReadOnlyText(const QWidget *widget)
    {
        if( const QLineEdit *lineEdit = qobject_cast<const QLineEdit *>(widget) )
            return lineEdit->isReadOnly();
        if( const QPlainTextEdit *plainTextEdit = qobject_cast<const QPlainTextEdit *>(widget) )
            return plainTextEdit->isReadOnly();
        return IsReadOnlyTextEdit(widget);
    }

    // A widget that serializes itself, other than a tab widget, is a tool of its own
    bool IsOtherTool(const QWidget *widget)
    {
        return (dynamic_cast<const QSerializableObject *>(widget) != nullptr) && (qobject_cast<const QTabWidget *>(widget) == nullptr);
    }

    RestoreOrder OrderOf(const QWidget *widget)
    {
        if( qobject_cast<const QLineEdit *>(widget) || qobject_cast<const QPlainTextEdit *>(widget) || qobject_cast<const QTextEdit *>(widget) )
            return IsReadOnlyText(widget) ? RestoreOrder::ReadOnlyText : RestoreOrder::EditableText;
        if( qobject_cast<const QTableWidget *>(widget) )
            return RestoreOrder::Table;
        if( qobject_cast<const QComboBox *>(widget) || qobject_cast<const QCheckBox *>(widget) || qobject_cast<const QRadioButton *>(widget)
            || qobject_cast<const QSpinBox *>(widget) || qobject_cast<const QDoubleSpinBox *>(widget) || qobject_cast<const QSplitter *>(widget) )
            return RestoreOrder::Choice;
        // A plain tab widget: the tab it shows is kept here. One that serializes itself keeps it in its own state
        if( qobject_cast<const QTabWidget *>(widget) && (dynamic_cast<const QSerializableObject *>(widget) == nullptr) )
            return RestoreOrder::Choice;
        return RestoreOrder::NotKept;
    }

    // The widgets of a value hold no other values: what is inside them (the line edit of a combo box) is theirs
    bool HoldsValues(const QWidget *widget)
    {
        const RestoreOrder order = OrderOf(widget);
        return (order == RestoreOrder::NotKept) || qobject_cast<const QTabWidget *>(widget) || qobject_cast<const QSplitter *>(widget);
    }

    // The widgets of the tool with a value kept, depth first: always in the same order, the first of a name wins
    void CollectWidgets(const QObject *parent, QList<QWidget *> *widgets)
    {
        for( QObject *child: parent->children() )
        {
            QWidget *widget = qobject_cast<QWidget *>(child);
            if( (widget == nullptr) || IsOtherTool(widget) )
                continue;

            const QString name = widget->objectName();
            if( !name.isEmpty() && !name.startsWith(QT_INTERNAL_NAME_PREFIX) && (OrderOf(widget) != RestoreOrder::NotKept) )
                widgets->append(widget);

            if( HoldsValues(widget) )
                CollectWidgets(widget, widgets);
        }
    }

    QJsonValue SaveTable(const QTableWidget *table)
    {
        QJsonArray rows;
        for( int row = 0; row < table->rowCount(); ++row )
        {
            QJsonArray cells;
            for( int column = 0; column < table->columnCount(); ++column )
            {
                const QTableWidgetItem *item = table->item(row, column);
                cells.append(item != nullptr ? item->text() : QString());
            }
            rows.append(cells);
        }
        return rows;
    }

    QJsonValue SaveValue(const QWidget *widget)
    {
        if( const QLineEdit *lineEdit = qobject_cast<const QLineEdit *>(widget) )
            return lineEdit->text();
        if( const QPlainTextEdit *plainTextEdit = qobject_cast<const QPlainTextEdit *>(widget) )
            return plainTextEdit->toPlainText();
        if( const QTextEdit *textEdit = qobject_cast<const QTextEdit *>(widget) )
            return textEdit->isReadOnly() ? textEdit->toHtml() : textEdit->toPlainText();
        if( const QComboBox *comboBox = qobject_cast<const QComboBox *>(widget) )
            return comboBox->currentText();
        if( const QAbstractButton *button = qobject_cast<const QAbstractButton *>(widget) )
            return button->isChecked();
        if( const QSpinBox *spinBox = qobject_cast<const QSpinBox *>(widget) )
            return spinBox->value();
        if( const QDoubleSpinBox *doubleSpinBox = qobject_cast<const QDoubleSpinBox *>(widget) )
            return doubleSpinBox->value();
        if( const QSplitter *splitter = qobject_cast<const QSplitter *>(widget) )
            return QString::fromLatin1(splitter->saveState().toBase64());
        if( const QTabWidget *tabWidget = qobject_cast<const QTabWidget *>(widget) )
            return tabWidget->currentIndex();
        if( const QTableWidget *table = qobject_cast<const QTableWidget *>(widget) )
            return SaveTable(table);
        return QJsonValue();
    }

    bool RestoreTable(QTableWidget *table, const QJsonValue &value)
    {
        if( !value.isArray() )
            return false;

        const QJsonArray rows = value.toArray();
        table->clearContents();
        table->setRowCount(static_cast<int>(rows.size()));
        for( int row = 0; row < rows.size(); ++row )
        {
            // A row of another shape is shown as far as it fits the columns of the table
            const QJsonArray cells = rows.at(row).toArray();
            for( int column = 0; (column < cells.size()) && (column < table->columnCount()); ++column )
            {
                if( cells.at(column).isString() )
                    table->setItem(row, column, new QTableWidgetItem(cells.at(column).toString()));
            }
        }
        return true;
    }

    // False when the value cannot be the one of this widget
    bool RestoreValue(QWidget *widget, const QJsonValue &value)
    {
        if( QLineEdit *lineEdit = qobject_cast<QLineEdit *>(widget) )
        {
            if( !value.isString() )
                return false;
            lineEdit->setText(value.toString());
            lineEdit->setCursorPosition(0);     // Long keys and hashes are read from their start
            return true;
        }
        if( QPlainTextEdit *plainTextEdit = qobject_cast<QPlainTextEdit *>(widget) )
        {
            if( !value.isString() )
                return false;
            // Set again, the same text would still be a change: the tool would work on it (an empty input is an error)
            if( plainTextEdit->toPlainText() != value.toString() )
                plainTextEdit->setPlainText(value.toString());
            return true;
        }
        if( QTextEdit *textEdit = qobject_cast<QTextEdit *>(widget) )
        {
            if( !value.isString() )
                return false;
            if( textEdit->isReadOnly() )
                textEdit->setHtml(value.toString());
            else if( textEdit->toPlainText() != value.toString() )    // As above: the same text is no change
                textEdit->setPlainText(value.toString());
            return true;
        }
        if( QComboBox *comboBox = qobject_cast<QComboBox *>(widget) )
        {
            if( !value.isString() )
                return false;
            const int index = comboBox->findText(value.toString());
            if( index >= 0 )
                comboBox->setCurrentIndex(index);
            else if( comboBox->isEditable() )
                comboBox->setEditText(value.toString());
            else
                return false;   // A choice the list does not have any more
            return true;
        }
        if( QAbstractButton *button = qobject_cast<QAbstractButton *>(widget) )
        {
            if( !value.isBool() )
                return false;
            button->setChecked(value.toBool());
            return true;
        }
        if( QSpinBox *spinBox = qobject_cast<QSpinBox *>(widget) )
        {
            // A whole number an int holds: JSON keeps any number as a double
            const double number = value.toDouble();
            if( !value.isDouble() || (number != std::trunc(number)) || (number < std::numeric_limits<int>::min())
                || (number > std::numeric_limits<int>::max()) )
                return false;
            spinBox->setValue(static_cast<int>(number));   // Kept within the range of the spin box by it
            return true;
        }
        if( QDoubleSpinBox *doubleSpinBox = qobject_cast<QDoubleSpinBox *>(widget) )
        {
            if( !value.isDouble() )
                return false;
            doubleSpinBox->setValue(value.toDouble());
            return true;
        }
        if( QSplitter *splitter = qobject_cast<QSplitter *>(widget) )
        {
            if( !value.isString() )
                return false;
            const QByteArray::FromBase64Result decoded = QByteArray::fromBase64Encoding(value.toString().toLatin1(),
                                                                                        QByteArray::AbortOnBase64DecodingErrors);
            return decoded && splitter->restoreState(decoded.decoded);
        }
        if( QTabWidget *tabWidget = qobject_cast<QTabWidget *>(widget) )
        {
            const int index = value.toInt(-1);
            if( !value.isDouble() || (index < 0) || (index >= tabWidget->count()) )
                return false;
            tabWidget->setCurrentIndex(index);
            return true;
        }
        if( QTableWidget *table = qobject_cast<QTableWidget *>(widget) )
            return RestoreTable(table, value);
        return false;
    }
}

QJsonObject WidgetState::Save(const QWidget *root, const QStringList &excluded)
{
    QList<QWidget *> widgets;
    if( root != nullptr )
        CollectWidgets(root, &widgets);

    QJsonObject values;
    for( const QWidget *widget: std::as_const(widgets) )
    {
        const QString name = widget->objectName();
        if( excluded.contains(name) || values.contains(name) )
            continue;
        values[name] = SaveValue(widget);
    }

    QJsonObject state;
    state[STATE_KEY_VERSION] = STATE_VERSION;
    state[STATE_KEY_VALUES] = values;
    return state;
}

bool WidgetState::Restore(QWidget *root, const QJsonObject &state)
{
    if( root == nullptr )
        return false;
    if( state.value(STATE_KEY_VERSION).toInt(-1) != STATE_VERSION )
    {
        qWarning().noquote().nospace() << "State of " << root->objectName() << " not restored: unknown version";
        return false;
    }
    if( !state.value(STATE_KEY_VALUES).isObject() )
    {
        qWarning().noquote().nospace() << "State of " << root->objectName() << " not restored: no values";
        return false;
    }
    const QJsonObject values = state.value(STATE_KEY_VALUES).toObject();

    // The widgets the tool has now, the first of a name, as Save() found them
    QList<QWidget *> widgets;
    CollectWidgets(root, &widgets);
    QHash<QString, QWidget *> widgetsByName;
    for( QWidget *widget: std::as_const(widgets) )
    {
        if( !widgetsByName.contains(widget->objectName()) )
            widgetsByName.insert(widget->objectName(), widget);
    }

    for( const RestoreOrder order: {RestoreOrder::Choice, RestoreOrder::EditableText, RestoreOrder::ReadOnlyText, RestoreOrder::Table} )
    {
        for( auto it = values.constBegin(); it != values.constEnd(); ++it )
        {
            QWidget *widget = widgetsByName.value(it.key(), nullptr);
            if( (widget == nullptr) || (OrderOf(widget) != order) )
                continue;

            // One value that does not fit says nothing about the others
            if( !RestoreValue(widget, it.value()) )
                qWarning().noquote().nospace() << "Value of " << root->objectName() << "/" << it.key() << " not restored";
        }
    }
    return true;
}

SerializedObject WidgetState::SaveObject(const QWidget *root, const QStringList &excluded)
{
    SerializedObject object;
    object.objName = (root != nullptr) ? root->objectName() : QString();
    object.serializedObj = WidgetState::Save(root, excluded);
    return object;
}

bool WidgetState::RestoreObject(QWidget *root, const SerializedObject &state)
{
    // Nothing saved: the tool as it was made is the state
    if( state.serializedObj.isNull() )
        return true;
    if( !state.serializedObj.canConvert<QJsonObject>() )
    {
        qWarning().noquote().nospace() << "State of " << ((root != nullptr) ? root->objectName() : QString()) << " is not an object";
        return false;
    }
    return WidgetState::Restore(root, state.serializedObj.toJsonObject());
}
