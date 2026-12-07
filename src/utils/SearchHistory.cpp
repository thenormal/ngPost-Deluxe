#include "SearchHistory.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>

void SearchHistory::setFile(const QString &path)
{
    _path = path;
    _queries.clear();
    _load();
}

bool SearchHistory::add(const QString &query)
{
    const QString q = query.simplified();
    if (q.isEmpty())
        return false;
    if (!_queries.isEmpty() && _queries.first() == q)
        return false;
    for (int i = _queries.size() - 1; i >= 0; --i)
        if (_queries.at(i).compare(q, Qt::CaseInsensitive) == 0)
            _queries.removeAt(i);
    _queries.prepend(q);
    while (_queries.size() > sMax)
        _queries.removeLast();
    _save();
    return true;
}

void SearchHistory::clear()
{
    _queries.clear();
    if (!_path.isEmpty())
        QFile::remove(_path);
}

void SearchHistory::_load()
{
    if (_path.isEmpty())
        return;
    QFile f(_path);
    if (!f.open(QIODevice::ReadOnly))
        return;
    const QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
    for (const QJsonValue &v : doc.object().value("queries").toArray())
    {
        const QString q = v.toString().simplified();
        if (!q.isEmpty() && !_queries.contains(q, Qt::CaseInsensitive) && _queries.size() < sMax)
            _queries << q;
    }
}

bool SearchHistory::_save() const
{
    if (_path.isEmpty())
        return true;
    QSaveFile f(_path);
    if (!f.open(QIODevice::WriteOnly))
        return false;
    QJsonObject o;
    o.insert("queries", QJsonArray::fromStringList(_queries));
    f.write(QJsonDocument(o).toJson(QJsonDocument::Indented));
    return f.commit();
}
