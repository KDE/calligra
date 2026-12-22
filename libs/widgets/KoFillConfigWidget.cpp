/* This file is part of the KDE project
 * Made by Tomislav Lukman (tomislav.lukman@ck.tel.hr)
 * SPDX-FileCopyrightText: 2012 Jean-Nicolas Artaud <jeannicolasartaud@gmail.com>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#include "KoFillConfigWidget.h"

#include <QAction>
#include <QBitmap>
#include <QButtonGroup>
#include <QHBoxLayout>
#include <QLabel>
#include <QSharedPointer>
#include <QSignalBlocker>
#include <QSizePolicy>
#include <QToolButton>

#include <KLocalizedString>

#include "KoColorPopupButton.h"
#include "KoResourceSelector.h"
#include "KoResourceServerProvider.h"
#include "KoZoomHandler.h"
#include <KoCanvasBase.h>
#include <KoCanvasController.h>
#include <KoCanvasResourceManager.h>
#include <KoColorBackground.h>
#include <KoColorPopupAction.h>
#include <KoDocumentResourceManager.h>
#include <KoGradientBackground.h>
#include <KoGroupButton.h>
#include <KoIcon.h>
#include <KoImageCollection.h>
#include <KoOdfGradientBackground.h>
#include <KoPatternBackground.h>
#include <KoResourcePopupAction.h>
#include <KoSelection.h>
#include <KoShape.h>
#include <KoShapeBackground.h>
#include <KoShapeBackgroundCommand.h>
#include <KoShapeController.h>
#include <KoShapeManager.h>
#include <KoToolManager.h>
#include <QColor>

static const char *const buttonnone[] = {"16 16 3 1",        "# c #000000",      "e c #ff0000",      "- c #ffffff",      "################",
                                         "#--------------#", "#--------------#", "#--------------#", "#--------------#", "#--------------#",
                                         "#--------------#", "#--------------#", "#--------------#", "#--------------#", "#--------------#",
                                         "#--------------#", "#--------------#", "#--------------#", "#--------------#", "################"};

static const char *const buttonsolid[] = {"16 16 2 1",
                                          "# c #000000",
                                          ". c #969696",
                                          "################",
                                          "#..............#",
                                          "#..............#",
                                          "#..............#",
                                          "#..............#",
                                          "#..............#",
                                          "#..............#",
                                          "#..............#",
                                          "#..............#",
                                          "#..............#",
                                          "#..............#",
                                          "#..............#",
                                          "#..............#",
                                          "#..............#",
                                          "#..............#",
                                          "################"};

// FIXME: Smoother gradient button.

static const char *const buttongradient[] = {
    "16 16 15 1",       "# c #000000",      "n c #101010",      "m c #202020",      "l c #303030",      "k c #404040",      "j c #505050",
    "i c #606060",      "h c #707070",      "g c #808080",      "f c #909090",      "e c #a0a0a0",      "d c #b0b0b0",      "c c #c0c0c0",
    "b c #d0d0d0",      "a c #e0e0e0",      "################", "#abcdefghijklmn#", "#abcdefghijklmn#", "#abcdefghijklmn#", "#abcdefghijklmn#",
    "#abcdefghijklmn#", "#abcdefghijklmn#", "#abcdefghijklmn#", "#abcdefghijklmn#", "#abcdefghijklmn#", "#abcdefghijklmn#", "#abcdefghijklmn#",
    "#abcdefghijklmn#", "#abcdefghijklmn#", "#abcdefghijklmn#", "################"};

static const char *const buttonpattern[] = {
    "16 16 4 1",        ". c #0a0a0a",      "# c #333333",      "a c #a0a0a0",      "b c #ffffffff",    "################", "#aaaaabbbbaaaaa#",
    "#aaaaabbbbaaaaa#", "#aaaaabbbbaaaaa#", "#aaaaabbbbaaaaa#", "#aaaaabbbbaaaaa#", "#bbbbbaaaabbbbb#", "#bbbbbaaaabbbbb#", "#bbbbbaaaabbbbb#",
    "#bbbbbaaaabbbbb#", "#aaaaabbbbaaaaa#", "#aaaaabbbbaaaaa#", "#aaaaabbbbaaaaa#", "#aaaaabbbbaaaaa#", "#aaaaabbbbaaaaa#", "################"};

class Q_DECL_HIDDEN KoFillConfigWidget::Private
{
public:
    explicit Private(Target target)
        : target(target)
    {
    }
    /// Apply the gradient stops using the shape background
    QSharedPointer<KoShapeBackground> applyFillGradientStops(const QSharedPointer<KoShapeBackground> &background, const QGradientStops &stops)
    {
        if (stops.isEmpty()) {
            return QSharedPointer<KoShapeBackground>();
        }

        KoGradientBackground *newGradient = nullptr;
        QSharedPointer<KoGradientBackground> oldGradient = qSharedPointerDynamicCast<KoGradientBackground>(background);
        if (oldGradient) {
            // just copy the gradient and set the new stops
            QGradient *g = KoFlake::cloneGradient(oldGradient->gradient());
            g->setStops(stops);
            newGradient = new KoGradientBackground(g);
            newGradient->setTransform(oldGradient->transform());
        } else {
            // No gradient yet, so create a new one.
            QLinearGradient *g = new QLinearGradient(QPointF(0, 0), QPointF(1, 1));
            g->setCoordinateMode(QGradient::ObjectBoundingMode);
            g->setStops(stops);
            newGradient = new KoGradientBackground(g);
        }
        return QSharedPointer<KoGradientBackground>(newGradient);
    }

    KoColorPopupButton *colorButton;
    QAction *noFillAction;
    KoColorPopupAction *colorAction;
    KoResourcePopupAction *gradientAction;
    KoResourcePopupAction *patternAction;
    QButtonGroup *group;

    QWidget *spacer;
    const Target target;
    KoCanvasBase *canvas = nullptr;
    QSharedPointer<KoShapeBackground> background;
};

KoFillConfigWidget::KoFillConfigWidget(QWidget *parent)
    : KoFillConfigWidget(parent, Target::ShapeSelection)
{
}

KoFillConfigWidget::KoFillConfigWidget(QWidget *parent, Target target)
    : QWidget(parent)
    , d(new Private(target))
{
    setObjectName("Fill widget");
    QHBoxLayout *layout = new QHBoxLayout(this);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    layout->setContentsMargins({});
    layout->setSpacing(0);

    d->group = new QButtonGroup(this);
    d->group->setExclusive(true);

    // The button for no fill
    KoGroupButton *button = new KoGroupButton(KoGroupButton::GroupLeft, this);
    QPixmap noFillButtonIcon((const char **)buttonnone);
    noFillButtonIcon.setMask(QBitmap::fromPixmap(noFillButtonIcon));
    button->setIcon(noFillButtonIcon);
    button->setToolTip(i18nc("No stroke or fill", "None"));
    button->setCheckable(true);
    d->group->addButton(button, None);
    layout->addWidget(button);

    // The button for solid fill
    button = new KoGroupButton(KoGroupButton::GroupCenter, this);
    button->setIcon(QPixmap((const char **)buttonsolid));
    button->setToolTip(i18nc("Solid color stroke or fill", "Solid"));
    button->setCheckable(true);
    d->group->addButton(button, Solid);
    layout->addWidget(button);

    // The button for gradient fill
    button = new KoGroupButton(KoGroupButton::GroupCenter, this);
    button->setIcon(QPixmap((const char **)buttongradient));
    button->setToolTip(i18n("Gradient"));
    button->setCheckable(true);
    d->group->addButton(button, Gradient);
    layout->addWidget(button);

    // The button for pattern fill
    button = new KoGroupButton(KoGroupButton::GroupRight, this);
    button->setIcon(QPixmap((const char **)buttonpattern));
    button->setToolTip(target == Target::Background ? i18nc("@info:tooltip Page fill using a tiled image", "Image") : i18n("Pattern"));
    button->setCheckable(true);
    d->group->addButton(button, Pattern);
    layout->addWidget(button);

    connect(d->group, &QButtonGroup::idClicked, this, &KoFillConfigWidget::styleButtonPressed);

    d->colorButton = new KoColorPopupButton(this);
    d->colorButton->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    layout->addWidget(d->colorButton);

    d->noFillAction = new QAction(nullptr);

    d->colorAction = new KoColorPopupAction(d->colorButton);
    d->colorAction->setToolTip(i18n("Change the filling color"));
    d->colorAction->setCurrentColor(Qt::white);
    d->colorButton->setDefaultAction(d->colorAction);
    d->colorButton->setPopupMode(QToolButton::InstantPopup);
    connect(d->colorAction, &KoColorPopupAction::colorChanged, this, &KoFillConfigWidget::colorChanged);
    connect(d->colorButton, &KoColorPopupButton::iconSizeChanged, d->colorAction, &KoColorPopupAction::updateIcon);

    // Gradient selector
    KoResourceServerProvider *serverProvider = KoResourceServerProvider::instance();
    d->gradientAction = new KoResourcePopupAction(serverProvider->gradientServer(), d->colorButton);
    d->gradientAction->setToolTip(i18n("Change the filling gradient"));
    connect(d->gradientAction, &KoResourcePopupAction::resourceSelected, this, &KoFillConfigWidget::gradientChanged);
    connect(d->colorButton, &KoColorPopupButton::iconSizeChanged, d->gradientAction, &KoResourcePopupAction::updateIcon);

    // Pattern selector
    d->patternAction = new KoResourcePopupAction(serverProvider->patternServer(), d->colorButton);
    d->patternAction->setToolTip(i18n("Change the filling pattern"));
    connect(d->patternAction, &KoResourcePopupAction::resourceSelected, this, &KoFillConfigWidget::patternChanged);
    connect(d->colorButton, &KoColorPopupButton::iconSizeChanged, d->patternAction, &KoResourcePopupAction::updateIcon);

    // Spacer
    d->spacer = new QWidget();
    d->spacer->setObjectName("SpecialSpacer");
    layout->addWidget(d->spacer);

    if (target == Target::ShapeSelection) {
        if (auto *controller = KoToolManager::instance()->activeCanvasController())
            setCanvas(controller->canvas());
    } else {
        setBackground({});
    }
}

KoFillConfigWidget::~KoFillConfigWidget()
{
    delete d->noFillAction;
    delete d;
}

void KoFillConfigWidget::setCanvas(KoCanvasBase *canvas)
{
    KoCanvasController *canvasController = KoToolManager::instance()->activeCanvasController();
    KoSelection *selection = canvasController->canvas()->shapeManager()->selection();

    connect(selection, &KoSelection::selectionChanged, this, &KoFillConfigWidget::shapeChanged);

    d->canvas = canvas;
}

KoCanvasBase *KoFillConfigWidget::canvas()
{
    return d->canvas;
}

QList<KoShape *> KoFillConfigWidget::currentShapes()
{
    KoCanvasController *canvasController = KoToolManager::instance()->activeCanvasController();
    KoSelection *selection = canvasController->canvas()->shapeManager()->selection();
    return selection->selectedShapes();
}

KoShape *KoFillConfigWidget::currentShape()
{
    KoCanvasController *canvasController = KoToolManager::instance()->activeCanvasController();
    KoSelection *selection = canvasController->canvas()->shapeManager()->selection();
    return selection->firstSelectedShape();
}

void KoFillConfigWidget::styleButtonPressed(int buttonId)
{
    d->colorButton->setEnabled(true);
    switch (buttonId) {
    case KoFillConfigWidget::None:
        // Direct manipulation
        d->colorButton->setDefaultAction(d->noFillAction);
        d->colorButton->setDisabled(true);
        noColorSelected();
        break;
    case KoFillConfigWidget::Solid:
        d->colorButton->setDefaultAction(d->colorAction);
        colorChanged();
        break;
    case KoFillConfigWidget::Gradient:
        // Only select mode in the widget, don't set actual gradient :/
        d->colorButton->setDefaultAction(d->gradientAction);
        gradientChanged(d->gradientAction->currentBackground());
        break;
    case KoFillConfigWidget::Pattern:
        // Only select mode in the widget, don't set actual pattern :/
        d->colorButton->setDefaultAction(d->patternAction);
        patternChanged(d->patternAction->currentBackground());
        break;
    }
    d->colorButton->setPopupMode(QToolButton::InstantPopup);
}

void KoFillConfigWidget::noColorSelected()
{
    if (d->target == Target::Background) {
        Q_EMIT backgroundChanged({});
        return;
    }
    QList<KoShape *> selectedShapes = currentShapes();
    if (selectedShapes.isEmpty()) {
        return;
    }
    KoCanvasController *canvasController = KoToolManager::instance()->activeCanvasController();
    canvasController->canvas()->addCommand(new KoShapeBackgroundCommand(selectedShapes, QSharedPointer<KoShapeBackground>(nullptr)));
}

void KoFillConfigWidget::colorChanged()
{
    if (d->target == Target::Background) {
        Q_EMIT backgroundChanged(QSharedPointer<KoColorBackground>::create(d->colorAction->currentColor()));
        return;
    }
    QList<KoShape *> selectedShapes = currentShapes();
    if (selectedShapes.isEmpty()) {
        return;
    }

    QSharedPointer<KoShapeBackground> fill(new KoColorBackground(d->colorAction->currentColor()));
    KUndo2Command *firstCommand = nullptr;
    for (KoShape *shape : std::as_const(selectedShapes)) {
        if (!firstCommand) {
            firstCommand = new KoShapeBackgroundCommand(shape, fill);
        } else {
            new KoShapeBackgroundCommand(shape, fill, firstCommand);
        }
    }

    KoCanvasController *canvasController = KoToolManager::instance()->activeCanvasController();
    canvasController->canvas()->addCommand(firstCommand);
}

void KoFillConfigWidget::gradientChanged(QSharedPointer<KoShapeBackground> background)
{
    QSharedPointer<KoGradientBackground> gradientBackground = qSharedPointerDynamicCast<KoGradientBackground>(background);
    if (!gradientBackground) {
        return;
    }

    QGradientStops newStops = gradientBackground->gradient()->stops();
    if (d->target == Target::Background) {
        if (background != d->background)
            Q_EMIT backgroundChanged(d->applyFillGradientStops(d->background, newStops));
        return;
    }

    KUndo2Command *firstCommand = nullptr;
    const auto selectedShapes = currentShapes();
    for (KoShape *shape : std::as_const(selectedShapes)) {
        QSharedPointer<KoShapeBackground> fill = d->applyFillGradientStops(shape->background(), newStops);
        if (!fill) {
            continue;
        }
        if (!firstCommand) {
            firstCommand = new KoShapeBackgroundCommand(shape, fill);
        } else {
            new KoShapeBackgroundCommand(shape, fill, firstCommand);
        }
    }
    if (firstCommand) {
        KoCanvasController *canvasController = KoToolManager::instance()->activeCanvasController();
        canvasController->canvas()->addCommand(firstCommand);
    }
}

void KoFillConfigWidget::patternChanged(QSharedPointer<KoShapeBackground> background)
{
    QSharedPointer<KoPatternBackground> patternBackground = qSharedPointerDynamicCast<KoPatternBackground>(background);
    if (!patternBackground) {
        return;
    }
    if (d->target == Target::Background) {
        Q_EMIT backgroundChanged(background);
        return;
    }

    QList<KoShape *> selectedShapes = currentShapes();
    if (selectedShapes.isEmpty()) {
        return;
    }

    KoCanvasController *canvasController = KoToolManager::instance()->activeCanvasController();
    KoImageCollection *imageCollection = canvasController->canvas()->shapeController()->resourceManager()->imageCollection();
    if (imageCollection) {
        QSharedPointer<KoPatternBackground> fill(new KoPatternBackground(imageCollection));
        fill->setPattern(patternBackground->pattern());
        canvasController->canvas()->addCommand(new KoShapeBackgroundCommand(selectedShapes, fill));
    }
}

void KoFillConfigWidget::shapeChanged()
{
    KoShape *shape = currentShape();
    if (!shape) {
        d->group->button(KoFillConfigWidget::None)->setChecked(false);
        d->group->button(KoFillConfigWidget::Solid)->setChecked(false);
        d->group->button(KoFillConfigWidget::Gradient)->setChecked(false);
        d->group->button(KoFillConfigWidget::Pattern)->setChecked(false);
        d->colorButton->setDisabled(true);
        return;
    }

    KoZoomHandler zoomHandler;
    const qreal realWidth = zoomHandler.resolutionX() * width();
    const qreal realHeight = zoomHandler.resolutionX() * height();

    const qreal zoom = (realWidth > realHeight) ? realHeight : realWidth;
    zoomHandler.setZoom(zoom);

    shape->waitUntilReady(zoomHandler, false);
    setBackground(shape->background());
}

void KoFillConfigWidget::setBackground(const QSharedPointer<KoShapeBackground> &background)
{
    const QSignalBlocker blocker(d->colorAction);
    d->background = background;
    d->colorButton->setEnabled(true);
    if (!background) {
        // No Fill
        d->group->button(KoFillConfigWidget::None)->setChecked(true);
        d->colorButton->setDefaultAction(d->noFillAction);
        d->colorButton->setDisabled(true);
        d->colorButton->setPopupMode(QToolButton::InstantPopup);
        return;
    }

    QSharedPointer<KoColorBackground> colorBackground = qSharedPointerDynamicCast<KoColorBackground>(background);
    QSharedPointer<KoGradientBackground> gradientBackground = qSharedPointerDynamicCast<KoGradientBackground>(background);
    QSharedPointer<KoPatternBackground> patternBackground = qSharedPointerDynamicCast<KoPatternBackground>(background);

    if (colorBackground) {
        d->colorAction->setCurrentColor(colorBackground->color());
        d->group->button(KoFillConfigWidget::Solid)->setChecked(true);
        d->colorButton->setDefaultAction(d->colorAction);
    } else if (gradientBackground || qSharedPointerDynamicCast<KoOdfGradientBackground>(background)) {
        d->gradientAction->setCurrentBackground(background);
        d->group->button(KoFillConfigWidget::Gradient)->setChecked(true);
        d->colorButton->setDefaultAction(d->gradientAction);
    } else if (patternBackground) {
        d->patternAction->setCurrentBackground(background);
        d->group->button(KoFillConfigWidget::Pattern)->setChecked(true);
        d->colorButton->setDefaultAction(d->patternAction);
    } else {
        // No Fill
        d->group->button(KoFillConfigWidget::None)->setChecked(true);
        d->colorButton->setDefaultAction(d->noFillAction);
        d->colorButton->setDisabled(true);
    }
    d->colorButton->setPopupMode(QToolButton::InstantPopup);
}
