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

#include "HomeWidget.h"
#include "NgPost.h"
#include "hmi/PostsWidget.h"
#include "hmi/StatsWidget.h"
#include "utils/NfoWriter.h"
#include "utils/PostList.h"

#include <QEvent>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLocale>
#include <QProgressBar>
#include <QPushButton>
#include <QRegularExpression>
#include <QScrollArea>
#include <QStyle>
#include <QTimer>
#include <QVBoxLayout>

namespace
{
const int sSpeedSeconds = 300;   //!< the graph shows the last 5 minutes
const int sSpeedPoints  = 60;    //!< one point for 5 seconds

QString humanSpeed(double bytesPerSec)
{
    return NfoWriter::humanSize(static_cast<qint64>(bytesPerSec)) + "/s";
}

//! "62.4 MB" => {"62.4", "MB"}
void splitSize(const QString &text, QString &value, QString &unit)
{
    const int sp = text.lastIndexOf(' ');
    value = sp < 0 ? text : text.left(sp);
    unit  = sp < 0 ? QString() : text.mid(sp + 1);
}

QString etaText(qint64 sec)
{
    if (sec < 0)
        return QString();
    if (sec >= 3600)
        return QObject::tr("%1 h %2 min").arg(sec / 3600).arg((sec % 3600) / 60);
    if (sec >= 60)
        return QObject::tr("%1 min %2 s").arg(sec / 60).arg(sec % 60);
    return QObject::tr("%1 s").arg(sec);
}
} // namespace

