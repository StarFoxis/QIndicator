#include "QIndicatorPlugin.h"
#include "QIndicator.h"

#include <QtPlugin>

QIndicatorPlugin::QIndicatorPlugin(QObject *parent)
    : QObject(parent)
{}

void QIndicatorPlugin::initialize(QDesignerFormEditorInterface * /* core */)
{
    if (m_initialized)
        return;

    m_initialized = true;
}

bool QIndicatorPlugin::isInitialized() const
{
    return m_initialized;
}

QWidget *QIndicatorPlugin::createWidget(QWidget *parent)
{
    return new QIndicator(parent);
}

QString QIndicatorPlugin::name() const
{
    return QLatin1String("QIndicator");
}

QString QIndicatorPlugin::group() const
{
    return QLatin1String("My Widgets");
}

QIcon QIndicatorPlugin::icon() const
{
    return QIcon(":/indicator.png");
}

QString QIndicatorPlugin::toolTip() const
{
    return QLatin1String("");
}

QString QIndicatorPlugin::whatsThis() const
{
    return tr("");
}

bool QIndicatorPlugin::isContainer() const
{
    return false;
}

QString QIndicatorPlugin::domXml() const
{
    // XML-описание виджета для Designer (определяет свойства по умолчанию)
    return "<ui language=\"c++\">\n"
           " <widget class=\"QIndicator\" name=\"indicator\">\n"
           " </widget>\n"
           "</ui>\n";
}

QString QIndicatorPlugin::includeFile() const
{
    return QLatin1String("QIndicator.h");
}
