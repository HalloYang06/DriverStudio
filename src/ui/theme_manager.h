#pragma once

#include <QString>
#include <QStringList>

struct ThemeTokens {
    QString id;
    QString displayName;
    QString colorPrimary;
    QString colorWarn;
    QString colorError;
    QString bgSurface;
    QString bgCanvas;
    QString textPrimary;
    QString fontFamily;
    int radiusMd{8};
    int spacingBase{8};
};

QStringList availableThemeIds();
QStringList availableAccentIds();
ThemeTokens themeTokens(const QString &themeId, const QString &accentId = QString());
bool isThemeSupported(const QString &themeId);
QString buildAppStyleSheet(const ThemeTokens &tokens);
