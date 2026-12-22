// SPDX-License-Identifier: LGPL-2.0-or-later

#include "KPrNotesToolFactory.h"

#include "KPrNotes.h"
#include "KPrPage.h"
#include <KoDocument.h>
#include <KoPACanvasBase.h>
#include <KoPADocument.h>
#include <KoPAView.h>
#include <KoPointerEvent.h>
#include <KoTextDocument.h>
#include <KoTextEditor.h>
#include <KoTextShapeDataBase.h>
#include <KoToolBase.h>
#include <kundo2stack.h>

#include <KLocalizedString>

#include <QKeyEvent>
#include <QPlainTextEdit>
#include <QPointer>
#include <QScopedValueRollback>
#include <QTextDocument>
#include <QTimer>

namespace
{
class NotesEditor : public QPlainTextEdit
{
public:
    explicit NotesEditor(KUndo2Stack *undoStack)
        : m_undoStack(undoStack)
    {
        setUndoRedoEnabled(false);
    }

protected:
    void keyPressEvent(QKeyEvent *event) override
    {
        if (event->matches(QKeySequence::Undo)) {
            m_undoStack->undo();
        } else if (event->matches(QKeySequence::Redo)) {
            m_undoStack->redo();
        } else {
            QPlainTextEdit::keyPressEvent(event);
            return;
        }
        event->accept();
    }

private:
    KUndo2Stack *const m_undoStack;
};

class NotesTool : public KoToolBase
{
public:
    NotesTool(KoCanvasBase *canvas, KoPAView *view)
        : KoToolBase(canvas)
        , m_view(view)
    {
        connect(view->proxyObject, &KoPAViewProxyObject::activePageChanged, this, &NotesTool::updateActivePage);
    }

    void paint(QPainter &, const KoViewConverter &) override
    {
    }

    void mousePressEvent(KoPointerEvent *event) override
    {
        event->ignore();
    }

    void mouseMoveEvent(KoPointerEvent *event) override
    {
        event->ignore();
    }

    void mouseReleaseEvent(KoPointerEvent *event) override
    {
        event->ignore();
    }

    void activate(ToolActivation, const QSet<KoShape *> &) override
    {
        useCursor(Qt::ArrowCursor);
        updateActivePage();
        focusEditor();
    }

protected:
    QWidget *createOptionWidget() override
    {
        m_editor = new NotesEditor(m_view->koDocument()->undoStack());
        m_editor->setAccessibleName(i18nc("@label", "Speaker Notes"));
        m_editor->setPlaceholderText(i18nc("@info:placeholder", "Add speaker notes for this slide"));
        connect(m_editor->document(), &QTextDocument::contentsChange, this, &NotesTool::updateNotes);
        updateActivePage();
        focusEditor();
        return m_editor;
    }

private:
    void focusEditor()
    {
        if (m_editor) {
            QTimer::singleShot(0, this, [this] {
                if (m_editor && m_editor->isVisible()) {
                    m_editor->setFocus();
                }
            });
        }
    }

    void updateActivePage()
    {
        if (!m_editor) {
            return;
        }

        if (m_source) {
            disconnect(m_source, nullptr, this, nullptr);
        }

        auto *page = dynamic_cast<KPrPage *>(m_view->activePage());
        auto *shape = page ? page->pageNotes()->textShape() : nullptr;
        auto *data = shape ? qobject_cast<KoTextShapeDataBase *>(shape->userData()) : nullptr;
        m_source = data ? data->document() : nullptr;
        m_editor->setReadOnly(!m_source || !m_view->koDocument()->isReadWrite());
        if (m_source) {
            connect(m_source, &QTextDocument::contentsChanged, this, &NotesTool::syncEditor);
        }
        syncEditor();
    }

    void syncEditor()
    {
        if (m_syncing || !m_editor) {
            return;
        }
        const QString notes = m_source ? m_source->toPlainText() : QString();
        if (m_editor->toPlainText() != notes) {
            QScopedValueRollback guard(m_syncing, true);
            const int position = m_editor->textCursor().position();
            m_editor->setPlainText(notes);
            auto cursor = m_editor->textCursor();
            cursor.setPosition(qMin(position, notes.size()));
            m_editor->setTextCursor(cursor);
        }
    }

    void updateNotes(int position, int removed, int added)
    {
        if (m_syncing || !m_source || m_editor->isReadOnly()) {
            return;
        }

        auto *editor = KoTextDocument(m_source).textEditor();
        if (!editor) {
            return;
        }

        const int end = m_source->characterCount() - 1;
        if (position > end) {
            return;
        }
        const QString inserted = m_editor->toPlainText().mid(position, added);
        {
            QScopedValueRollback guard(m_syncing, true);
            editor->setPosition(position);
            editor->setPosition(qMin(position + removed, end), QTextCursor::KeepAnchor);
            if (!inserted.isEmpty()) {
                editor->insertText(inserted);
            } else if (removed > 0) {
                editor->deleteChar();
            }
        }
        syncEditor();
    }

    KoPAView *const m_view;
    QPointer<QPlainTextEdit> m_editor;
    QPointer<QTextDocument> m_source;
    bool m_syncing = false;
};
}

KPrNotesToolFactory::KPrNotesToolFactory()
    : KoToolFactoryBase(QStringLiteral("KPrNotesTool"))
{
    setToolType(QStringLiteral("calligrastage"));
    setActivationShapeId(QStringLiteral("flake/always"));
    setToolTip(i18nc("@info:tooltip", "Speaker Notes"));
    setIconName(QStringLiteral("comment-symbolic"));
    setPriority(99);
}

KoToolBase *KPrNotesToolFactory::createTool(KoCanvasBase *canvas)
{
    auto *pageCanvas = dynamic_cast<KoPACanvasBase *>(canvas);
    auto *view = pageCanvas ? dynamic_cast<KoPAView *>(pageCanvas->koPAView()) : nullptr;
    return view && view->kopaDocument()->pageType() == KoPageApp::Slide ? new NotesTool(canvas, view) : nullptr;
}