HomeWidget::HomeWidget(NgPost *ngPost, QWidget *parent) :
    QWidget(parent), _ngPost(ngPost), _timer(new QTimer(this))
{
    QVBoxLayout *outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    QScrollArea *scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    outer->addWidget(scroll);
    QWidget *content = new QWidget(scroll);
    content->setObjectName("homeContent");
    scroll->setWidget(content);
    QVBoxLayout *root = new QVBoxLayout(content);
    root->setContentsMargins(24, 18, 24, 18);
    root->setSpacing(14);

    // title and the two buttons
    QHBoxLayout *head = new QHBoxLayout();
    QVBoxLayout *titles = new QVBoxLayout();
    titles->setSpacing(2);
    _title = new QLabel(content);
    _title->setObjectName("pageTitle");
    _subtitle = new QLabel(content);
    _subtitle->setObjectName("pageSubtitle");
    titles->addWidget(_title);
    titles->addWidget(_subtitle);
    head->addLayout(titles, 1);
    _checkNzbButton = new QPushButton(content);
    _checkNzbButton->setCursor(Qt::PointingHandCursor);
    _newPostButton = new QPushButton(content);
    _newPostButton->setObjectName("accentButton");
    _newPostButton->setCursor(Qt::PointingHandCursor);
    head->addWidget(_checkNzbButton, 0, Qt::AlignTop);
    head->addWidget(_newPostButton, 0, Qt::AlignTop);
    root->addLayout(head);
    connect(_checkNzbButton, &QAbstractButton::clicked, this, &HomeWidget::checkNzbRequested);
    connect(_newPostButton,  &QAbstractButton::clicked, this, &HomeWidget::newPostRequested);

    // notice of a new version: one line with the button that opens the page What's new
    _news = new QFrame(content);
    _news->setObjectName("card");
    QHBoxLayout *nv = new QHBoxLayout(_news);
    nv->setContentsMargins(16, 10, 10, 10);
    _newsText = new QLabel(_news);
    _newsText->setWordWrap(true);
    nv->addWidget(_newsText, 1);
    _newsButton = new QPushButton(_news);
    _newsButton->setObjectName("accentButton");
    _newsButton->setCursor(Qt::PointingHandCursor);
    nv->addWidget(_newsButton);
    _newsClose = new QPushButton(QString::fromUtf8("\xC3\x97"), _news);
    _newsClose->setFlat(true);
    _newsClose->setCursor(Qt::PointingHandCursor);
    _newsClose->setFixedSize(30, 30);
    _newsClose->setStyleSheet("QPushButton { padding: 0; font-size: 16pt; border: none; background: transparent; } QPushButton:hover { background: rgba(128, 128, 128, 40); border-radius: 6px; }");
    nv->addWidget(_newsClose);
    _news->hide();
    root->addWidget(_news);
    connect(_newsButton, &QAbstractButton::clicked, this, &HomeWidget::whatsNewRequested);
    connect(_newsClose,  &QAbstractButton::clicked, this, &HomeWidget::whatsNewClosed);

    // first start guide: three steps, shown while a server or a newsgroup is missing
    _guide = new QFrame(content);
    _guide->setObjectName("card");
    QVBoxLayout *gv = new QVBoxLayout(_guide);
    gv->setContentsMargins(18, 14, 18, 14);
    gv->setSpacing(10);
    _guideTitle = new QLabel(_guide);
    _guideTitle->setObjectName("cardTitle");
    _guideText = new QLabel(_guide);
    _guideText->setObjectName("hint");
    _guideText->setWordWrap(true);
    gv->addWidget(_guideTitle);
    gv->addWidget(_guideText);
    for (int i = 0; i < 3; ++i)
    {
        QHBoxLayout *sh = new QHBoxLayout();
        sh->setSpacing(12);
        _stepMark[i] = new QLabel(_guide);
        _stepMark[i]->setFixedWidth(28);
        _stepMark[i]->setAlignment(Qt::AlignCenter);
        QVBoxLayout *sv = new QVBoxLayout();
        sv->setSpacing(1);
        _stepTitle[i] = new QLabel(_guide);
        QFont f = _stepTitle[i]->font();
        f.setBold(true);
        _stepTitle[i]->setFont(f);
        _stepHint[i] = new QLabel(_guide);
        _stepHint[i]->setObjectName("hint");
        _stepHint[i]->setWordWrap(true);
        sv->addWidget(_stepTitle[i]);
        sv->addWidget(_stepHint[i]);
        _stepButton[i] = new QPushButton(_guide);
        _stepButton[i]->setCursor(Qt::PointingHandCursor);
        sh->addWidget(_stepMark[i]);
        sh->addLayout(sv, 1);
        sh->addWidget(_stepButton[i], 0, Qt::AlignVCenter);
        gv->addLayout(sh);
    }
    _importButton = new QPushButton(_guide);
    _importButton->setCursor(Qt::PointingHandCursor);
    gv->addWidget(_importButton, 0, Qt::AlignLeft);
    root->addWidget(_guide);
    connect(_stepButton[0], &QAbstractButton::clicked, this, &HomeWidget::addServerRequested);
    connect(_stepButton[1], &QAbstractButton::clicked, this, &HomeWidget::addGroupRequested);
    connect(_stepButton[2], &QAbstractButton::clicked, this, &HomeWidget::newPostRequested);
    connect(_importButton,  &QAbstractButton::clicked, this, &HomeWidget::importRequested);

    // the rest of the page: hidden while the guide is shown
    _dashboard = new QWidget(content);
    QVBoxLayout *dash = new QVBoxLayout(_dashboard);
    dash->setContentsMargins(0, 0, 0, 0);
    dash->setSpacing(14);
    root->addWidget(_dashboard);

    // four numbers
    QGridLayout *tiles = new QGridLayout();
    tiles->setSpacing(10);
    for (int i = 0; i < 4; ++i)
    {
        QFrame *card = new QFrame(content);
        card->setObjectName("card");
        QVBoxLayout *v = new QVBoxLayout(card);
        v->setContentsMargins(14, 10, 14, 10);
        v->setSpacing(2);
        _tileLabel[i] = new QLabel(card);
        _tileLabel[i]->setObjectName("hint");
        QHBoxLayout *line = new QHBoxLayout();
        line->setSpacing(6);
        _tileValue[i] = new QLabel(card);
        _tileValue[i]->setObjectName("statValue");
        _tileSub[i] = new QLabel(card);
        _tileSub[i]->setObjectName("hint");
        _tileSub[i]->setWordWrap(true);
        line->addWidget(_tileValue[i]);
        line->addStretch();
        v->addWidget(_tileLabel[i]);
        v->addLayout(line);
        v->addWidget(_tileSub[i]);
        tiles->addWidget(card, 0, i);
    }
    dash->addLayout(tiles);

    // speed graph and notices
    QHBoxLayout *mid = new QHBoxLayout();
    mid->setSpacing(10);
    QFrame *speedCard = new QFrame(content);
    speedCard->setObjectName("card");
    QVBoxLayout *sv = new QVBoxLayout(speedCard);
    sv->setContentsMargins(14, 10, 14, 10);
    sv->setSpacing(6);
    _speedTitle = new QLabel(speedCard);
    _speedTitle->setObjectName("cardTitle");
    _chart = new ChartWidget(ChartWidget::Type::Line, _ngPost, speedCard);
    _chart->setBinaryScale(true);
    _chart->setMinimumHeight(170);
    _speedHint = new QLabel(speedCard);
    _speedHint->setObjectName("hint");
    sv->addWidget(_speedTitle);
    sv->addWidget(_chart, 1);
    sv->addWidget(_speedHint);
    mid->addWidget(speedCard, 2);

    QFrame *alertCard = new QFrame(content);
    alertCard->setObjectName("card");
    QVBoxLayout *av = new QVBoxLayout(alertCard);
    av->setContentsMargins(14, 10, 14, 10);
    av->setSpacing(8);
    _alertsTitle = new QLabel(alertCard);
    _alertsTitle->setObjectName("cardTitle");
    av->addWidget(_alertsTitle);
    _alertsLayout = new QVBoxLayout();
    _alertsLayout->setSpacing(10);
    av->addLayout(_alertsLayout);
    av->addStretch();
    mid->addWidget(alertCard, 1);
    dash->addLayout(mid);

    // running posts and last posts
    QHBoxLayout *low = new QHBoxLayout();
    low->setSpacing(10);
    QFrame *runCard = new QFrame(content);
    runCard->setObjectName("card");
    QVBoxLayout *rv = new QVBoxLayout(runCard);
    rv->setContentsMargins(14, 10, 14, 10);
    rv->setSpacing(8);
    QHBoxLayout *rh = new QHBoxLayout();
    _runningTitle = new QLabel(runCard);
    _runningTitle->setObjectName("cardTitle");
    _postsLink = new QPushButton(runCard);
    _postsLink->setObjectName("linkButton");
    _postsLink->setCursor(Qt::PointingHandCursor);
    rh->addWidget(_runningTitle, 1);
    rh->addWidget(_postsLink);
    rv->addLayout(rh);
    _runningLayout = new QVBoxLayout();
    _runningLayout->setSpacing(12);
    rv->addLayout(_runningLayout);
    rv->addStretch();
    low->addWidget(runCard, 1);

    QFrame *recentCard = new QFrame(content);
    recentCard->setObjectName("card");
    QVBoxLayout *cv = new QVBoxLayout(recentCard);
    cv->setContentsMargins(14, 10, 14, 10);
    cv->setSpacing(8);
    QHBoxLayout *ch = new QHBoxLayout();
    _recentTitle = new QLabel(recentCard);
    _recentTitle->setObjectName("cardTitle");
    _historyLink = new QPushButton(recentCard);
    _historyLink->setObjectName("linkButton");
    _historyLink->setCursor(Qt::PointingHandCursor);
    ch->addWidget(_recentTitle, 1);
    ch->addWidget(_historyLink);
    cv->addLayout(ch);
    _recentLayout = new QVBoxLayout();
    _recentLayout->setSpacing(8);
    cv->addLayout(_recentLayout);
    cv->addStretch();
    low->addWidget(recentCard, 1);
    dash->addLayout(low);
    root->addStretch();
    connect(_postsLink,   &QAbstractButton::clicked, this, &HomeWidget::showPostsRequested);
    connect(_historyLink, &QAbstractButton::clicked, this, &HomeWidget::showHistoryRequested);

    _speed = QVector<double>(sSpeedSeconds, 0.);
    connect(_timer, &QTimer::timeout, this, [this]() {
        _sampleSpeed();
        if (isVisible())
        {
            refresh();
            if (++_tick % 20 == 0)
                reloadHistory();
        }
    });
    _timer->start(1000);
    // a post that ends is written in the history a moment later
    if (_ngPost->postList())
        connect(_ngPost->postList(), &PostList::postChanged, this, [this](int id) {
            const PostEntry *e = _ngPost->postList()->entry(id);
            if (e && e->isFinished())
                QTimer::singleShot(2000, this, [this]() { reloadHistory(); });
        });
    retranslate();
}

