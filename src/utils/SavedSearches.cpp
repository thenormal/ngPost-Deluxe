#include "SavedSearches.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSaveFile>
#include <QSet>

QJsonObject SavedSearches::Search::toJson() const
{
    QJsonObject o;
    o.insert("id", id);
    o.insert("name", name);
    o.insert("indexer", indexer);
    o.insert("query", query);
    o.insert("category", category);
    QJsonObject f;
    f.insert("min_size", static_cast<double>(filters.minSize));
    f.insert("max_size", static_cast<double>(filters.maxSize));
    f.insert("max_age_days", filters.maxAgeDays);
    f.insert("group", filters.group);
    f.insert("min_files", filters.minFiles);
    o.insert("filters", f);
    o.insert("seen", QJsonArray::fromStringList(seen));
    o.insert("new", QJsonArray::fromStringList(fresh));
    if (lastCheck.isValid())
        o.insert("last_check", lastCheck.toUTC().toString(Qt::ISODate));
    if (!lastError.isEmpty())
        o.insert("last_error", lastError);
    return o;
}

static QStringList toStrings(const QJsonValue &v)
{
    QStringList list;
    for (const QJsonValue &x : v.toArray())
        if (!x.toString().isEmpty())
            list << x.toString();
    return list;
}

SavedSearches::Search SavedSearches::Search::fromJson(const QJsonObject &o)
{
    Search s;
    s.id       = o.value("id").toInt();
    s.name     = o.value("name").toString();
    s.indexer  = o.value("indexer").toString();
    s.query    = o.value("query").toString();
    s.category = o.value("category").toInt();
    const QJsonObject f = o.value("filters").toObject();
    s.filters.minSize    = static_cast<qint64>(f.value("min_size").toDouble());
    s.filters.maxSize    = static_cast<qint64>(f.value("max_size").toDouble());
    s.filters.maxAgeDays = f.value("max_age_days").toInt();
    s.filters.group      = f.value("group").toString();
    s.filters.minFiles   = f.value("min_files").toInt();
    s.seen  = toStrings(o.value("seen"));
    s.fresh = toStrings(o.value("new"));
    s.lastCheck = QDateTime::fromString(o.value("last_check").toString(), Qt::ISODate);
    if (s.lastCheck.isValid())
        s.lastCheck = s.lastCheck.toUTC();
    s.lastError = o.value("last_error").toString();
    return s;
}

SavedSearches::SavedSearches(QObject *parent) :
    QObject(parent), _client(new NewznabClient(this))
{
    connect(_client, &NewznabClient::searchDone, this, &SavedSearches::_onSearchDone);
    connect(&_timer, &QTimer::timeout, this, [this](){
        _timer.setInterval(60 * 1000);   // then every minute: is a search due?
        checkDue();
    });
}

void SavedSearches::setFile(const QString &path)
{
    _file = path;
    _searches.clear();
    _hours = sDefaultHours;
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly))
        return;
    const QJsonObject root = QJsonDocument::fromJson(f.readAll()).object();
    if (root.contains("every_hours"))
        _hours = qBound(1, root.value("every_hours").toInt(sDefaultHours), 24);
    for (const QJsonValue &v : root.value("searches").toArray())
    {
        Search s = Search::fromJson(v.toObject());
        if (s.id <= 0 || indexOf(s.id) >= 0)
            s.id = _nextId;
        _nextId = qMax(_nextId, s.id + 1);
        _searches << s;
    }
}

bool SavedSearches::save() const
{
    if (_file.isEmpty())
        return false;
    QJsonArray list;
    for (const Search &s : _searches)
        list << s.toJson();
    QJsonObject root;
    root.insert("every_hours", _hours);
    root.insert("searches", list);
    QSaveFile f(_file);
    if (!f.open(QIODevice::WriteOnly))
        return false;
    f.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    return f.commit();
}

void SavedSearches::setIndexers(const QList<Newznab::Indexer> &enabled)
{
    _indexers = enabled;
}

void SavedSearches::setHours(int hours)
{
    hours = qBound(1, hours, 24);
    if (hours == _hours)
        return;
    _hours = hours;
    save();
    emit changed();
}

int SavedSearches::indexOf(int id) const
{
    for (int i = 0; i < _searches.size(); ++i)
        if (_searches.at(i).id == id)
            return i;
    return -1;
}

int SavedSearches::totalFresh() const
{
    int n = 0;
    for (const Search &s : _searches)
        n += s.fresh.size();
    return n;
}

QStringList SavedSearches::addNew(Search &search, const QList<Newznab::Result> &results, const QDateTime &now)
{
    QSet<QString> known;
    for (const QString &k : search.seen)
        known.insert(k);
    QStringList added;
    for (const Newznab::Result &r : results)
    {
        if (!search.filters.matches(r, now))
            continue;
        const QString key = Newznab::postKey(r);
        if (key.isEmpty() || known.contains(key))
            continue;
        known.insert(key);
        added << key;
    }
    search.seen << added;
    if (search.seen.size() > sMaxSeen)
        search.seen = search.seen.mid(search.seen.size() - sMaxSeen);
    search.fresh << added;
    return added;
}

