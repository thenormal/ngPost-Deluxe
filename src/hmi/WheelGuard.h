//========================================================================
//
// Copyright (C) 2020 Matthieu Bruel <Matthieu.Bruel@gmail.com>
// This file is a part of ngPost : https://github.com/mbruel/ngPost
//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, version 3..
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program. If not, see <http://www.gnu.org/licenses/>
//
//========================================================================


#ifndef WHEELGUARD_H
#define WHEELGUARD_H

#include <QAbstractItemView>
#include <QAbstractScrollArea>
#include <QAbstractSpinBox>
#include <QApplication>
#include <QComboBox>
#include <QWheelEvent>

//! The mouse wheel over a number box or a list that is not selected scrolls the page, instead of changing the value by mistake
class WheelGuard : public QObject
{
public:
    explicit WheelGuard(QObject *parent) : QObject(parent) {}
protected:
    bool eventFilter(QObject *obj, QEvent *event) override
    {
        if (event->type() != QEvent::Wheel || !obj->isWidgetType())
            return false;
        QWidget *w = static_cast<QWidget *>(obj);
        // over a number box the wheel arrives on its text field
        QWidget *target = qobject_cast<QAbstractSpinBox *>(w) || qobject_cast<QComboBox *>(w) ? w : w->parentWidget();
        if (!target || !(qobject_cast<QAbstractSpinBox *>(target) || qobject_cast<QComboBox *>(target)))
            return false;
        if (target->hasFocus() || target->isAncestorOf(QApplication::focusWidget()))
            return false; // selected: the wheel changes the value
        if (QComboBox *combo = qobject_cast<QComboBox *>(target))
            if (combo->view() && combo->view()->isVisible())
                return false;
        QWidget *p = target->parentWidget();
        while (p && !qobject_cast<QAbstractScrollArea *>(p))
            p = p->parentWidget();
        if (p)
        {   // the page under it scrolls
            QAbstractScrollArea *area = static_cast<QAbstractScrollArea *>(p);
            QWheelEvent *we = static_cast<QWheelEvent *>(event);
            QWheelEvent copy(area->viewport()->mapFromGlobal(we->globalPosition().toPoint()), we->globalPosition(), we->pixelDelta(),
                             we->angleDelta(), we->buttons(), we->modifiers(), we->phase(), we->inverted(), we->source());
            QApplication::sendEvent(area->viewport(), &copy);
        }
        return true;
    }
};

#endif // WHEELGUARD_H