void HomeWidget::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    reloadHistory();
}

void HomeWidget::refreshColors()
{
    _runningSig.clear();
    _showAlerts();
    _showRecent();
    refresh();
}

QColor HomeWidget::_color(int role) const
{
    const bool dark = _ngPost->isDarkTheme();
    switch (role)
    {
    case 1:  return dark ? QColor("#6ccb5f") : QColor("#107c10");
    case 2:  return dark ? QColor("#ff99a4") : QColor("#c42b1c");
    case 3:  return dark ? QColor("#fce100") : QColor("#9d5d00");
    case 4:  return dark ? QColor("#b9b9b9") : QColor("#5c5c5c");
    default: return dark ? QColor("#4cc2ff") : QColor("#0067c0");
    }
}

QLabel *HomeWidget::_chip(const QString &text, const QColor &color, QWidget *parent) const
{
    QLabel *l = new QLabel(text, parent);
    l->setStyleSheet(QString("border-radius: 10px; padding: 2px 10px; font-weight: 600; color: %1; background: rgba(%2, %3, %4, 38);")
                     .arg(color.name()).arg(color.red()).arg(color.green()).arg(color.blue()));
    l->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Fixed);
    return l;
}

void HomeWidget::retranslate()
{
    _title->setText(tr("Home"));
    _subtitle->setText(tr("Summary of the day, updated while you work"));
    _checkNzbButton->setText(tr("Check an NZB..."));
    _newPostButton->setText(tr("New post"));
    _tileLabel[0]->setText(tr("Active posts"));
    _tileLabel[1]->setText(tr("Speed now"));
    _tileLabel[2]->setText(tr("Sent today"));
    _tileLabel[3]->setText(tr("Posts verified"));
    _speedTitle->setText(tr("Total speed"));
    _speedHint->setText(tr("The last 5 minutes, all the posts together"));
    _alertsTitle->setText(tr("Notices"));
    _runningTitle->setText(tr("Running posts"));
    _recentTitle->setText(tr("Last posts"));
    _postsLink->setText(tr("All the posts"));
    _historyLink->setText(tr("History"));
    _guideTitle->setText(tr("Welcome! Three steps and you can post"));
    _guideText->setText(tr("Everything you need is one click away. You can come back to this page at any time."));
    _stepTitle[0]->setText(tr("Add your Usenet server"));
    _stepHint[0]->setText(tr("The place where your files are uploaded: host, port, user and password from your provider. In the Servers page you can also test its speed."));
    _stepButton[0]->setText(tr("Add a server"));
    _stepTitle[1]->setText(tr("Choose a newsgroup"));
    _stepHint[1]->setText(tr("The place where your files are posted, for example alt.binaries.test."));
    _stepButton[1]->setText(tr("Open Settings"));
    _stepTitle[2]->setText(tr("Drop the files and post"));
    _stepHint[2]->setText(tr("Drag files or folders anywhere in the window, or use Quick Post or Guided Post."));
    _stepButton[2]->setText(tr("Quick Post"));
    _importButton->setText(tr("I already use ngPost: import a configuration..."));
    _newsButton->setText(tr("See what's new"));
    _newsClose->setToolTip(tr("Close"));
    if (!_newsVersion.isEmpty())
        _newsText->setText(tr("<b>New in version %1.</b> A short list of what changed.").arg(_newsVersion));
    _runningSig.clear();
    _showAlerts();
    _showRecent();
    refresh();
    setGuide(_hasServer, _hasGroups);
}

