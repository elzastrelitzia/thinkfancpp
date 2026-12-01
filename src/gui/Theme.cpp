#include "gui/Theme.h"

#include <QColor>
#include <QDBusVariant>

namespace thinkfan {

namespace {

QPalette makeDarkPalette() {
    QPalette palette;
    palette.setColor(QPalette::Window, QColor("#1e1f22"));
    palette.setColor(QPalette::WindowText, QColor("#e6e6e6"));
    palette.setColor(QPalette::Base, QColor("#2b2d31"));
    palette.setColor(QPalette::AlternateBase, QColor("#232529"));
    palette.setColor(QPalette::ToolTipBase, QColor("#2b2d31"));
    palette.setColor(QPalette::ToolTipText, QColor("#e6e6e6"));
    palette.setColor(QPalette::Text, QColor("#e6e6e6"));
    palette.setColor(QPalette::Button, QColor("#2b2d31"));
    palette.setColor(QPalette::ButtonText, QColor("#e6e6e6"));
    palette.setColor(QPalette::BrightText, QColor("#e6e6e6"));
    palette.setColor(QPalette::Highlight, QColor("#3d3d3d"));
    palette.setColor(QPalette::HighlightedText, QColor("#e6e6e6"));
    palette.setColor(QPalette::PlaceholderText, QColor("#9a9a9a"));
    return palette;
}

QPalette makeLightPalette() {
    QPalette palette;
    palette.setColor(QPalette::Window, QColor("#f5f5f5"));
    palette.setColor(QPalette::WindowText, QColor("#1f1f1f"));
    palette.setColor(QPalette::Base, QColor("#ffffff"));
    palette.setColor(QPalette::AlternateBase, QColor("#ededed"));
    palette.setColor(QPalette::ToolTipBase, QColor("#ffffff"));
    palette.setColor(QPalette::ToolTipText, QColor("#1f1f1f"));
    palette.setColor(QPalette::Text, QColor("#1f1f1f"));
    palette.setColor(QPalette::Button, QColor("#f0f0f0"));
    palette.setColor(QPalette::ButtonText, QColor("#1f1f1f"));
    palette.setColor(QPalette::BrightText, QColor("#1f1f1f"));
    palette.setColor(QPalette::Highlight, QColor("#3d3d3d"));
    palette.setColor(QPalette::HighlightedText, QColor("#ffffff"));
    palette.setColor(QPalette::PlaceholderText, QColor("#6b6b6b"));
    return palette;
}

const ThemeTokens& darkTokens() {
    static const ThemeTokens tokens{
        QColor("#1e1f22"),
        QColor("#e6e6e6"),
        makeDarkPalette(),
    };
    return tokens;
}

const ThemeTokens& lightTokens() {
    static const ThemeTokens tokens{
        QColor("#f5f5f5"),
        QColor("#1f1f1f"),
        makeLightPalette(),
    };
    return tokens;
}

} // namespace

ThemeMode themeModeFromPortalValue(uint32_t value) {
    return value == 1 ? ThemeMode::Dark : ThemeMode::Light;
}

ThemeMode themeModeFromColorScheme(Qt::ColorScheme scheme) {
    return scheme == Qt::ColorScheme::Dark ? ThemeMode::Dark : ThemeMode::Light;
}

std::optional<uint32_t> parsePortalColorScheme(const QVariant& value) {
    QVariant current = value;
    for (int depth = 0; depth < 8 && current.isValid(); ++depth) {
        if (current.userType() == qMetaTypeId<QDBusVariant>()) {
            current = current.value<QDBusVariant>().variant();
            continue;
        }
        if (current.metaType() == QMetaType::fromType<QVariant>()) {
            current = current.value<QVariant>();
            continue;
        }

        bool ok = false;
        const uint valueAsUInt = current.toUInt(&ok);
        if (ok) {
            return static_cast<uint32_t>(valueAsUInt);
        }
        return std::nullopt;
    }
    return std::nullopt;
}

const ThemeTokens& tokensFor(ThemeMode mode) {
    return mode == ThemeMode::Dark ? darkTokens() : lightTokens();
}

} // namespace thinkfan