int SavedSearches::add(Search search, const QList<Newznab::Result> &shown)
{
    search.id = _nextId++;
    search.fresh.clear();
    search.seen.clear();
    addNew(search, shown);
    search.fresh.clear();                   // the posts shown when it is saved are not new
    search.lastCheck = QDateTime::currentDateTimeUtc();
    search.lastError.clear();
    if (search.name.trimmed().isEmpty())
        search.name = search.query.trimmed().isEmpty() ? tr("Search %1").arg(search.id) : search.query.trimmed();
    _searches << search;
    save();
    emit changed();
    return search.id;
}

void SavedSearches::remove(int id)
{
    const int i = indexOf(id);
    if (i < 0)
        return;
    _searches.removeAt(i);
    for (int j = _jobs.size() - 1; j >= 0; --j)
        if (_jobs.at(j).searchId == id)
            _jobs.removeAt(j);
    _jobsLeft.remove(id);
    save();
    emit changed();
}

void SavedSearches::rename(int id, const QString &name)
{
    const int i = indexOf(id);
    if (i < 0 || name.trimmed().isEmpty() || _searches.at(i).name == name.trimmed())
        return;
    _searches[i].name = name.trimmed();
    save();
    emit changed();
}

void SavedSearches::markSeen(int id, const QList<Newznab::Result> &shown)
{
    const int i = indexOf(id);
    if (i < 0)
        return;
    Search &s = _searches[i];
    addNew(s, shown);
    s.fresh.clear();
    save();
    emit changed();
}

void SavedSearches::start()
{
    _timer.start(2 * 60 * 1000);    // not at once when the program opens
}

void SavedSearches::checkNow(int id)
{
    for (const Search &s : _searches)
        if (id < 0 || s.id == id)
            _queue(s);
    _runNext();
    emit changed();
}

void SavedSearches::checkDue(const QDateTime &now)
{
    bool any = false;
    for (const Search &s : _searches)
        if (!s.lastCheck.isValid() || s.lastCheck.secsTo(now) >= static_cast<qint64>(_hours) * 3600)
        {
            _queue(s);
            any = true;
        }
    if (any)
    {
        _runNext();
        emit changed();
    }
}

void SavedSearches::_queue(const Search &search)
{
    if (_jobsLeft.value(search.id) > 0)
        return; // already being checked
    QList<Newznab::Indexer> list;
    for (const Newznab::Indexer &idx : _indexers)
        if (search.indexer.isEmpty() || idx.displayName() == search.indexer)
            list << idx;
    _foundNow.insert(search.id, 0);
    _errorsNow.remove(search.id);
    if (list.isEmpty())
    {
        _errorsNow.insert(search.id, search.indexer.isEmpty() ? tr("No indexer is enabled.")
                                                              : tr("The indexer %1 is not enabled anymore.").arg(search.indexer));
        _finishSearch(search.id);
        return;
    }
    _jobsLeft.insert(search.id, list.size());
    for (const Newznab::Indexer &idx : list)
    {
        Job job;
        job.searchId = search.id;
        job.indexer  = idx;
        _jobs << job;
    }
}

void SavedSearches::_runNext()
{
    if (_running.searchId || _jobs.isEmpty())
        return;
    _running = _jobs.takeFirst();
    const int i = indexOf(_running.searchId);
    if (i < 0)
    {   // removed in the meantime
        _running = Job();
        _runNext();
        return;
    }
    const Search &s = _searches.at(i);
    _client->search(_running.indexer, s.query, s.category, 0, s.filters);
}

void SavedSearches::_onSearchDone(const Newznab::Page &page)
{
    const int id = _running.searchId;
    _running = Job();
    const int i = indexOf(id);
    if (id && i >= 0)
    {
        if (!page.error.isEmpty())
        {
            const QString err = QString("%1: %2").arg(page.indexer, page.error);
            _errorsNow[id] = _errorsNow.value(id).isEmpty() ? err : _errorsNow.value(id) + " / " + err;
        }
        else
            _foundNow[id] += addNew(_searches[i], page.results).size();
    }
    if (id)
    {
        const int left = _jobsLeft.value(id) - 1;
        if (left <= 0)
        {
            _jobsLeft.remove(id);
            _finishSearch(id);
        }
        else
            _jobsLeft.insert(id, left);
    }
    _runNext();
}

void SavedSearches::_finishSearch(int id)
{
    const int i = indexOf(id);
    const int nbNew = _foundNow.take(id);
    const QString error = _errorsNow.take(id);
    if (i < 0)
        return;
    Search &s = _searches[i];
    s.lastCheck = QDateTime::currentDateTimeUtc();
    s.lastError = error;
    save();
    emit changed();
    if (nbNew > 0)
        emit found(id, s.name, nbNew);
}