void HomeWidget::setWhatsNew(const QString &version)
{
    _newsVersion = version;
    _news->setVisible(!version.isEmpty());
    if (!version.isEmpty())
        _newsText->setText(tr("<b>New in version %1.</b> A short list of what changed.").arg(version));
}

void HomeWidget::setGuide(bool hasServer, bool hasGroups)
{
    _hasServer = hasServer;
    _hasGroups = hasGroups;
    const bool ready = hasServer && hasGroups;
    _guide->setVisible(!ready);
    _dashboard->setVisible(ready);
    _newPostButton->setEnabled(ready);
    if (ready)
        return;
    const bool done[3] = {hasServer, hasGroups, false};
    for (int i = 0; i < 3; ++i)
    {
        const bool current = !done[i] && (i == 0 || (done[0] && (i < 2 || done[1])));
        const QColor c = _color(done[i] ? 1 : (current ? 0 : 4));
        _stepMark[i]->setText(done[i] ? QString::fromUtf8("\xE2\x9C\x93") : QString::number(i + 1));
        _stepMark[i]->setStyleSheet(QString("border-radius: 14px; min-height: 28px; max-height: 28px; font-weight: 700; color: %1; background: rgba(%2, %3, %4, 38);")
                                    .arg(c.name()).arg(c.red()).arg(c.green()).arg(c.blue()));
        _stepButton[i]->setEnabled(current);
    }
}

