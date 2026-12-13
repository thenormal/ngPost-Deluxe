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

#include "NzbPassword.h"

#include <QFile>
#include <QRegularExpression>

QString NzbPassword::read(const QString &nzbPath)
{
    QFile file(nzbPath);
    if (nzbPath.isEmpty() || !file.open(QIODevice::ReadOnly))
        return QString();

    // the head is before the first <file>: no need to read more than the beginning
    QString head = QString::fromUtf8(file.read(16 * 1024));
    const int firstFile = head.indexOf("<file");
    if (firstFile >= 0)
        head.truncate(firstFile);

    static const QRegularExpression re("<meta\\s+type\\s*=\\s*[\"']password[\"']\\s*>(.*?)</meta>",
                                       QRegularExpression::DotMatchesEverythingOption
                                       | QRegularExpression::CaseInsensitiveOption);
    const QRegularExpressionMatch m = re.match(head);
    if (!m.hasMatch())
        return QString();
    // written as it is by ngPost; the NZB of other programs (or a later ngPost) may have the XML characters escaped
    QString pass = m.captured(1);
    pass.replace("&lt;", "<").replace("&gt;", ">").replace("&quot;", "\"").replace("&apos;", "'").replace("&amp;", "&");
    return pass;
}
