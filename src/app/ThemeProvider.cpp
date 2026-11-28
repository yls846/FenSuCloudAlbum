#include "ThemeProvider.h"

ThemeProvider::ThemeProvider(QObject *parent)
    : QObject(parent)
{
}

void ThemeProvider::setDark(bool d)
{
    if (m_dark == d)
        return;
    m_dark = d;
    emit darkChanged();
}