void HomeWidget::_clear(QVBoxLayout *layout)
{
    while (QLayoutItem *item = layout->takeAt(0))
    {
        if (QWidget *w = item->widget())
        {
            w->hide();
            w->deleteLater();
        }
        else if (QLayout *l = item->layout())
        {
            while (QLayoutItem *sub = l->takeAt(0))
            {
                if (QWidget *sw = sub->widget())
                {
                    sw->hide();
                    sw->deleteLater();
                }
                delete sub;
            }
        }
        delete item;
    }
}

//! total speed of the posts that upload now: one value per second
void HomeWidget::_sampleSpeed()
{
    double total = 0;
    if (const PostList *list = _ngPost->postList())
        for (const PostEntry &e : list->entries())
            if (e.state == PostEntry::State::UPLOADING && !e.speedSamples.isEmpty() && e.sampleMs > 0
                    && QDateTime::currentMSecsSinceEpoch() - e.sampleMs < 5000)
                total += static_cast<double>(e.speedSamples.last());
    _speed.removeFirst();
    _speed.append(total);
}

void HomeWidget::reloadHistory()
{
    _history = _ngPost->historyFile().isEmpty() ? QList<HistoryWidget::Entry>() : HistoryWidget::readEntries(_ngPost);
    _showAlerts();
    _showRecent();
    refresh();
}

QString HomeWidget::_verifiedChip(const HistoryWidget::Entry &e, int *role)
{
    static const QRegularExpression again("^OK \\((\\d+) posted again\\)$");
    static const QRegularExpression missing("^MISSING \\((\\d+)");
    if (e.status.startsWith("ERRORS"))
    {
        *role = 2;
        return tr("Done with errors");
    }
    if (e.verified == "OK")
    {
        *role = 1;
        return tr("Verified");
    }
    QRegularExpressionMatch m = again.match(e.verified);
    if (m.hasMatch())
    {
        *role = 1;
        return tr("Verified, %1 posted again").arg(m.captured(1));
    }
    m = missing.match(e.verified);
    if (m.hasMatch())
    {
        *role = 2;
        return tr("%1 missing").arg(m.captured(1));
    }
    if (e.verified.startsWith("NOT CHECKED"))
    {
        *role = 3;
        return tr("Not checked");
    }
    *role = 4;
    return tr("Not checked");
}

