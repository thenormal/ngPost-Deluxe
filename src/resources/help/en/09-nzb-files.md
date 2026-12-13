# NZB files

An NZB file lists the articles of a post. Anyone who has it can download the post from Usenet.

## Where it is saved

The folder is set in **Settings**, category **NZB files**. The file takes the name of the post (the first file or folder).

## Using it

- Share it together with the password of the archive, if you set one.
- A download program (a newsreader) opens it and downloads the files.
- With obfuscation the NZB is the **only** way to find your post: keep a copy.

## After the post

In **Settings**, category **NZB files**, card **After the post**, the NZB can also go to other places, once the post is **complete** (after its verification, if it is on). The NZB file always stays in the folder of the NZB files.

- **Copy it in the folder**: for example the watched folder of SABnzbd or NZBGet.
- **Send it to the address**: HTTP or HTTPS (the file is sent in a form, field `file`) or FTP (it is put in the folder of the address).
- **Send it to**: a download program of the page **Servers** (SABnzbd or NZBGet), with its **Category** (empty: the one of the program).

The NZB of a post with missing Articles is **not** sent: it is sent once they are posted again. A sending that fails is tried again after 30 seconds, 2 minutes and 10 minutes, then you get a notification (*post has errors*). On the command line the same settings apply and the program waits for the sendings before it exits (`--nzb_upload_url` and `--nzb_post_cmd` follow the same rule).

## Check an NZB

On the command line, `--check` verifies that the articles of an NZB are still available on the server.

In the **History**, right click on a post and choose **Check again**: the same check, with the servers marked **use to verify** (or the enabled servers); the result goes in the column **Verified**. With several posts selected (Shift or Ctrl), right click on one of them: **Check again** checks them one after the other, with one window (*Post 3 of 20*, with **Stop**) and one summary at the end; the result of each post goes in its column **Verified**. There is no wait before asking the server: let the new posts spread on the servers before you start.

In the **History** page, the button **Check an NZB...** (or an NZB file dropped on the page) opens a window that checks any NZB, yours or not: how many articles are still there, file by file. **Quick check** asks only 200 articles spread over the post: much faster, the percentage is then an estimate.

## History

The **History** page lists your past uploads (date, name, size, speed, archive, password, groups). You can turn the history off in Settings. The password is saved in clear text. **Show passwords** shows them in the column **Password**; a post without a password shows *-* there. Double click on a password to copy it. For the posts made without an archive before 1.7.3 (their line has no password), the password is read from the NZB of the post, if the file is still there.

The **Statistics** view of this page (the switch next to **List**) turns the history into totals and charts: see [Statistics](09b-statistics.md).

The column **NZB sent** shows what happened after the post: *OK* (every place received the NZB), *failed* (a sending failed even after the last try), *not sent* (the post was not complete) or *-* (nothing to send, or an older post). Right click on a post and choose **Send the NZB again** to send the file of that line to the places chosen in Settings (it is not available if the file is gone or no place is chosen).

The column **Verified** shows the result of the [verification](07-failed-articles.md) of each post: OK, the number of articles missing, or not checked (*-* for a post that was not verified). Right click on a post for more actions: copy the password, the name or the archive name, open the NZB folder, **Post again** (its files go to Quick Post, ready to be posted), **Write the NFO file again** (next to the NZB, with the style chosen now) and **Check again**. The posts made before version 1.6 don't remember their files: Post again and Write the NFO file again are not available for them.

### Posts already in the history

Before a post starts, ngPost looks in the history for a successful post with the same NZB name and the same total size of the files. In **Quick Post** a window asks whether to post it again (**Post anyway** or **Cancel**). In **Auto Posting** and on the command line the post is skipped and a line in the log says so. To post it again anyway, use the option `--allow_repost` or turn the warning off in **Settings**, category **History and queue** (card History of the uploads). The check needs the history to be on, and it only looks at the name and the size: a renamed folder is not recognised.

## Availability of the old posts

In **Settings**, category **History and queue**, card **Availability of the old posts**, turn on **Check again from time to time that the old posts are still on the servers**. Once an hour, when nothing is being posted, ngPost checks again up to 10 posts of the History that were not checked for 7 days (can be changed), with a sample of 200 articles each (0: all of them), using the servers marked **use to verify** (else the enabled servers). The result goes in the columns **Verified** and **Last check** of the History. A post that starts to disappear, or loses more articles, is written in the log and notified if the notifications of errors are on. The check stops as soon as a post starts. **Check now** checks every post of the History at once.

It works while the window is open, or with watched folders (Docker). On the command line, `--check_old` checks the posts that are due once and exits (for a scheduled task).

## NFO file

An NFO is a small text file that describes the post: its name, the date, the files with their sizes, how it was prepared (archive and par2) and a text of yours. Turn it on in the card **NFO file** of Quick Post or Auto Posting (it is the same card: the settings are shared).

- **Write an NFO file next to the nzb**: `name.nfo` is saved in the same folder as `name.nzb`.
- **Also post the NFO file with the files**: it is uploaded with the post and appears in the NZB.
- **Include media information (MediaInfo)**: on by default. For videos and audio files the NFO lists the duration, the video (format, size, frame rate, HDR), the audio tracks (language, format, channels, bit rate) and the subtitles. At most 20 files are described (the others are counted) and the reading stops after 20 seconds. It uses the free program MediaInfo: it comes with the Windows installer and the Docker image; on Linux and macOS install the `mediainfo` package, or choose the program in Settings. Without MediaInfo the NFO simply has no media section.
- **Write the password of the archive**: off by default. In a posted NFO the password can be read by everyone who downloads the post.
- **Style** (button **Preview...**): the look of the file. **Scene** (default) has a big banner and decorated sections, **Clean** is simple and modern, **Box** puts everything in a frame, **Elegant** is centered, **Retro** uses shaded bars and **Classic** is the plain format of the older versions. The preview shows an example post and follows your choices. If the symbols look wrong in the program you open the NFO with, tick **Only ASCII characters**. On the command line: `--nfo_style name` and `--nfo_ascii`. **Show the banner with the name of the program** and **Show the name of the program** turn off, separately, the big title at the top and the name of the program (the line at the end and the line *Posted with*). Both are on by default; with both off the NFO doesn't mention the program. On the command line: `--no_nfo_banner` and `--no_nfo_credit`.
- **Text added at the end**: notes, links, anything you want to say. The same text is used for all the posts.

When the names of the files are hidden (obfuscation of the articles or of the file names), the NFO that is posted does not list any file name or media information, and the file itself gets a random name. On the command line use `--gen_nfo`, `--nfo_in_post`, `--nfo_password` and `--nfo_text file.txt`, plus `--no_nfo_media` and `--mediainfo_path path`.

## SFV check file

An SFV file is a small list with the CRC32 of each file of the post. Whoever downloads the post can use it, with a program such as QuickSFV, cksfv or the check of their downloader, to see if every file is exactly the one that was posted. It only checks: to repair, you need the par2 files.

Turn it on in **Settings > NZB files**: **Add an SFV check file to the post** (off by default).

- The file is named like the post (`name.sfv`). It lists the files that are posted (the archives if you compress), but not the par2 files and not the NFO.
- It is posted with the files, so it appears in the NZB, and a copy is saved next to the NZB.
- When the names of the files are hidden (obfuscation), it is **not** posted, because it would show them: only the copy next to the NZB is written, with the real names.
- The CRC32 are computed before the upload, after the archives and the par2 files are made. This reads the files once more, so a very big post waits a little before the upload starts (the window stays usable, and **Stop** works).

On the command line use `--gen_sfv`.
