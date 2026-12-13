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

#ifndef NZBPASSWORD_H
#define NZBPASSWORD_H

#include <QString>

//! The password of a post is written in the head of its NZB (<meta type="password">).
//! The History reads it there for the posts that have none in their line (posts without archive made before 1.7.3).
namespace NzbPassword
{
//! the password written in the head of the NZB, empty if there is none or if the file can't be read.
//! Only the beginning of the file is read (the head is before the first <file>): it is quick even for a big NZB.
QString read(const QString &nzbPath);
}

#endif // NZBPASSWORD_H
