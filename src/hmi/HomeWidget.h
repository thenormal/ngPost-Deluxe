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

#ifndef HOMEWIDGET_H
#define HOMEWIDGET_H

#include <QWidget>
#include <QVector>
#include <QList>
#include "hmi/HistoryWidget.h"

class NgPost;
class QLabel;
class QFrame;
class QPushButton;
class QProgressBar;
class QTimer;
class QVBoxLayout;
class ChartWidget;

//! page Home: the numbers of the day, the speed of the last minutes, the notices (Articles that are missing) and the posts
class HomeWidget : public QWidget
{
    Q_OBJECT

public:
    explicit HomeWidget(NgPost *ngPost, QWidget *parent = nullptr);

    void retranslate();
    void reloadHistory();   //!< reads the history file again and shows it
    void refresh();         //!< shows the posts of the session and the speed
    void setGuide(bool hasServer, bool hasGroups);  //!< first start guide: shown until a server and a newsgroup are set
    void refreshColors();   //!< the theme changed
    void setWhatsNew(const QString &version);   //!< shows the notice "new in version ..." (empty: hides it)

signals:
    void newPostRequested();
    void checkNzbRequested();
    void showPostsRequested();
    void showHistoryRequested();
    void checkAgainRequested(const HistoryWidget::Entry &entry);
    void postAgainRequested(const QStringList &paths);
    void addServerRequested();      //!< first start guide, step 1
    void addGroupRequested();       //!< first start guide, step 2
    void importRequested();         //!< first start guide: import a configuration
    void whatsNewRequested();       //!< the notice of the new version: open the page What's new
    void whatsNewClosed();          //!< the notice of the new version was closed

protected:
    void showEvent(QShowEvent *event) override;

private:
    struct RunRow {
        int           id = -1;
        QLabel       *name = nullptr, *chip = nullptr, *info = nullptr;
        QProgressBar *bar = nullptr;
    };

    void _sampleSpeed();
    void _showAlerts();
    void _showRecent();
    void _showRunning(bool rebuild);
    void _clear(QVBoxLayout *layout);
    QLabel *_chip(const QString &text, const QColor &color, QWidget *parent) const;
    QColor _color(int role) const;   //!< 0 accent, 1 ok, 2 error, 3 warning, 4 muted
    static QString _verifiedChip(const HistoryWidget::Entry &e, int *role);

    NgPost      *_ngPost;
    QList<HistoryWidget::Entry> _history;    //!< oldest first, as written in the file

    QLabel      *_title, *_subtitle;
    QPushButton *_checkNzbButton, *_newPostButton;
    QWidget     *_dashboard = nullptr;       //!< the numbers, the graph and the lists
    QFrame      *_news = nullptr;            //!< notice of a new version
    QLabel      *_newsText = nullptr;
    QPushButton *_newsButton = nullptr, *_newsClose = nullptr;
    QString      _newsVersion;
    QFrame      *_guide = nullptr;           //!< the first start guide
    QLabel      *_guideTitle = nullptr, *_guideText = nullptr, *_stepMark[3], *_stepTitle[3], *_stepHint[3];
    QPushButton *_stepButton[3], *_importButton = nullptr;
    bool         _hasServer = true, _hasGroups = true;
    QLabel      *_tileValue[4], *_tileLabel[4], *_tileSub[4];
    QLabel      *_speedTitle, *_speedHint, *_alertsTitle, *_runningTitle, *_recentTitle;
    QPushButton *_postsLink, *_historyLink;
    ChartWidget *_chart;
    QVBoxLayout *_alertsLayout, *_runningLayout, *_recentLayout;
    QList<RunRow> _rows;
    QString      _runningSig;

    QTimer      *_timer;                     //!< every second: speed samples, and the page when it is shown
    QVector<double> _speed;                  //!< total upload speed, one value per second, the last 5 minutes (oldest first)
    int          _tick = 0;
};

#endif // HOMEWIDGET_H
