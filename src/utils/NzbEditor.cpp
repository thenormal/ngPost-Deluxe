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

#include "NzbEditor.h"
#include <QFile>
#include <QFileInfo>
#include <QDir>
#include <QXmlStreamReader>
#include <QRegularExpression>
#include <QCoreApplication>
#include <QSaveFile>

namespace {
inline QString tr(const char *s) { return QCoreApplication::translate("NzbEditor", s); }
}

QString NzbEditor::File::name() const
{
    static const QRegularExpression quoted("\"([^\"]+)\"");
    QRegularExpressionMatch m = quoted.match(subject);
    return m.hasMatch() ? m.captured(1) : subject;
}

qint64 NzbEditor::File::bytes() const
{
    qint64 total = 0;
    for (const Segment &s : segments)
        total += s.bytes;
    return total;
}

QString NzbEditor::File::key() const
{
    QString k = name();
    for (const Segment &s : segments)
        k += QChar('\n') + s.id;
    return k;
}

QString NzbEditor::File::sizeKey() const
{
    return QString("%1\n%2\n%3").arg(name()).arg(segments.size()).arg(bytes());
}

QString NzbEditor::Nzb::meta_(const QString &type) const
{
    for (const auto &m : meta)
        if (m.first == type)
            return m.second;
    return QString();
}

void NzbEditor::Nzb::setMeta(const QString &type, const QString &value)
{
    for (int i = 0; i < meta.size(); ++i)
    {
        if (meta[i].first != type)
            continue;
        if (value.isEmpty())
            meta.removeAt(i);
        else
            meta[i].second = value;
        return;
    }
    if (!value.isEmpty())
        meta << qMakePair(type, value);
}

int NzbEditor::Nzb::nbArticles() const
{
    int n = 0;
    for (const File &f : files)
        n += f.segments.size();
    return n;
}

qint64 NzbEditor::Nzb::bytes() const
{
    qint64 n = 0;
    for (const File &f : files)
        n += f.bytes();
    return n;
}

QStringList NzbEditor::Nzb::groups() const
{
    QStringList all;
    for (const File &f : files)
        for (const QString &g : f.groups)
            if (!all.contains(g))
                all << g;
    return all;
}

bool NzbEditor::read(const QString &path, Nzb &nzb, QString &error)
{
    nzb = Nzb();
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
    {
        error = tr("Can't open the nzb file %1").arg(path);
        return false;
    }
    QXmlStreamReader xml(&file);
    while (!xml.atEnd())
    {
        if (xml.readNext() != QXmlStreamReader::StartElement)
            continue;
        const QStringRef tag = xml.name();
        if (tag == QLatin1String("meta"))
        {
            const QString type = xml.attributes().value("type").toString();
            nzb.meta << qMakePair(type, xml.readElementText());
        }
        else if (tag == QLatin1String("file"))
        {
            File f;
            f.poster  = xml.attributes().value("poster").toString();
            f.date    = xml.attributes().value("date").toString();
            f.subject = xml.attributes().value("subject").toString();
            while (!xml.atEnd())
            {
                const QXmlStreamReader::TokenType type = xml.readNext();
                if (type == QXmlStreamReader::EndElement && xml.name() == QLatin1String("file"))
                    break;
                if (type != QXmlStreamReader::StartElement)
                    continue;
                if (xml.name() == QLatin1String("group"))
                {
                    const QString g = xml.readElementText().trimmed();
                    if (!g.isEmpty())
                        f.groups << g;
                }
                else if (xml.name() == QLatin1String("segment"))
                {
                    Segment s;
                    s.bytes  = xml.attributes().value("bytes").toLongLong();
                    s.number = xml.attributes().value("number").toInt();
                    s.id     = xml.readElementText().trimmed();
                    if (!s.id.isEmpty())
                        f.segments << s;
                }
            }
            nzb.files << f;
        }
    }
    if (xml.hasError())
    {
        error = tr("The nzb file can't be read: %1 (line %2)").arg(xml.errorString()).arg(xml.lineNumber());
        return false;
    }
    if (nzb.files.isEmpty())
    {
        error = tr("There is no file in this nzb");
        return false;
    }
    return true;
}

QString NzbEditor::escapeXml(const QString &text)
{
    QString out;
    out.reserve(text.size());
    for (const QChar c : text)
    {
        switch (c.unicode())
        {
        case '&':  out += "&amp;";  break;
        case '<':  out += "&lt;";   break;
        case '>':  out += "&gt;";   break;
        case '"':  out += "&quot;"; break;
        case '\'': out += "&apos;"; break;
        default:   out += c;
        }
    }
    return out;
}

