// Copyright (C) 2026 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR BSD-3-Clause

#include "analogclock.h"
#include "analogclockrenderer.h"

AnalogClock::AnalogClock(QQuickItem *parent)
    : QCanvasPainterItem(parent)
{
    // update() schedules a new frame; the renderer then synchronizes and paints.
    connect(&m_timer, &QTimer::timeout, this, &QQuickItem::update);
    m_timer.start(1000);
}

QCanvasPainterItemRenderer *AnalogClock::createItemRenderer() const
{
    return new AnalogClockRenderer;
}
