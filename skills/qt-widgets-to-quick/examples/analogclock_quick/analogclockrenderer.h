// Copyright (C) 2026 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR BSD-3-Clause

#ifndef ANALOGCLOCKRENDERER_H
#define ANALOGCLOCKRENDERER_H

#include <QCanvasPainterItemRenderer>
#include <QColor>
#include <QTime>

// Render-thread side: paint() is the former QWidget::paintEvent().
class AnalogClockRenderer : public QCanvasPainterItemRenderer
{
public:
    void synchronizeData(QCanvasPainterItem *item) override;
    void paint(QCanvasPainter *p) override;

private:
    void fillPolygon(QCanvasPainter *p, const QPointF *points, int count);

    // Copies of GUI-thread state, filled in synchronizeData().
    QColor m_handColor;
    QColor m_secondsColor;
    QTime m_time;
};

#endif
