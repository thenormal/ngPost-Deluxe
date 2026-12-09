# Quick Post

Quick Post prepares one post: the files and folders of the list become one release. When you press **Post Files**, the post goes to the page **Posts** and Quick Post is empty again, ready for the next release.

## Steps

1. Add files and folders with **Select Files** or by dragging them in.
2. Choose the options (below).
3. Press **Post Files**.

## Options

- **Compress**: puts the files in a RAR or 7z archive before posting. You can split it in volumes.
- **Password**: the archive can have a password, fixed or generated at random. The password is saved with the post (for example in the NZB meta data and in the History).
- **Random name**: gives the archive a random name.
- **par2**: creates recovery files. Set the redundancy in percent: more redundancy lets the downloader repair more missing articles, but uploads more data.
- **Obfuscation**: hides the subjects of the articles. Without the NZB file nobody can find your post, not even you.

## Checks and summary

Under the cards a line tells you what is going to be posted: the number of items, their size and, with compression or par2, about how much is uploaded. The upload time appears after the first post of the session, from the real speed of that upload (before it, ngPost does not guess).

The link **Preview**, at the bottom left, opens a window with more detail when you ask for it: about how many archives (volumes), the size of the par2 files, the number of Articles, the temporary space needed compared with the free space, and the upload time. The time is the upload only: compression and par2 take more. If nothing was posted yet in this session, the speed of the last posts of the History is used. Nothing is posted.

When you press **Post Files**, ngPost checks the post first. If something is wrong a window explains it in plain words, with a button that fixes it:

- **Errors** (the post can't start): no enabled server, no valid newsgroup, folders without compression, rar / 7z or par2 program not found, a password turned on but empty, an NZB folder that is not writable.
- **Warnings** (you can choose **Post anyway**): the temporary folder is missing or may be too small, MediaInfo is not found for the media information of the NFO.

After a fix the checks run again, so a new problem shows up at once instead of in the middle of the post. Auto Posting does not have this window yet.

## Name, newsgroups and servers

The **NZB** card has three more rows. Empty, each one uses what is set in the Settings.

- **Name**: a template for the name of the post (the NZB file and, without random name, the archive): `{name}` is the name of the file or folder, `{date}` the date (2026-11-23), `{time}` the time (15-04) and `{n}` a number that grows by one at each post. Example: `{name} [{date}]`.
- **Newsgroups**: the groups of this post, with the favorites (see [Newsgroups](03-newsgroups.md)).
- **Servers**: all the enabled servers (default) or only the ones you check in the menu. A post keeps its servers in the queue, also after a restart.

These rows are remembered when the program is closed.

## Profiles

The **Profile** menu above the cards sets all the options at once.

- **Recommended**: compression, random name and password, par2 with 10 % redundancy. It is the choice of a new installation.
- **Fast**: no compression, no random name or password, no par2. For files that are already compressed, or for a quick test. If an Article is missing there is nothing to repair it.
- **Maximum protection**: like Recommended, but par2 with 20 % redundancy. For posts that must last. It takes more time and more space.
- **Hidden name, no password**: compression and random name, par2 10 %, but no password.
- **Keep the archives**: like Recommended, but the archives stay on the disk after the post, to post again or to check without compressing again. It uses more disk space.
- **Custom**: shown when you change an option by hand.
- **Your own profiles**: set the options, press **Save as profile...** and give it a name. **Delete** removes the chosen profile. The profiles are saved in the configuration file (key `profile`) and are the same in Quick Post and Auto Posting.

The **NFO file** card (see [NZB files](09-nzb-files.md)) is shared too: Quick Post and Auto Posting show the same settings.

When you save a profile you can also save the name template, the newsgroups, the servers and the NZB folder (check what you want in the window). A part that is not saved is not changed when you choose the profile. Move the mouse on a profile of the menu to see what it contains.

## After Post Files

The post goes to the queue and the program shows the page **Posts**, where you follow its progress and its log. Quick Post keeps your options and makes a new random name and password, so you can prepare the next release at once. With **Add paused** checked, the post waits in the queue until you resume it.

See also [Progress and log](06-progress-and-log.md).