void HomeWidget::_showAlerts()
{
    _clear(_alertsLayout);
    int shown = 0;
    // the most recent entries first: Articles that are missing, then the last good verification
    for (int i = _history.size() - 1; i >= 0 && shown < 2; --i)
    {
        const HistoryWidget::Entry &e = _history.at(i);
        if (!e.verified.startsWith("MISSING"))
            continue;
        QRegularExpressionMatch m = QRegularExpression("^MISSING \\((\\d+)/?(\\d+)?").match(e.verified);
        const QString n = m.hasMatch() ? m.captured(1) : QString("?");
        QWidget *w = new QWidget();
        QHBoxLayout *h = new QHBoxLayout(w);
        h->setContentsMargins(0, 0, 0, 0);
        h->setSpacing(10);
        QLabel *icon = new QLabel(QString::fromUtf8("\xE2\x9A\xA0"), w);
        icon->setStyleSheet(QString("color: %1; font-size: 18px;").arg(_color(3).name()));
        icon->setAlignment(Qt::AlignTop);
        h->addWidget(icon);
        QVBoxLayout *v = new QVBoxLayout();
        v->setSpacing(2);
        QLabel *t = new QLabel(tr("%1 has %2 missing Articles").arg(e.name, n), w);
        t->setWordWrap(true);
        QFont f = t->font();
        f.setBold(true);
        t->setFont(f);
        QLabel *sub = new QLabel(e.lastCheck.isValid()
                                 ? tr("Checked on %1").arg(QLocale().toString(e.lastCheck, QLocale::ShortFormat))
                                 : tr("Written in the history on %1").arg(QLocale().toString(e.date, QLocale::ShortFormat)), w);
        sub->setObjectName("hint");
        v->addWidget(t);
        v->addWidget(sub);
        QHBoxLayout *b = new QHBoxLayout();
        QPushButton *check = new QPushButton(tr("Check again"), w);
        check->setCursor(Qt::PointingHandCursor);
        const HistoryWidget::Entry entry = e;
        connect(check, &QAbstractButton::clicked, this, [this, entry]() { emit checkAgainRequested(entry); });
        b->addWidget(check);
        if (!e.source.isEmpty())
        {
            QPushButton *again = new QPushButton(tr("Post again"), w);
            again->setCursor(Qt::PointingHandCursor);
            const QStringList source = e.source;
            connect(again, &QAbstractButton::clicked, this, [this, source]() { emit postAgainRequested(source); });
            b->addWidget(again);
        }
        b->addStretch();
        v->addLayout(b);
        h->addLayout(v, 1);
        _alertsLayout->addWidget(w);
        ++shown;
    }
    for (int i = _history.size() - 1; i >= 0 && shown < 3; --i)
    {
        const HistoryWidget::Entry &e = _history.at(i);
        if (e.verified != "OK" && !e.verified.startsWith("OK ("))
            continue;
        QWidget *w = new QWidget();
        QHBoxLayout *h = new QHBoxLayout(w);
        h->setContentsMargins(0, 0, 0, 0);
        h->setSpacing(10);
        QLabel *icon = new QLabel(QString::fromUtf8("\xE2\x9C\x93"), w);
        icon->setStyleSheet(QString("color: %1; font-size: 18px; font-weight: 700;").arg(_color(1).name()));
        icon->setAlignment(Qt::AlignTop);
        h->addWidget(icon);
        QVBoxLayout *v = new QVBoxLayout();
        v->setSpacing(2);
        QLabel *t = new QLabel(tr("Verification completed: %1").arg(e.name), w);
        t->setWordWrap(true);
        QFont f = t->font();
        f.setBold(true);
        t->setFont(f);
        QLabel *sub = new QLabel(tr("All the Articles are on the server"), w);
        sub->setObjectName("hint");
        v->addWidget(t);
        v->addWidget(sub);
        h->addLayout(v, 1);
        _alertsLayout->addWidget(w);
        ++shown;
        break;
    }
    if (!shown)
    {
        QLabel *none = new QLabel(_ngPost->_verifyPosts ? tr("Nothing to report.")
                                                         : tr("Nothing to report. Turn on the verification of the posts (Settings, Posts) to be warned when Articles are missing."), this);
        none->setObjectName("hint");
        none->setWordWrap(true);
        _alertsLayout->addWidget(none);
    }
}

void HomeWidget::_showRecent()
{
    _clear(_recentLayout);
    int shown = 0;
    for (int i = _history.size() - 1; i >= 0 && shown < 5; --i, ++shown)
    {
        const HistoryWidget::Entry &e = _history.at(i);
        QWidget *w = new QWidget();
        QHBoxLayout *h = new QHBoxLayout(w);
        h->setContentsMargins(0, 0, 0, 0);
        h->setSpacing(10);
        QVBoxLayout *v = new QVBoxLayout();
        v->setSpacing(1);
        QLabel *name = new QLabel(e.name, w);
        QFont f = name->font();
        f.setBold(true);
        name->setFont(f);
        name->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
        QLabel *meta = new QLabel(QString("%1 \xC2\xB7 %2").arg(e.size, QLocale().toString(e.date, QLocale::ShortFormat)), w);
        meta->setObjectName("hint");
        v->addWidget(name);
        v->addWidget(meta);
        h->addLayout(v, 1);
        int role = 4;
        const QString text = _verifiedChip(e, &role);
        h->addWidget(_chip(text, _color(role), w), 0, Qt::AlignVCenter);
        _recentLayout->addWidget(w);
    }
    if (!shown)
    {
        QLabel *none = new QLabel(_ngPost->historyFile().isEmpty() ? tr("The history is turned off (Settings).")
                                                                    : tr("No post yet."), this);
        none->setObjectName("hint");
        _recentLayout->addWidget(none);
    }
}

