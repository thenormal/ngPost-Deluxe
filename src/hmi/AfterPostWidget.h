#ifndef AFTERPOSTWIDGET_H
#define AFTERPOSTWIDGET_H

#include <QWidget>

class NgPost;
class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;

/*!
 * \brief Settings > NZB files, card "After the post": where the NZB file goes once a post is complete
 * (a folder, an address, SABnzbd or NZBGet). The values are those of NgPost (keys nzb_copy, nzb_upload, nzb_send...).
 */
class AfterPostWidget : public QWidget
{
    Q_OBJECT

public:
    explicit AfterPostWidget(NgPost *ngPost, QWidget *parent = nullptr);

    //! reads the values of NgPost (called by MainWindow::init, once NgPost is there: not in the constructor)
    void load(NgPost *ngPost);
    void reloadPrograms(); //!< the download programs of the page Servers changed
    void retranslate();

    //! one line for the summary of Guided Post ("The NZB will also be sent to: ..."), empty: nowhere
    static QString describe(NgPost *ngPost);

signals:
    void changed();

private:
    void _update();      //!< enabled fields
    void _urlEdited();

    NgPost      *_ngPost;
    bool         _loading = false;
    bool         _loaded  = false; //!< load() was called: the values of NgPost can be read
    QLabel      *_intro, *_hint, *_urlError, *_catLbl;
    QCheckBox   *_copyCB, *_uploadCB, *_sendCB;
    QLineEdit   *_folderEdit, *_urlEdit, *_catEdit;
    QPushButton *_folderButton;
    QComboBox   *_programCB;
};

#endif // AFTERPOSTWIDGET_H