bool NzbEditor::write(const Nzb &nzb, const QString &path, QString &error)
{
    static const QRegularExpression numbering("^\\[(\\d+)/(\\d+)\\]");
    const int nbFiles = nzb.files.size();
    const int padding = QString::number(nbFiles).size();
    const QString tab = "  ";

    QString out;
    out += "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
           "<!DOCTYPE nzb PUBLIC \"-//newzBin//DTD NZB 1.1//EN\" \"http://www.newzbin.com/DTD/nzb/nzb-1.1.dtd\">\n"
           "<nzb xmlns=\"http://www.newzbin.com/DTD/2003/nzb\">\n";
    if (!nzb.meta.isEmpty())
    {
        out += tab + "<head>\n";
        for (const auto &m : nzb.meta)
            out += tab + tab + "<meta type=\"" + escapeXml(m.first) + "\">" + escapeXml(m.second) + "</meta>\n";
        out += tab + "</head>\n\n";
    }
    for (int i = 0; i < nbFiles; ++i)
    {
        const File &f = nzb.files[i];
        QString subject = f.subject;
        if (numbering.match(subject).hasMatch())
            subject.replace(numbering, QString("[%1/%2]").arg(i + 1, padding, 10, QChar('0')).arg(nbFiles));
        out += tab + "<file poster=\"" + escapeXml(f.poster) + "\" date=\"" + f.date + "\" subject=\"" + escapeXml(subject) + "\">\n";
        out += tab + tab + "<groups>\n";
        for (const QString &g : f.groups)
            out += tab + tab + tab + "<group>" + escapeXml(g) + "</group>\n";
        out += tab + tab + "</groups>\n";
        out += tab + tab + "<segments>\n";
        for (const Segment &s : f.segments)
            out += tab + tab + tab + "<segment bytes=\"" + QString::number(s.bytes) + "\" number=\"" + QString::number(s.number)
                   + "\">" + escapeXml(s.id) + "</segment>\n";
        out += tab + tab + "</segments>\n";
        out += tab + "</file>\n";
    }
    out += "</nzb>\n";

    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly))
    {
        error = tr("Can't create the file %1").arg(path);
        return false;
    }
    file.write(out.toUtf8());
    if (!file.commit())
    {
        error = tr("Can't write the file %1").arg(path);
        return false;
    }
    return true;
}

NzbEditor::Nzb NzbEditor::merge(const QList<Nzb> &nzbs)
{
    Nzb merged;
    for (const Nzb &n : nzbs)
    {
        if (merged.meta.isEmpty())
            merged.meta = n.meta;
        merged.files += n.files;
    }
    return merged;
}

QList<NzbEditor::Nzb> NzbEditor::split(const Nzb &nzb, const SplitOptions &opt)
{
    QList<QList<File>> parts;
    QList<File> current;
    qint64 currentBytes = 0;
    for (const File &f : nzb.files)
    {
        const bool full = !current.isEmpty()
                          && ((opt.maxFiles > 0 && current.size() >= opt.maxFiles)
                              || (opt.maxBytes > 0 && currentBytes + f.bytes() > opt.maxBytes));
        if (full)
        {
            parts << current;
            current.clear();
            currentBytes = 0;
        }
        current << f;
        currentBytes += f.bytes();
    }
    if (!current.isEmpty())
        parts << current;

    QList<Nzb> result;
    const QString title = nzb.title();
    for (int i = 0; i < parts.size(); ++i)
    {
        Nzb part;
        part.meta  = nzb.meta;
        part.files = parts[i];
        if (parts.size() > 1 && !title.isEmpty())
            part.setMeta("title", QString("%1 (part %2/%3)").arg(title).arg(i + 1).arg(parts.size()));
        result << part;
    }
    return result;
}

QList<QList<int>> NzbEditor::duplicates(const Nzb &nzb, DuplicateMode mode)
{
    QMap<QString, QList<int>> byKey;
    QStringList order;
    for (int i = 0; i < nzb.files.size(); ++i)
    {
        const QString k = mode == DuplicateMode::Identical ? nzb.files[i].key() : nzb.files[i].sizeKey();
        if (!byKey.contains(k))
            order << k;
        byKey[k] << i;
    }
    QList<QList<int>> groups;
    for (const QString &k : order)
        if (byKey[k].size() > 1)
            groups << byKey[k];
    return groups;
}

NzbEditor::Nzb NzbEditor::removeFiles(const Nzb &nzb, const QSet<int> &indexes)
{
    Nzb out;
    out.meta = nzb.meta;
    for (int i = 0; i < nzb.files.size(); ++i)
        if (!indexes.contains(i))
            out.files << nzb.files[i];
    return out;
}

QString NzbEditor::freePath(const QString &base, const QString &suffix)
{
    const QFileInfo info(base);
    const QString stem = info.dir().filePath(info.completeBaseName() + suffix);
    QString path = stem + ".nzb";
    for (int n = 2; QFileInfo::exists(path); ++n)
        path = stem + QString("_%1.nzb").arg(n);
    return path;
}
