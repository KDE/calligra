/* This file is part of the KDE project
 * SPDX-FileCopyrightText: 2011 C. Boemann KO GmbH <cbo@kogmbh.com>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */
#ifndef TABLEITERATOR_H
#define TABLEITERATOR_H

#include <QString>
#include <QVector>

#include <memory>

class FrameIterator;
class KoTextLayoutArea;
class QTextTable;

/**
 * Convenience cursor class used during table layout.
 *
 * The class holds information about a table and the current row. Can also
 * provide a FrameIterator for a given column in the table.
 */
class TableIterator
{
public:
    /**
     * Constructs a new iterator for the given table.
     *
     * @param table table to use.
     */
    explicit TableIterator(QTextTable *table);

    /**
     * Constructs a new iterator initialized from another.
     *
     * @param other iterator to initialize the iterator from.
     */
    explicit TableIterator(TableIterator *other);

    /// Destructor.
    ~TableIterator();

    /// Compare this iterator to another.
    bool operator==(const TableIterator &other) const;

    /**
     * Returns a frame iterator that iterates over the frames in a given column.
     *
     * @param column column for which and iterator should be returned.
     */
    FrameIterator *frameIterator(int column);

    /// Cell areas of laid out header rows. Every area showing them holds a reference, so a
    /// page painted before it is laid out again never sees freed areas.
    class HeaderCells
    {
    public:
        explicit HeaderCells(const QVector<QVector<KoTextLayoutArea *>> &cells);
        ~HeaderCells();
        const QVector<QVector<KoTextLayoutArea *>> cells;
    };

    /// Header rows repeated on later pages while the rows of their group continue.
    struct HeaderRun {
        int start;
        int end; // Exclusive
        int scopeEnd; // End of the innermost enclosing group
        /// Geometry from the area that laid the rows out; empty until then.
        qreal positionX = 0;
        QVector<qreal> rowPositions;
        std::shared_ptr<const HeaderCells> cells;

        bool isLaidOut() const
        {
            return !rowPositions.isEmpty();
        }
        bool repeatsBefore(int row) const
        {
            return isLaidOut() && end <= row && row < scopeEnd;
        }
    };

    /// Table being iterated over.
    QTextTable *table;
    /// Current row.
    int row;
    /// Frame iterators, one for each column.
    QVector<FrameIterator *> frameIterators;
    /// Repeatable header rows, in document order.
    QVector<HeaderRun> headerRuns;
    /// The name of the master-page that is used for this table.
    QString masterPageName;
};

#endif
