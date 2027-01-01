// SPDX-License-Identifier: Apache-2.0
#pragma once
#include <QWidget>
#include <QVector>

// The editor owns the capabilities. This widget only handles inclusive DMX intervals.
class RangeBar final : public QWidget
{
    Q_OBJECT
public:
    explicit RangeBar(QWidget *parent);
    void setRanges(QVector<QPair<int, int>> ranges, bool editable);
    static QColor color(int index);
signals:
    void splitAt(int value);
    void moveBoundary(int before, int after);
    void mergeAt(int value);

protected:
    void paintEvent(QPaintEvent *) override;
    void mousePressEvent(QMouseEvent *e) override;
    void mouseMoveEvent(QMouseEvent *e) override;
    void mouseReleaseEvent(QMouseEvent *e) override;
    void keyPressEvent(QKeyEvent *e) override;
    void leaveEvent(QEvent *) override;
    void focusOutEvent(QFocusEvent *e) override;

private:
    int posFor(int value) const;
    int valueFor(int x) const;
    int handleAt(int x) const;
    int leftIndex(int value) const;
    void moveTo(int value);
    QVector<QPair<int, int>> m_ranges;
    int m_selected = -1;
    int m_hover = -1;
    int m_origin = -1;
    int m_offset = 0;
};
