// Copyright (C) 2026 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR BSD-3-Clause

#ifndef APPBACKEND_H
#define APPBACKEND_H

#include <QObject>
#include <QQmlEngine>

// Application logic that is not UI. Pure UI reactions (clearing an editor,
// toggling visibility) stay in QML; only real logic moves to C++.
class AppBackend : public QObject
{
    Q_OBJECT
    QML_ELEMENT

public:
    explicit AppBackend(QObject *parent = nullptr);

    Q_INVOKABLE void exitApplication();
};

#endif // APPBACKEND_H
