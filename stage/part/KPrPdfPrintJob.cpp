/* This file is part of the KDE project
   SPDX-FileCopyrightText: 2010 Benjamin Port <port.benjamin@gmail.com>
   SPDX-FileCopyrightText: 2009 Thorsten Zachmann <zachmann@kde.org>

   SPDX-License-Identifier: LGPL-2.0-or-later
*/

#include "KPrPdfPrintJob.h"

#include "KoPAPageBase.h"
#include "KoPAPageProvider.h"
#include "KoPAUtil.h"
#include <KoPageLayout.h>
#include <KoZoomHandler.h>
#include <QPainter>
KPrPdfPrintJob::KPrPdfPrintJob(KoPADocument *document, QObject *parent)
    : KoPAPrintJob(document, parent)
{
}

KPrPdfPrintJob::~KPrPdfPrintJob() = default;

void KPrPdfPrintJob::startPrinting(RemovePolicy removePolicy)
{
    int fromPage = m_printer.fromPage() > 0 ? m_printer.fromPage() - 1 : 0;
    int toPage = m_printer.toPage() > 0 ? m_printer.toPage() - 1 : m_pages.size() - 1;

    Q_ASSERT(fromPage >= 0 && fromPage < m_pages.size());
    Q_ASSERT(toPage >= 0 && toPage < m_pages.size());

    KoZoomHandler zoomHandler;
    zoomHandler.setResolution(m_printer.resolution(), m_printer.resolution());
    m_printer.setFullPage(true);
    QPainter painter;

    for (int i = fromPage; i <= toPage; ++i) {
        KoPAPageBase *page = m_pages.at(i);
        const KoPageLayout &layout = page->pageLayout();
        const bool landscape = layout.width > layout.height;
        const QSizeF paperSize = landscape ? QSizeF(layout.height, layout.width) : QSizeF(layout.width, layout.height);
        m_printer.setPageSize(QPageSize(paperSize, QPageSize::Point, QString(), QPageSize::ExactMatch));
        m_printer.setPageOrientation(landscape ? QPageLayout::Landscape : QPageLayout::Portrait);
        const bool pageStarted = i == fromPage ? painter.begin(&m_printer) : m_printer.newPage();
        if (!pageStarted) {
            break;
        }
        const QSize size = m_printer.pageLayout().fullRectPixels(m_printer.resolution()).size();
        painter.save();
        KoPAUtil::setZoom(layout, size, zoomHandler);
        QRect pageRect(KoPAUtil::pageRect(layout, size, zoomHandler));
        painter.setClipRect(pageRect);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.translate(pageRect.topLeft());
        m_pageProvider->setPageData(i + 1, page);
        page->paintPage(painter, zoomHandler);
        painter.restore();
    }

    if (removePolicy == DeleteWhenDone) {
        deleteLater();
    }
}
