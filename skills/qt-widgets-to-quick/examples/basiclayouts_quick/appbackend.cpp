// Copyright (C) 2026 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR BSD-3-Clause

#include "appbackend.h"
#include <QDebug>
#include <QGuiApplication>

AppBackend::AppBackend(QObject *parent)
    : QObject(parent)
{
}

void AppBackend::exitApplication()
{
    // Note: Handle here clean exit before quitting.
    qDebug() << "Quitting";
    qGuiApp->quit();
}
