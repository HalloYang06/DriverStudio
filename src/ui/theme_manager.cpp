#include "ui/theme_manager.h"

#include <QHash>

namespace {

struct AccentTokens {
    QString id;
    QString primary;
    QString warn;
    QString error;
};

QHash<QString, ThemeTokens> buildThemeMap()
{
    return {
        {"light", {"light", "浅色主题", "#2A6F97", "#E09F3E", "#D62828", "#F4F7FB", "#FFFFFF", "#102A43", "Microsoft YaHei", 8, 8}},
        {"dark", {"dark", "深色主题", "#4CC9F0", "#F4A261", "#E63946", "#1B263B", "#0D1B2A", "#E0E1DD", "Microsoft YaHei", 8, 8}},
        {"engineering", {"engineering", "高对比工程主题", "#00A896", "#FFB703", "#D00000", "#0B0F10", "#11181C", "#E8F1F2", "Consolas", 6, 6}},
    };
}

const QHash<QString, ThemeTokens> kThemes = buildThemeMap();
const QHash<QString, AccentTokens> kAccents = {
    {"green", {"green", "#00A896", "#FFB703", "#D00000"}},
    {"orange", {"orange", "#FF9F1C", "#FFBF69", "#D62828"}},
    {"blue", {"blue", "#00A6FB", "#7FDBFF", "#E63946"}},
    {"red", {"red", "#D7263D", "#FF9F1C", "#8D0801"}},
};

} // namespace

QStringList availableThemeIds()
{
    return kThemes.keys();
}

QStringList availableAccentIds()
{
    return {"green", "orange", "blue", "red"};
}

ThemeTokens themeTokens(const QString &themeId, const QString &accentId)
{
    ThemeTokens tokens = kThemes.value(themeId, kThemes.value("engineering"));
    const QString resolvedAccentId = accentId.isEmpty() ? QString("green") : accentId;
    const AccentTokens accent = kAccents.value(resolvedAccentId, kAccents.value("green"));
    tokens.colorPrimary = accent.primary;
    tokens.colorWarn = accent.warn;
    tokens.colorError = accent.error;
    return tokens;
}

bool isThemeSupported(const QString &themeId)
{
    return kThemes.contains(themeId);
}

QString buildAppStyleSheet(const ThemeTokens &tokens)
{
    return QString(R"(
        QWidget {
            background: %1;
            color: %2;
            font-family: '%3';
            font-size: 10pt;
        }
        QGroupBox {
            border: 1px solid %4;
            border-radius: %5px;
            margin-top: 10px;
            padding: %6px;
        }
        QGroupBox::title {
            subcontrol-origin: margin;
            left: 10px;
            padding: 0 4px;
        }
        QPushButton {
            background: %4;
            color: #FFFFFF;
            border: none;
            border-radius: %5px;
            padding: 6px 10px;
        }
        QPushButton:hover {
            background: %7;
        }
        QPushButton:disabled {
            background: #6C757D;
            color: #D0D7DE;
        }
        QLineEdit, QSpinBox, QComboBox {
            background: %8;
            border: 1px solid %4;
            border-radius: %5px;
            padding: 3px 6px;
        }
        QProgressBar {
            border: 1px solid %9;
            border-radius: %5px;
            text-align: center;
            background: %8;
        }
        QProgressBar::chunk {
            background: %10;
            border-radius: %5px;
        }
    )")
        .arg(tokens.bgSurface,
             tokens.textPrimary,
             tokens.fontFamily,
             tokens.colorPrimary,
             QString::number(tokens.radiusMd),
             QString::number(tokens.spacingBase),
             tokens.colorWarn,
             tokens.bgCanvas,
             tokens.colorWarn,
             tokens.colorPrimary);
}
