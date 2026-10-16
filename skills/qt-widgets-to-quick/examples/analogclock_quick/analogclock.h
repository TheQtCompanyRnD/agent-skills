// Copyright (C) 2026 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR BSD-3-Clause

#ifndef ANALOGCLOCK_H
#define ANALOGCLOCK_H

#include <QCanvasPainterItem>
#include <QQmlEngine>
#include <QTimer>

// GUI-thread side: owns state and the repaint trigger. No painting here.
class AnalogClock : public QCanvasPainterItem
{
    Q_OBJECT
    QML_ELEMENT

public:
    explicit AnalogClock(QQuickItem *parent = nullptr);

protected:
    QCanvasPainterItemRenderer *createItemRenderer() const override;

private:
    QTimer m_timer;
};

#endif
