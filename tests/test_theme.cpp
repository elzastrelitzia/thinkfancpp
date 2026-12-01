#include <cassert>
#include <cstdint>

#include <QColor>
#include <QDBusVariant>
#include <QVariant>

#include "gui/Theme.h"

int main() {
    using thinkfan::ThemeMode;
    using thinkfan::parsePortalColorScheme;
    using thinkfan::themeModeFromPortalValue;
    using thinkfan::tokensFor;

    assert(themeModeFromPortalValue(1) == ThemeMode::Dark);
    assert(themeModeFromPortalValue(0) == ThemeMode::Light);
    assert(themeModeFromPortalValue(2) == ThemeMode::Light);
    assert(themeModeFromPortalValue(99) == ThemeMode::Light);

    const auto& dark = tokensFor(ThemeMode::Dark);
    const auto& light = tokensFor(ThemeMode::Light);
    assert(dark.windowColor != light.windowColor);
    assert(dark.textColor != light.textColor);
    assert(dark.windowColor.name(QColor::HexRgb) == QStringLiteral("#1e1f22"));
    assert(light.windowColor.name(QColor::HexRgb) == QStringLiteral("#f5f5f5"));
    assert(dark.textColor.name(QColor::HexRgb) == QStringLiteral("#e6e6e6"));
    assert(light.textColor.name(QColor::HexRgb) == QStringLiteral("#1f1f1f"));

    const QVariant nested = QVariant::fromValue(
        QDBusVariant(QVariant::fromValue(QDBusVariant(QVariant::fromValue(uint32_t{1})))));
    const auto nestedValue = parsePortalColorScheme(nested);
    assert(nestedValue.has_value() && *nestedValue == 1);

    const auto plainValue = parsePortalColorScheme(QVariant::fromValue(uint32_t{2}));
    assert(plainValue.has_value() && *plainValue == 2);

    const auto invalidValue = parsePortalColorScheme(QVariant(QStringLiteral("nope")));
    assert(!invalidValue.has_value());

    return 0;
}
