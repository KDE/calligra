/* This file is part of the KDE project

   SPDX-FileCopyrightText: 2011 Thorsten Zachmann <zachmann@kde.org>
   SPDX-FileCopyrightText: 2012 Mohammed Nafees <nafees.technocool@gmail.com>

   SPDX-License-Identifier: LGPL-2.0-or-later
*/

#include "CompareView.h"

#include <QDebug>
#include <QKeyEvent>
#include <QLabel>
#include <QStackedWidget>
#include <QTabBar>

CompareView::CompareView(QWidget *parent)
    : QWidget(parent)
{
    setMinimumSize(800, 600);
    init();
}

CompareView::CompareView(const QImage &image1, const QImage &image2, const QString &name1, const QString &name2, QWidget *parent)
    : QWidget(parent)
    , m_image1(image1)
    , m_image2(image2)
{
    init();
    update(image1, image2, name1, name2, QImage());
}

CompareView::~CompareView() = default;

void CompareView::init()
{
    m_layout = new QGridLayout(this);
    m_layout->setContentsMargins(0, 0, 0, 0);
    m_tabBar = new QTabBar();
    m_tabBar->addTab("Image 1");
    m_tabBar->addTab("Image 2");
    m_layout->addWidget(m_tabBar, 0, 0, 1, 2);
    connect(m_tabBar, &QTabBar::currentChanged, this, &CompareView::currentChanged);
    m_image1Label = new QLabel();
    m_image2Label = new QLabel();
    m_stack = new QStackedWidget();
    m_stack->addWidget(m_image1Label);
    m_stack->addWidget(m_image2Label);
    m_layout->addWidget(m_stack, 1, 0);

    m_diffLabel = new QLabel(this);
    m_layout->addWidget(m_diffLabel, 1, 1, Qt::AlignCenter);

    setLayout(m_layout);
}

void CompareView::update(const QImage &image1, const QImage &image2, const QString &name1, const QString &name2, const QImage &forcedDeltaView)
{
    m_image1 = image1;
    m_image2 = image2;

    if (forcedDeltaView.isNull()) {
        m_diff = difference(image1, image2);
    } else {
        m_diff = forcedDeltaView;
    }
    m_tabBar->setTabText(0, name1);
    m_tabBar->setTabText(1, name2);
    setLabelText();
    m_diffLabel->setAlignment(Qt::AlignCenter);
}

void CompareView::setLabelText()
{
    QSize stackSize(m_stack->size());
    // the maximum size of the images can be the width of the widget - 4 / 2 and the height of the stack
    int minLength = qMin((size().width() - 4) / 2, stackSize.height());
    QSize newSize(minLength, minLength);
    m_layout->setColumnMinimumWidth(0, minLength);
    m_layout->setColumnMinimumWidth(1, minLength);
    m_image1Label->setPixmap(QPixmap::fromImage(m_image1.scaled(newSize, Qt::KeepAspectRatio, Qt::SmoothTransformation)));
    m_image2Label->setPixmap(QPixmap::fromImage(m_image2.scaled(newSize, Qt::KeepAspectRatio, Qt::SmoothTransformation)));
    m_diffLabel->setPixmap(QPixmap::fromImage(m_diff.scaled(newSize, Qt::KeepAspectRatio, Qt::SmoothTransformation)));
}

int lighten(int value)
{
    return 255 - (255 - value) / 2;
}

QImage CompareView::difference(const QImage &image1, const QImage &image2)
{
    QSize size(image1.size());
    if (size != image2.size()) {
        return QImage();
    }

    quint32 width = size.width();
    quint32 height = size.height();
    QImage result(width, height, QImage::Format_ARGB32);
    for (quint32 y = 0; y < height; ++y) {
        QRgb *scanLineRes = static_cast<QRgb *>(static_cast<void *>(result.scanLine(y)));
        const QRgb *scanLineIn1 = static_cast<const QRgb *>(static_cast<const void *>(image1.scanLine(y)));
        const QRgb *scanLineIn2 = static_cast<const QRgb *>(static_cast<const void *>(image2.scanLine(y)));
        for (quint32 x = 0; x < width; ++x) {
            if (scanLineIn1[x] == scanLineIn2[x]) {
                scanLineRes[x] = qRgb(lighten(qRed(scanLineIn1[x])), lighten(qGreen(scanLineIn1[x])), lighten(qBlue(scanLineIn1[x])));
            } else {
                scanLineRes[x] = qRgb(255, 0, 0);
            }
        }
    }
    return result;
}

void CompareView::keyPressEvent(QKeyEvent *event)
{
    switch (event->key()) {
    case Qt::Key_Space:
        m_tabBar->setCurrentIndex((m_tabBar->currentIndex() + 1) % 2);
        m_stack->setCurrentIndex(m_tabBar->currentIndex());
        break;
    default:
        event->setAccepted(false);
        break;
    }
}

void CompareView::resizeEvent(QResizeEvent *event)
{
    setLabelText();
    QWidget::resizeEvent(event);
}

void CompareView::currentChanged(int currentIndex)
{
    m_tabBar->setCurrentIndex(currentIndex);
    m_stack->setCurrentIndex(currentIndex);
}