void HomeWidget::_showRunning(bool rebuild)
{
    if (rebuild)
    {
        _clear(_runningLayout);
        _rows.clear();
    }
    const PostList *list = _ngPost->postList();
    QVector<const PostEntry *> posts;
    if (list)
        for (const PostEntry &e : list->entries())
            if (!e.isFinished())
                posts << &e;
    int nbShown = 0;
    for (const PostEntry *e : posts)
    {
        if (nbShown >= 4)
            break;
        const int percent = e->progressPercent();
        QString info;
        if (e->state == PostEntry::State::UPLOADING)
        {
            info = QString("%1 %").arg(percent);
            if (e->speed > 0)
                info += " \xC2\xB7 " + humanSpeed(e->speed);
            if (e->etaSec >= 0)
                info += " \xC2\xB7 " + tr("%1 left").arg(etaText(e->etaSec));
        }
        else if (e->state == PostEntry::State::VERIFYING)
            info = tr("Checking the Articles on the servers \xC2\xB7 %1 %").arg(percent);
        else
            info = PostsWidget::stateText(e->state);
        if (rebuild)
        {
            RunRow r;
            r.id = e->id;
            QWidget *w = new QWidget();
            QVBoxLayout *v = new QVBoxLayout(w);
            v->setContentsMargins(0, 0, 0, 0);
            v->setSpacing(4);
            QHBoxLayout *h = new QHBoxLayout();
            r.name = new QLabel(e->name, w);
            QFont f = r.name->font();
            f.setBold(true);
            r.name->setFont(f);
            r.name->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
            r.chip = new QLabel(w);
            r.chip->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Fixed);
            h->addWidget(r.name, 1);
            h->addWidget(r.chip);
            v->addLayout(h);
            r.bar = new QProgressBar(w);
            r.bar->setTextVisible(false);
            r.bar->setFixedHeight(8);
            r.bar->setRange(0, 100);
            v->addWidget(r.bar);
            r.info = new QLabel(w);
            r.info->setObjectName("hint");
            v->addWidget(r.info);
            _runningLayout->addWidget(w);
            _rows << r;
        }
        RunRow &r = _rows[nbShown];
        const int role = e->state == PostEntry::State::VERIFYING ? 1
                       : (e->state == PostEntry::State::PAUSED || e->state == PostEntry::State::WAITING) ? 4 : 0;
        const QColor c = _color(role);
        r.chip->setText(PostsWidget::stateText(e->state));
        r.chip->setStyleSheet(QString("border-radius: 10px; padding: 2px 10px; font-weight: 600; color: %1; background: rgba(%2, %3, %4, 38);")
                              .arg(c.name()).arg(c.red()).arg(c.green()).arg(c.blue()));
        r.bar->setValue(percent);
        const QString barState = e->state == PostEntry::State::VERIFYING ? "done"
                               : (e->state == PostEntry::State::PAUSED || e->state == PostEntry::State::WAITING) ? "paused" : QString();
        if (r.bar->property("state").toString() != barState)
        {
            r.bar->setProperty("state", barState);
            r.bar->style()->unpolish(r.bar);
            r.bar->style()->polish(r.bar);
        }
        r.info->setText(info);
        ++nbShown;
    }
    if (rebuild && nbShown == 0)
    {
        QLabel *none = new QLabel(tr("No post is running. Press New post, or choose Quick Post."), this);
        none->setObjectName("hint");
        none->setWordWrap(true);
        _runningLayout->addWidget(none);
    }
}

