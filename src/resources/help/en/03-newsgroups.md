# Newsgroups

The newsgroups are the places on Usenet where your articles are posted. They are set in **Settings**, category **Posts**, card **Newsgroups**.

## The groups box

Each newsgroup is a small "chip":

- Type a name and press **Enter**, **Tab**, comma or space to add it.
- While you type, a short list of common groups is suggested.
- Click the **×** on a chip, or press **Backspace** in the empty box, to remove it.
- A name that is not valid (for example without a dot) is shown in red.

A valid name has lowercase letters, digits, `+`, `_` or `-`, separated by dots, for example `alt.binaries.test`.

## Search on the server

While you type in a groups box, after at least 3 letters and a short pause, ngPost asks your **first active server** (not a backup one) only for the groups that contain what you typed (`LIST ACTIVE *text*`). The whole list of the server is never downloaded. The groups found (50 at most) are added to the suggestions, next to the favorites and the usual groups. Only the letters and signs of a group name are sent.

If the server does not allow the command, a message says so once and that server is not asked again until the program restarts. After a connection or login error it is not asked again for a minute. The other suggestions keep working.

## Favorites

Click the star of a chip to make the group a favorite (click it again to remove it). The favorites come first in the suggestions, in every groups box. The star button on the right of the box lists them: click one to add it to the box or to remove it. They are saved in the configuration file (key `favorite_groups`).

## The groups of one post

Quick Post and Auto Posting have their own **Newsgroups** box. Empty, it shows the groups of the Settings, and those are used. Fill it to post in other groups without changing the Settings; a profile can keep these groups. The menu "Where the posts go" of the Settings applies to them too.

## Checks before posting

ngPost does not start a post if there is no newsgroup, or if one of them is not valid. The message tells you to fix them in Settings.

## Where the posts go

When you have several groups, the menu next to the box chooses where each article goes:

- **All the groups in every post** (the default): every article is posted in all the groups.
- **One random group for each post**: each post goes to one group of the list, chosen at random.
- **One random group for each file**: each file goes to one random group. This needs the option **Obfuscate Articles** (in Privacy).

Use a test group such as `alt.binaries.test` while you learn. Use the groups your provider and the community expect for real posts.
