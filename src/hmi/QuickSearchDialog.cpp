//========================================================================
//
// ngPost Deluxe: https://github.com/thenormal/ngPost-Deluxe
//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, version 3.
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

#include "QuickSearchDialog.h"

#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPropertyAnimation>
#include <QVBoxLayout>

static QString groupLabel(const QString &group)
{
    if (group == "Page")   return QuickSearchDialog::tr("Page");
    if (group == "Action") return QuickSearchDialog::tr("Action");
    if (group == "Post")   return QuickSearchDialog::tr("Post");
    return QuickSearchDialog::tr("History");
}

QuickSearchDialog::QuickSearchDialog(QWidget *parent, bool animated) :
    QDialog(parent, Qt::Popup | Qt::FramelessWindowHint), _animated(animated)
{
    setObjectName("quickSearch");
    setAttribute(Qt::WA_StyledBackground, true);
    setMinimumWidth(560);
    QVBoxLayout *l = new QVBoxLayout(this);
    l->setContentsMargins(12, 12, 12, 12);
    l->setSpacing(8);
    _edit = new QLineEdit(this);
    _edit->setPlaceholderText(tr("Go to a page, a post, the history or an action..."));
    _edit->installEventFilter(this);
    l->addWidget(_edit);
    _list = new QListWidget(this);
    _list->setFrameShape(QFrame::NoFrame);
    _list->setFocusPolicy(Qt::NoFocus);
    _list->setMinimumHeight(260);
    l->addWidget(_list, 1);
    _empty = new QLabel(tr("Nothing found"), this);
    _empty->setObjectName("hint");
    _empty->setAlignment(Qt::AlignCenter);
    l->addWidget(_empty);
    _more = new QLabel(this);
    _more->setObjectName("hint");
    _more->hide();
    l->addWidget(_more);
    QLabel *keys = new QLabel(tr("Up / Down to choose, Enter to go, Esc to close"), this);
    keys->setObjectName("hint");
    l->addWidget(keys);
    connect(_edit, &QLineEdit::textChanged, this, [this](){ _filter(); });
    connect(_list, &QListWidget::itemClicked, this, [this](){ _runCurrent(); });
}

void QuickSearchDialog::popup()
{
    _edit->clear();
    _filter();
    if (QWidget *p = parentWidget())
    {
        adjustSize();
        move(p->mapToGlobal(QPoint((p->width() - width()) / 2, qMax(40, p->height() / 8))));
    }
    if (_animated)
    {
        setWindowOpacity(0.);
        show();
        QPropertyAnimation *a = new QPropertyAnimation(this, "windowOpacity", this);
        a->setDuration(140);
        a->setStartValue(0.);
        a->setEndValue(1.);
        a->start(QAbstractAnimation::DeleteWhenStopped);
    }
    else
        show();
    _edit->setFocus();
}

void QuickSearchDialog::_filter()
{
    const QString text = _edit->text().trimmed();
    const QStringList words = text.toLower().split(' ', Qt::SkipEmptyParts);
    _list->clear();
    _shown.clear();
    // without words: the pages and the actions; with words: more room, the list scrolls
    const int maxItems = words.isEmpty() ? 12 : sMaxShown;
    // the pages and actions first, then the posts, then the history
    static const QStringList order = {"Page", "Action", "Post", "History"};
    QList<int> matches;
    int historyMatches = 0, historyShown = 0;
    for (const QString &group : order)
        for (int i = 0; i < _items.size(); ++i)
        {
            const Item &it = _items.at(i);
            if (it.group != group)
                continue;
            const QString hay = (it.title + " " + it.subtitle).toLower();
            bool all = true;
            for (const QString &w : words)
                all = all && hay.contains(w);
            if (!all)
                continue;
            matches << i;
            if (group == "History")
                ++historyMatches;
        }
    for (int i : matches)
    {
        if (_shown.size() >= maxItems)
            break;
        const Item &it = _items.at(i);
        if (it.group == "History")
            ++historyShown;
        QListWidgetItem *li = new QListWidgetItem(_list);
        QLabel *lbl = new QLabel(QString("<b>%1</b>&nbsp;&nbsp;<span style='color:gray'>%2%3</span>")
                                 .arg(it.title.toHtmlEscaped(), groupLabel(it.group).toHtmlEscaped(),
                                      it.subtitle.isEmpty() ? QString() : QString(" \xC2\xB7 ") + it.subtitle.toHtmlEscaped()));
        lbl->setContentsMargins(8, 6, 8, 6);
        li->setSizeHint(QSize(0, 34));
        _list->setItemWidget(li, lbl);
        _shown << i;
    }
    // more matches than lines: it is said, and the whole history can be opened with the same words
    const bool cut = matches.size() > _shown.size();
    if (cut && historyMatches > historyShown && _historySearch && !text.isEmpty())
    {
        QListWidgetItem *li = new QListWidgetItem(_list);
        QLabel *lbl = new QLabel(QString("<b>%1</b>").arg(tr("Show all %1 matching entries in the History").arg(historyMatches).toHtmlEscaped()));
        lbl->setContentsMargins(8, 6, 8, 6);
        li->setSizeHint(QSize(0, 34));
        _list->setItemWidget(li, lbl);
        _shown << static_cast<int>(sShowInHistory);
    }
    _more->setText(tr("%1 of %2 shown: type more words to narrow down.").arg(_shown.size() - (_shown.contains(static_cast<int>(sShowInHistory)) ? 1 : 0)).arg(matches.size()));
    _more->setVisible(cut);
    if (_list->count())
        _list->setCurrentRow(0);
    _empty->setVisible(_list->count() == 0);
    _list->setVisible(_list->count() > 0);
}

void QuickSearchDialog::_runCurrent()
{
    const int row = _list->currentRow();
    if (row < 0 || row >= _shown.size())
        return;
    if (_shown.at(row) == sShowInHistory)
    {
        const QString text = _edit->text().trimmed();
        close();
        if (_historySearch)
            _historySearch(text);
        return;
    }
    std::function<void()> run = _items.at(_shown.at(row)).run;
    close();
    if (run)
        run();
}

bool QuickSearchDialog::eventFilter(QObject *obj, QEvent *event)
{
    if (obj == _edit && event->type() == QEvent::KeyPress)
    {
        QKeyEvent *k = static_cast<QKeyEvent *>(event);
        const int row = _list->currentRow(), n = _list->count();
        switch (k->key())
        {
        case Qt::Key_Down: if (n) _list->setCurrentRow((row + 1) % n); return true;
        case Qt::Key_Up:   if (n) _list->setCurrentRow((row + n - 1) % n); return true;
        case Qt::Key_Return:
        case Qt::Key_Enter: _runCurrent(); return true;
        case Qt::Key_Escape: close(); return true;
        default: break;
        }
    }
    return QDialog::eventFilter(obj, event);
}
