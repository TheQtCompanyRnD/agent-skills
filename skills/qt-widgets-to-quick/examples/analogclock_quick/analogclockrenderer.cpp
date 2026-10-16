// Copyright (C) 2026 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR BSD-3-Clause

#include "analogclockrenderer.h"
#include <QPalette>
#include <QGuiApplication>
#include <QtMath>

void AnalogClockRenderer::synchronizeData(QCanvasPainterItem *item)
{
    // Runs on the render thread while the GUI thread is blocked: the only safe
    // place to read GUI-side state. Copy everything paint() needs.
    Q_UNUSED(item);
    const QPalette palette = qGuiApp->palette();
    m_handColor = palette.color(QPalette::Text);
    m_secondsColor = palette.color(QPalette::Accent);
    m_time = QTime::currentTime();
}

// Equivalent of QPainter::drawConvexPolygon() without a pen.
void AnalogClockRenderer::fillPolygon(QCanvasPainter *p, const QPointF *points, int count)
{
    p->beginPath();
    p->moveTo(points[0]);
    for (int i = 1; i < count; ++i)
        p->lineTo(points[i]);
    p->closePath();
    p->fill();
}

void AnalogClockRenderer::paint(QCanvasPainter *p)
{
    static const QPointF hourHand[4] = {
        {5, 14}, {-5, 14}, {-4, -71}, {4, -71}
    };
    static const QPointF minuteHand[4] = {
        {4, 14}, {-4, 14}, {-3, -89}, {3, -89}
    };
    static const QPointF secondsHand[4] = {
        {1, 14}, {-1, 14}, {-1, -89}, {1, -89}
    };

    const qreal side = qMin(width(), height());

    // Antialiasing is on by default; no render hint needed.
    p->translate(width() / 2, height() / 2);
    p->scale(side / 200.0);

    // QCanvasPainter::rotate() takes radians (QPainter::rotate() takes degrees).
    auto rotateDeg = [p](qreal degrees) { p->rotate(qDegreesToRadians(degrees)); };

    p->setFillStyle(m_handColor);

    // Paint hour hand
    p->save();
    rotateDeg(30.0 * (m_time.hour() + m_time.minute() / 60.0));
    fillPolygon(p, hourHand, 4);
    p->restore();

    // Paint hour tickers
    for (int i = 0; i < 12; ++i) {
        p->fillRect(73, -3, 16, 6);
        rotateDeg(30.0);
    }

    // Paint minute hand
    p->save();
    rotateDeg(6.0 * m_time.minute());
    fillPolygon(p, minuteHand, 4);
    p->restore();

    // Paint second hand
    p->setFillStyle(m_secondsColor);
    p->save();
    rotateDeg(6.0 * m_time.second());
    fillPolygon(p, secondsHand, 4);
    p->beginPath();
    p->circle(0, 0, 3);
    p->circle(0, -63, 5);
    p->fill();
    p->restore();

    // Paint minute tickers
    p->setStrokeStyle(m_handColor);
    p->beginPath();
    for (int j = 0; j < 60; ++j) {
        p->moveTo(92, 0);
        p->lineTo(96, 0);
        rotateDeg(6.0);
    }
    p->stroke();
}
