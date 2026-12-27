/**
 * File name: NfApplication.cpp
 * Project: Neofluxon (a photography workflow software)
 *
 * Copyright (C) 2026 Iurie Nistor
 *
 * This file is part of Neofluxon.
 *
 * Neofluxon is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA 02111-1307 USA
 */

#include "NfApplication.h"
#include "core/Neofluxon.h"

#include <QProcessEnvironment>
#include <QDebug>
#include <QFile>
#include <QDir>
#include <QDirIterator>
#include <QIcon>
#include <QStringList>

using namespace NfCore;

namespace NfDesktop {

        NfApplication::NfApplication(NeofluxonCore* coreApp,
                                       int &argc,
                                       char **argv,
                                       int falgs)
        : QApplication(argc, argv, falgs)
{
        setApplicationName(QStringLiteral(NEOFLUXON_NAME));
        setApplicationDisplayName(QStringLiteral(NEOFLUXON_APP_NAME));
        setApplicationVersion(QStringLiteral(NEOFLUXON_VERSION_STRING));
        setDesktopFileName(QStringLiteral(NEOFLUXON_NAME));
        setWindowIcon(QIcon::fromTheme(
                QStringLiteral(NEOFLUXON_NAME),
                QIcon(QStringLiteral(":/icons/neofluxon.png"))));

#ifdef NF_DEBUG
        qDebug() << "called";
#endif // NF_DEBUG
        loadStyleSheets();
}

void NfApplication::loadStyleSheets()
{
        const QStringList styleFiles{
                ":/styles/cool-teal/base.qcss",
                ":/styles/cool-teal/main-window.qcss",
                ":/styles/cool-teal/settings.qcss",
                ":/styles/cool-teal/browser.qcss",
                ":/styles/cool-teal/library.qcss",
                ":/styles/cool-teal/metadata.qcss",
                ":/styles/cool-teal/source-browser.qcss",
                ":/styles/cool-teal/projects.qcss",
        };

        QString style;
        for (const auto& fileName : styleFiles) {
                QFile styleFile(fileName);
                if (!styleFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
                        qWarning() << "Could not load stylesheet:" << styleFile.fileName()
                                   << "Error:" << styleFile.errorString();
                        return;
                }
                style += QString::fromUtf8(styleFile.readAll());
                style += QLatin1Char('\n');
        }

        setStyleSheet(style);
}

NfApplication::~NfApplication()
{
#ifdef NF_DEBUG
        qDebug() << "called";
#endif // NF_DEBUG
}

NfApplication* NfApplication::getAppInstance()
{
        return static_cast<NfApplication*>(QApplication::instance());
}

QString NfApplication::applicationName()
{
        return "Neofluxon";
}

} // namespace NfDesktop
