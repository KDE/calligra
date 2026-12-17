/* This file is part of the KDE project
 *
 * SPDX-FileCopyrightText: 2012 Inge Wallin <inge@lysator.liu.se>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

// Own
#include "SceneObject.h"

// Qt
#include <QBuffer>
#include <QPainter>
#include <QPixmapCache>
#include <QTimer>

// Calligra
#include <KoColorBackground.h>
#include <KoFilterEffectStack.h>
#include <KoImageCollection.h>
#include <KoImageData.h>
#include <KoOdfLoadingContext.h>
#include <KoShapeLoadingContext.h>
#include <KoShapePaintingContext.h>
#include <KoShapeSavingContext.h>
#include <KoViewConverter.h>
#include <KoXmlNS.h>
#include <KoXmlWriter.h>

// 3D shape
#include "Objects.h"
#include "ThreedDebug.h"

SceneObject::SceneObject(Object3D *parent, bool topLevel)
    : Object3D(parent)
#if IMPLEMENT_AS_SHAPECONTAINER
    , KoShapeContainer()
#endif
    , m_topLevel(topLevel)
    , m_threeDParams(nullptr)
{
}

SceneObject::~SceneObject()
{
    delete m_threeDParams;
    qDeleteAll(m_objects);
}

/// reimplemented from KoShapeContainer
void SceneObject::paintComponent(QPainter &painter, const KoViewConverter &converter, KoShapePaintingContext &paintcontext)
{
    Q_UNUSED(painter);
    Q_UNUSED(converter);
    Q_UNUSED(paintcontext);
}

void SceneObject::paint(QPainter &painter, const KoViewConverter &converter, KoShapePaintingContext &context)
{
    Q_UNUSED(context);

    // Nested scenes are drawn as part of the top level one.
    if (!m_topLevel) {
        return;
    }

    applyConversion(painter, converter);
    const bool wireframe = m_threeDParams && m_threeDParams->shadeMode() == Ko3dScene::Draft;
    Renderer3D::paint(painter, projectedFaces(), wireframe);
}

QList<ProjectedFace3D> SceneObject::projectedFaces() const
{
    if (m_projectedSize == size() && !m_projectedFaces.isEmpty()) {
        return m_projectedFaces;
    }

    Camera3D camera;
    Lighting3D lighting;
    if (m_threeDParams) {
        camera.vrp = m_threeDParams->vrp();
        camera.vpn = m_threeDParams->vpn();
        camera.vup = m_threeDParams->vup();
        camera.perspective = m_threeDParams->projection() == Ko3dScene::Perspective;

        lighting.ambient = m_threeDParams->ambientColor();
        lighting.twoSided = m_threeDParams->lightingMode();
        const auto lights = m_threeDParams->lights();
        for (const Ko3dScene::Lightsource &light : lights) {
            if (light.enabled()) {
                lighting.lights.append({light.direction(), light.diffuseColor()});
            }
        }
    } else {
        lighting.lights.append({QVector3D(1, 1, 1), QColor(0xcc, 0xcc, 0xcc)});
    }

    Mesh3D sceneMesh = mesh();
    sceneMesh.transform(transformMatrix());

    // LibreOffice fits the projected corners of the scene's bounding box, not the outline of the geometry.
    QList<QVector3D> fitPoints = boundingBox().corners();
    for (QVector3D &corner : fitPoints) {
        corner = transformMatrix().map(corner);
    }

    m_projectedFaces = Renderer3D::project(sceneMesh, camera, lighting, QRectF(QPointF(0, 0), size()), fitPoints, [](const Face3D &face) {
        const auto *shape = dynamic_cast<const KoShape *>(face.object);
        const auto background = shape ? shape->background().dynamicCast<KoColorBackground>() : nullptr;
        // LibreOffice's default 3D object color.
        return background ? background->color() : QColor(0x72, 0x9f, 0xcf);
    });
    m_projectedSize = size();
    return m_projectedFaces;
}

Mesh3D SceneObject::mesh() const
{
    Mesh3D result;
    for (const Object3D *object : std::as_const(m_objects)) {
        Mesh3D child = object->mesh();
        child.transform(object->transformMatrix());
        result.append(child);
    }
    return result;
}

Box3D SceneObject::boundingBox() const
{
    Box3D result;
    for (const Object3D *object : std::as_const(m_objects)) {
        result.unite(object->boundingBox().transformed(object->transformMatrix()));
    }
    return result;
}

void SceneObject::saveOdf(KoShapeSavingContext &context) const
{
    if (m_topLevel) {
        saveObjectOdf(context);
    }
}

void SceneObject::saveObjectOdf(KoShapeSavingContext &context) const
{
    KoXmlWriter &writer = context.xmlWriter();

    writer.startElement("dr3d:scene");
    if (m_topLevel) {
        saveOdfAttributes(context, (OdfAdditionalAttributes | OdfMandatories | OdfGeometry));
    } else {
        saveOdfAttributes(context, (OdfAdditionalAttributes | OdfMandatories));
    }

    if (m_topLevel && m_threeDParams)
        m_threeDParams->saveOdfAttributes(writer);

    // 2.1 Light sources
    if (m_topLevel && m_threeDParams)
        m_threeDParams->saveOdfChildren(writer);

    // 2.2 Objects in the scene
    for (const Object3D *object : std::as_const(m_objects)) {
        object->saveObjectOdf(context);
    }

    writer.endElement(); // dr3d:scene
}

bool SceneObject::loadOdf(const KoXmlElement &sceneElement, KoShapeLoadingContext &context)
{
    // Load style information.
    if (m_topLevel) {
        loadOdfAttributes(sceneElement, context, (OdfAdditionalAttributes | OdfMandatories | OdfGeometry));
    } else {
        loadOdfAttributes(sceneElement, context, (OdfAdditionalAttributes | OdfMandatories));
    }
    Object3D::loadOdf(sceneElement, context);

    // Load the view parameters.
    if (m_topLevel) {
        m_threeDParams = load3dScene(sceneElement);
    }

    // Load the child elements, i.e the scene itself.

    // From the ODF 1.1 spec section 9.4.1:
    //
    // The elements that may be contained in the <dr3d:scene> element are:
    //  * Title (short accessible name) – see section 9.2.20.
    //  * Long description (in support of accessibility) – see section 9.2.20.
    //  * Light – see section 9.4.2. (handled by Ko3DScene)
    //
    //  * Scene – see section 9.4.1.     [All of these can be 0 or more.]
    //  * Cube – see section 9.4.3.
    //  * Sphere – see section 9.4.4.
    //  * Extrude – see section 9.4.5.
    //  * Rotate – see section 9.4.6.
    //
    // The lights are skipped here, they are taken care of by the call
    // to load3dScene() above.
    KoXmlElement elem;
    forEachElement(elem, sceneElement)
    {
        if (elem.localName() == "scene" && elem.namespaceURI() == KoXmlNS::dr3d) {
            SceneObject *scene = new SceneObject(this, false);
            scene->loadOdf(elem, context);
            m_objects.append(scene);
#if IMPLEMENT_AS_SHAPECONTAINER
            addShape(scene);
#endif

        } else if (elem.localName() == "sphere" && elem.namespaceURI() == KoXmlNS::dr3d) {
            Sphere *sphere = new Sphere(this);
            sphere->loadOdf(elem, context);
            m_objects.append(sphere);
#if IMPLEMENT_AS_SHAPECONTAINER
            addShape(sphere);
#endif
        } else if (elem.localName() == "cube" && elem.namespaceURI() == KoXmlNS::dr3d) {
            Cube *cube = new Cube(this);
            cube->loadOdf(elem, context);
            m_objects.append(cube);
#if IMPLEMENT_AS_SHAPECONTAINER
            addShape(cube);
#endif
        } else if (elem.localName() == "extrude" && elem.namespaceURI() == KoXmlNS::dr3d) {
            Extrude *extrude = new Extrude(this);
            extrude->loadOdf(elem, context);
            m_objects.append(extrude);
#if IMPLEMENT_AS_SHAPECONTAINER
            addShape(extrude);
#endif
        } else if (elem.localName() == "rotate" && elem.namespaceURI() == KoXmlNS::dr3d) {
            Rotate *rotate = new Rotate(this);
            rotate->loadOdf(elem, context);
            m_objects.append(rotate);
#if IMPLEMENT_AS_SHAPECONTAINER
            addShape(rotate);
#endif
        }
    }

    debugThreed << "Objects:" << m_objects.size();
#if IMPLEMENT_AS_SHAPECONTAINER
    debugThreed << "Objects in shape container:" << shapeCount();
#endif

    return true;
}

void SceneObject::waitUntilReady(const KoViewConverter &converter, bool asynchronous) const
{
    Q_UNUSED(converter);
    Q_UNUSED(asynchronous);
}
