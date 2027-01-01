// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <QAbstractButton>
#include <QApplication>
#include <QPainter>
#include "qlcchannel.h"
#include "qlcfixturedef.h"

// The standalone fixture editor uses the original artwork on its native palette.
namespace FixtureIcons
{
inline bool enabled()
{
    return qApp->property("schoolDeskIcons").toBool();
}

inline QIcon icon(const QString &name)
{
    return QIcon(":/school/icons/" + name + ".svg");
}

inline void button(QAbstractButton *tool, const QString &name)
{
    if (enabled())
    {
        tool->setIcon(icon(name));
        tool->setIconSize(QSize(21, 21));
    }
}

inline QIcon profile(const QString &name)
{
    return icon("profile/" + name);
}

inline QIcon fixture(QLCFixtureDef::FixtureType type)
{
    using F = QLCFixtureDef;
    switch (type)
    {
        case F::ColorChanger: return profile("changer");
        case F::Dimmer: return profile("dimmer");
        case F::Effect: return profile("effect");
        case F::Fan: return profile("fan");
        case F::Flower: return profile("flower");
        case F::Hazer: return profile("hazer");
        case F::Laser: return profile("laser");
        case F::MovingHead: return profile("moving-head");
        case F::Scanner: return profile("scanner");
        case F::Smoke: return profile("smoke");
        case F::Strobe: return profile("strobe");
        case F::LEDBarBeams: return profile("beams");
        case F::LEDBarPixels: return profile("pixels");
        default: return profile("other");
    }
}

inline QIcon channel(const QLCChannel &ch)
{
    if (!enabled())
        return ch.getIcon();

    using C = QLCChannel;
    switch (ch.preset())
    {
        case C::IntensityMasterDimmer:
        case C::IntensityMasterDimmerFine: return profile("dimmer");
        case C::IntensityHue:
        case C::IntensityHueFine: return profile("wheel");
        case C::IntensitySaturation:
        case C::IntensitySaturationFine: return profile("saturation");
        case C::IntensityLightness:
        case C::IntensityLightnessFine: return profile("lightness");
        case C::IntensityValue:
        case C::IntensityValueFine: return profile("value");
        case C::PositionXAxis: return profile("axis-x");
        case C::PositionYAxis: return profile("axis-y");
        case C::SpeedPanFastSlow:
        case C::SpeedTiltFastSlow:
        case C::SpeedPanTiltFastSlow: return profile("slow");
        case C::ColorMacro: return profile("macro");
        case C::ColorRGBMixer: return profile("mixer");
        case C::ColorCTOMixer:
        case C::ColorCTCMixer:
        case C::ColorCTBMixer: return profile("temperature");
        case C::GoboIndex:
        case C::GoboIndexFine: return profile("index");
        case C::ShutterStrobeSlowFast:
        case C::ShutterStrobeFastSlow: return profile("strobe");
        case C::BeamFocusNearFar:
        case C::BeamFocusFarNear:
        case C::BeamFocusFine: return profile("focus");
        case C::BeamZoomSmallBig:
        case C::BeamZoomBigSmall:
        case C::BeamZoomFine: return profile("zoom");
        default: break;
    }
    switch (ch.group())
    {
        case C::Intensity:
        {
            if (ch.colour() == C::NoColour)
                return profile("intensity");
            // A light rim keeps deep blue and UV visible on the dark background.
            QPixmap swatch(72, 72);
            swatch.fill(Qt::transparent);
            QPainter p(&swatch);
            p.setRenderHint(QPainter::Antialiasing);
            p.setPen(QPen(QColor("#e4edf7"), 5));
            p.setBrush(QColor::fromRgb(ch.colour()));
            p.drawEllipse(QPoint(36, 36), 24, 24);
            p.end();
            return QIcon(swatch);
        }
        case C::Colour: return profile("wheel");
        case C::Gobo: return profile("gobo");
        case C::Speed: return profile("speed");
        case C::Pan: return profile("pan");
        case C::Tilt: return profile("tilt");
        case C::Shutter: return profile("iris");
        case C::Prism: return profile("prism");
        case C::Beam: return profile("beam");
        case C::Effect: return profile("effect");
        case C::Maintenance: return icon("settings");
        default: return profile("none");
    }
}
}
