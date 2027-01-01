// SPDX-License-Identifier: Apache-2.0
#include "rangebar.h"
#include <QMouseEvent>
#include <QPainter>
#include <QKeyEvent>
#include <algorithm>

RangeBar::RangeBar(QWidget *parent) : QWidget(parent)
{
    setObjectName("rangeBar");
    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(true);
    setMinimumWidth(280);
    setFixedHeight(78);
    setAccessibleName(tr("DMX ranges"));
    setCursor(Qt::CrossCursor);
}

QColor RangeBar::color(int i)
{
    static const char *colors[] = {"#96aac8", "#65daba", "#b8a0fc", "#ffcb78", "#75baff", "#f599a6"};
    return QColor(colors[i % 6]);
}

void RangeBar::setRanges(QVector<QPair<int,int>> ranges, bool editable)
{
    m_ranges = ranges;
    setEnabled(editable);
    if (!editable || leftIndex(m_selected) < 0)
        m_origin = m_selected = -1;
    update();
}

int RangeBar::posFor(int v) const
{
    return 12 + qRound(v * (width() - 24) / 256.0);
}

int RangeBar::valueFor(int x) const
{
    return qBound(0, qRound((x - 12) * 256.0 / (width() - 24)), 255);
}

int RangeBar::leftIndex(int value) const
{
    for (int i = 1; i < m_ranges.size(); ++i)
        if (m_ranges[i].first == value && m_ranges[i-1].second + 1 == value)
            return i - 1;
    return -1;
}

int RangeBar::handleAt(int x) const
{
    int best = 8, handle = -1;
    for (int i = 1; i < m_ranges.size(); ++i)
    {
        int value = m_ranges[i].first;
        int distance = qAbs(posFor(value) - x);
        if (distance < best && m_ranges[i-1].second + 1 == value)
        {
            best = distance;
            handle = value;
        }
    }
    return handle;
}

void RangeBar::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    if (!isEnabled())
        p.setOpacity(.55);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor("#303d48"));
    p.drawRoundedRect(12, 24, width()-24, 32, 5, 5);
    QFont f = font();
    f.setPixelSize(12);
    f.setBold(true);
    p.setFont(f);
    for (int i = 0; i < m_ranges.size(); ++i)
    {
        auto r = m_ranges.at(i);
        int x = posFor(r.first);
        QRect area(x, 24, qMax(1, posFor(r.second + 1)-x-1), 32);
        p.setPen(Qt::NoPen);
        p.setBrush(color(i));
        p.drawRoundedRect(area, 4, 4);
        QString label = QString("%1 – %2").arg(r.first).arg(r.second);
        p.setPen(QColor("#14212b"));
        if (area.width() > p.fontMetrics().horizontalAdvance(label) + 22)
            p.drawText(area, Qt::AlignCenter, label);
    }
    for (int i = 1; i < m_ranges.size(); ++i)
    {
        int v = m_ranges[i].first;
        if (m_ranges[i-1].second+1 != v)
            continue;
        int x = posFor(v);
        bool active = m_selected == v && hasFocus();
        p.setBrush(active ? QColor("#67e8c9") : QColor("#f1f5fb"));
        p.setPen(QPen(QColor("#14212b"), 1.5));
        p.drawRoundedRect(QRect(x-5,19,10,42),4,4);
        p.drawLine(x,34,x,46);
    }
    p.setPen(QColor("#aebeca"));
    p.drawText(10,75,"0");
    p.drawText(width()-35,75,"255");
    int v = m_origin >= 0 ? m_selected : m_hover >= 0 ? m_hover : hasFocus() ? m_selected : -1;
    if (v < 0 || !isEnabled())
        return;
    int x = posFor(v);
    if (leftIndex(v) < 0)
    {
        p.setPen(QPen(QColor("#13232b"), 2, Qt::DashLine));
        p.drawLine(x,24,x,56);
    }
    p.setPen(palette().color(QPalette::WindowText));
    p.drawText(QRect(qBound(0,x-35,width()-70),0,70,19), Qt::AlignCenter,
               (leftIndex(v) >= 0 ? QString() : QString("+ ")) + QString::number(v));
}

void RangeBar::mousePressEvent(QMouseEvent *e)
{
    if (e->pos().y() < 15 || e->pos().y() > 65)
        return;
    m_selected = handleAt(e->pos().x());
    if (e->button() == Qt::RightButton || e->modifiers().testFlag(Qt::ControlModifier))
    {
        if (m_selected >= 0)
            emit mergeAt(m_selected);
    }
    else if (e->button() == Qt::LeftButton)
    {
        if (m_selected < 0)
        {
            m_selected = valueFor(e->pos().x());
            emit splitAt(m_selected);
        }
        if (leftIndex(m_selected) >= 0)
        {
            m_origin = m_selected;
            m_offset = e->pos().x() - posFor(m_selected);
            setCursor(Qt::SplitHCursor);
        }
    }
    update();
}

void RangeBar::moveTo(int value)
{
    int i = leftIndex(m_selected);
    if (i < 0)
        return;
    int old = m_selected;
    m_selected = qBound(m_ranges[i].first + 1, value, m_ranges[i+1].second);
    if (old != m_selected)
        emit moveBoundary(old, m_selected);
    update();
}

void RangeBar::mouseMoveEvent(QMouseEvent *e)
{
    int x = e->pos().x();
    if (m_origin >= 0 && (e->buttons() & Qt::LeftButton))
    {
        moveTo(valueFor(x - m_offset));
        return;
    }
    int handle = handleAt(x);
    m_hover = handle < 0 ? valueFor(x) : handle;
    setCursor(handle < 0 ? Qt::CrossCursor : Qt::SplitHCursor);
    update();
}

void RangeBar::mouseReleaseEvent(QMouseEvent *e)
{
    if (m_origin >= 0 && e->button() == Qt::LeftButton)
        moveTo(valueFor(e->pos().x() - m_offset));
    m_origin = m_hover = -1;
    update();
}

void RangeBar::leaveEvent(QEvent *)
{
    m_hover = -1;
    update();
}

void RangeBar::focusOutEvent(QFocusEvent *)
{
    m_origin = -1;
    update();
}

void RangeBar::keyPressEvent(QKeyEvent *e)
{
    m_hover = -1;
    if (leftIndex(m_selected) >= 0)
    {
        switch (e->key())
        {
            case Qt::Key_Left: moveTo(m_selected-1); return;
            case Qt::Key_Right: moveTo(m_selected+1); return;
            case Qt::Key_Backspace:
            case Qt::Key_Delete: emit mergeAt(m_selected); return;
            case Qt::Key_Escape:
                if (m_origin >= 0)
                {
                    moveTo(m_origin);
                    m_origin = -1;
                    return;
                }
        }
    }
    QWidget::keyPressEvent(e);
}
