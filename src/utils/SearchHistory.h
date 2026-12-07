#ifndef SEARCHHISTORY_H
#define SEARCHHISTORY_H

#include <QString>
#include <QStringList>

/*!
 * \brief The last texts searched in the page Search (suggested while typing).
 *
 * The 50 last searches, the newest first, the same text (without case, extra spaces) only once.
 * Kept in a small json file next to the configuration (ngPost_search_history.json): never exported with the settings.
 */
class SearchHistory
{
public:
    static constexpr int sMax = 50;

    //! file of the history (read at once); an empty path: kept only in memory
    void setFile(const QString &path);

    const QStringList &queries() const { return _queries; }

    //! puts the text first (a text already there is moved, not doubled); false if empty or unchanged
    bool add(const QString &query);

    //! forgets everything (the file is removed)
    void clear();

private:
    void _load();
    bool _save() const;

    QString     _path;
    QStringList _queries;
};

#endif // SEARCHHISTORY_H