void HomeWidget::refresh()
{
    const PostList *list = _ngPost->postList();

    // the running posts: the rows are built again only when the list of the posts or their states change
    QString sig;
    int nbUploading = 0, nbVerifying = 0, nbWaiting = 0, nbActive = 0;
    double speedNow = 0;
    quint64 activeToday = 0;
    if (list)
        for (const PostEntry &e : list->entries())
        {
            if (e.isFinished())
                continue;
            ++nbActive;
            sig += QString("%1:%2;").arg(e.id).arg(static_cast<int>(e.state));
            if (e.state == PostEntry::State::UPLOADING)
                ++nbUploading;
            else if (e.state == PostEntry::State::VERIFYING)
                ++nbVerifying;
            else if (e.state == PostEntry::State::WAITING)
                ++nbWaiting;
            if (e.started.isValid() && e.started.date() == QDate::currentDate())
                activeToday += e.sizeDone;
        }
    sig += QString::number(_ngPost->isDarkTheme());
    const bool rebuild = (sig != _runningSig);
    _runningSig = sig;
    _showRunning(rebuild);

    // speed now: average of the last 3 seconds
    for (int i = sSpeedSeconds - 3; i < sSpeedSeconds; ++i)
        speedNow += _speed.at(i) / 3.;
    QString value, unit;
    splitSize(NfoWriter::humanSize(static_cast<qint64>(speedNow)), value, unit);

    // sent today: the history of today + what the posts running now have sent
    const QDate today = QDate::currentDate();
    double sentToday = static_cast<double>(activeToday), sentYesterday = 0;
    int nbVerified = 0, nbVerifiedOk = 0;
    const QDateTime from = QDateTime::currentDateTime().addDays(-30);
    for (const HistoryWidget::Entry &e : _history)
    {
        if (e.date.date() == today)
            sentToday += e.bytes;
        else if (e.date.date() == today.addDays(-1))
            sentYesterday += e.bytes;
        if (e.date >= from && !e.verified.isEmpty() && !e.verified.startsWith("NOT CHECKED"))
        {
            ++nbVerified;
            if (e.verified.startsWith("OK"))
                ++nbVerifiedOk;
        }
    }

    _tileValue[0]->setText(QString::number(nbActive));
    QStringList parts;
    if (nbUploading) parts << tr("%1 uploading").arg(nbUploading);
    if (nbVerifying) parts << tr("%1 verifying").arg(nbVerifying);
    if (nbWaiting)   parts << tr("%1 waiting").arg(nbWaiting);
    _tileSub[0]->setText(parts.isEmpty() ? tr("nothing is running") : parts.join(", "));
    _tileValue[1]->setText(speedNow > 0 ? value + " " + unit + "/s" : QString("0"));
    _tileSub[1]->setText(tr("all the posts together"));
    QString v2, u2;
    splitSize(NfoWriter::humanSize(static_cast<qint64>(sentToday)), v2, u2);
    _tileValue[2]->setText(sentToday > 0 ? v2 + " " + u2 : QString("0"));
    _tileSub[2]->setText(tr("yesterday %1").arg(NfoWriter::humanSize(static_cast<qint64>(sentYesterday))));
    if (nbVerified > 0)
    {
        _tileValue[3]->setText(QString("%1 %").arg(nbVerifiedOk * 100 / nbVerified));
        _tileSub[3]->setText(tr("in the last 30 days"));
    }
    else
    {
        _tileValue[3]->setText("-");
        _tileSub[3]->setText(_ngPost->_verifyPosts ? tr("no verified post yet") : tr("verification is off (Settings, Posts)"));
    }

    // graph: one point for 5 seconds
    QVector<double> pts(sSpeedPoints, 0.);
    QStringList labels;
    for (int i = 0; i < sSpeedPoints; ++i)
    {
        double sum = 0;
        for (int k = 0; k < 5; ++k)
            sum += _speed.at(i * 5 + k);
        pts[i] = sum / 5.;
        labels << (i == 0 ? tr("5 min ago") : (i == sSpeedPoints - 1 ? tr("now") : QString()));
    }
    _chart->setData(labels, {{QString(), pts, 0}}, [](double v) { return humanSpeed(v); });
}
