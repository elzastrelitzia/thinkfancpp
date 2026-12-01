#pragma once

#include <QColor>
#include <QPalette>
#include <QString>
#include <Qt>
#include <QVariant>
#include <cstdint>
#include <optional>

namespace thinkfan {

enum class ThemeMode {
    Light,
    Dark,
};

struct ThemeTokens {
    QColor windowColor;
    QColor textColor;
    QPalette palette;
};

ThemeMode themeModeFromPortalValue(uint32_t value);
ThemeMode themeModeFromColorScheme(Qt::ColorScheme scheme);
std::optional<uint32_t> parsePortalColorScheme(const QVariant& value);
const ThemeTokens& tokensFor(ThemeMode mode);

} // namespace thinkfan
