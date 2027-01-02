# Roadmap

This is a working plan, not a promise: there are no release dates, and what is listed in the versions not released yet may change, move or never happen. Releases are numbered with two numbers (1.2, 1.3...). What each released version changed is in the [changelog](CHANGELOG.md).

Your opinion counts: if an idea matters to you (or something is missing), say it in the [issues](https://github.com/thenormal/ngPost-Deluxe/issues).

Legend: **Done**, **In progress**, **Not started**.

## Released

| Version | Theme |
|---|---|
| 1.7.4 | Small fixes: Check again on several posts of the History, password of the old posts, NZB password with special characters |
| 1.7.3 | Small fixes: Auto Posting with a long list (600 files), progress of the verification, passwords in the History, Poster field |
| 1.7.2 | Small fixes: the quick search (Ctrl+K) searches the whole History and says when results are not shown |
| 1.7.1 | Small fixes: the numbers of the speed graph are no longer cut on 4K screens; only one ngPost at a time (a second start shows the running window) |
| 1.7 | New look, Search and NZB: Home page, Search on Usenet with indexers, send to SABnzbd/NZBGet, NZB tools, SFV, preview before posting, more profiles |
| 1.6.3 | Fix release: the RAR password was ignored by RAR 7.10 and newer; a RAR archive without the password is never posted |
| 1.6.2 | Progress of the check of an NZB: numbers, time left, waiting for the server |
| 1.6.1 | Fix release: crash when the window is closed (macOS) |
| 1.6 | Verification and resume: verification of the posts, a post continues where it stopped, backup servers, check of the old posts, speed test, much faster encoding |
| 1.5 | One list and profiles: page Posts, complete profiles, NFO file in six styles, more notifications, export and import of the settings |
| 1.4 | Guided and informed: Guided Post, statistics, speed limit, more history data |
| 1.3 | Easier to use: Auto Posting redesigned, profiles, checks before posting, notifications, Help in 8 languages |
| 1.2 | Reliability: tests, retry of failed Articles, persistent queue, colored log, Help section |

Details of each version: [CHANGELOG.md](CHANGELOG.md).

## Version 1.8 - Automation and web panel (not started)

- **Web panel for Docker and NAS**: queue, progress, history and pause from a browser (access with password, local network only by default), with a **REST API, a health check and metrics** (for Grafana, Uptime Kuma and similar)
- **VPN guard** and **SOCKS5 proxy in the Settings** (it exists today only in the configuration file and on the command line): a test button, and if the proxy or the VPN drops the posts stop instead of connecting directly (the real kill-switch stays in the firewall or in the VPN application)
- **Schedule**: post only at some hours or days, with a speed limit by **time slots** (for example full speed at night, limited during the day) and a limit for each server or each post
- **Pause by itself** when the computer runs on battery or when chosen programs are running (games, video calls), and start again after
- **Rules for each folder** in Auto Posting: another profile or newsgroups for each folder or extension, wait until the file is complete
- **Command before the post** (next to NZB_POST_CMD, which runs after) and **JSON output** on the command line, for scripts and Docker
- **Temporary files in RAM**: easier on Windows, and chosen automatically when there is room
- **Resume all and selection of several posts** in the list Posts: **Resume all** starts all the waiting posts that were paused (added with "Add paused" in Quick Post or Auto Posting, or paused by hand), and the selection of several posts resumes (or pauses) only some of them; the posts still go one at a time, in the order of the queue and respecting the priorities
- **Full backup and restore** in one file (zip `.ngpostbackup`): settings, profiles, servers, saved searches and their history, the history of the posts and the statistics, with a file that says the version of the program and the date; to move to another computer, to reinstall or to start in Docker. Restore in two ways: complete on a new installation, or merging the history with the existing one without duplicates; the old configuration is always kept as `.before-import`. The passwords (history and servers) are an option, off by default with a clear warning; the encryption with a password chosen by the user comes with the encrypted history of 2.0. The folders of the computer (downloads, temporary files) are not saved and go back to the default values. Button "Backup / Restore" in the Settings and `--backup` and `--restore` on the command line (for Docker)
- **Post a folder without an archive**: the files of a folder (also in the subfolders) are posted one by one in the same release, without RAR or 7z; the par2 are made with ParPar, which keeps the paths. Today a folder needs an archive, because on Usenet there are no folders (idea from a user of the forum)
- **Verification: missing Articles for each file**: after the verification, the log and the post show in which files the missing Articles are (for example 3 in a RAR volume, 9 in a par2 file), not only the total (idea from a user of the forum)
- **Warning when par2cmdline is used on a 64 bit Windows**: in the checks before posting, a message in plain words that ParPar is much faster, with a one-click fix (use the ParPar shipped with the program, or remove a `PAR2_PATH` line that points to an old par2.exe) (idea from a user of the forum)
- **Fix: text cut in the Details of a post** (page Posts): with long names the last lines (for example "Added") are cut or hidden by the graph "Upload speed"; the Details get their own scroll bar, and all the lines stay readable also on a small window
- **RAR recovery record in the program**: a field "Recovery record %" like the one for the par2, active only when RAR is used (7z has no recovery record); today it is possible only with `RAR_EXTRA = -ep1 -m0 -rr5p` in the configuration file (idea from a user of the forum)
- **Progress of the par2 and of the compression in percent**: ParPar already writes its percentage, but the log only shows an asterisk for each message; the bar at the bottom and the post in the page Posts show it (for example "PAR2 58%"), and the same for 7-Zip and RAR if their output allows it (idea from a user of the forum)
- **Fix: Stop during the compression or the par2**: on Windows 7-Zip and RAR ignore the request to close, so the window freezes for 30 seconds and the compression goes on filling the temporary folder; Stop will really close the external program without freezing the window and delete the incomplete temporary files
- **Fix: not enough temporary space**: today there is only a warning in the log and the post starts anyway; the post will not start, it stays in the queue paused with a clear message
- **Failed and stopped posts stay in the list** also after a restart: a failed post is marked **Failed** with the reason, a post stopped by the user **Stopped**; they never start again by themselves, and have **Retry** and **Remove** (and one command to remove all of them)
- **Another temporary folder for one post**: when the space is not enough, a message shows the space needed and **Choose another folder** (a bigger disk), only for that post and saved in the queue; also later with **Retry with another folder**; in Auto Posting and watched folders no window appears, the post waits as Failed and the others go on
- **Fix: accented letters in names and passwords** (á, é, ñ, ü, ç, ß): on Windows the NZB and the History are written with the system encoding and read as UTF-8, so the letters become "�" and the NZB can't be checked; everything is written in UTF-8, the old History lines and NZB files stay readable, and the passwords typed with accented letters are kept right (issue #207)
- **OpenSSL 3 on Windows**, staying on Qt 5: OpenSSL 1.1.1 has no public security updates since September 2023, and the Qt 5.15.2 used by the build needs it; the build of Windows will compile a newer Qt 5.15 with OpenSSL 3.5 (long term support until April 2030), for 64 and 32 bit, and keep it in the cache. To check with a test build: the compiler (MinGW 8.1) and Windows 7. Docker already uses OpenSSL 3

## Version 1.9 - Self-repairing posts (not started)

- **Posts that repair themselves**: when the availability check finds missing Articles and the files are still there, the program posts them again and fixes the NZB; if they are not, it warns. An archive with a random password and the par2 files can't be rebuilt identical from the original files, so this needs a choice first: **keeping the packed files** for some time (an option, with the disk space shown)
- **"Already posted?" by content**: a fingerprint of the files in the history, to find also the files that were renamed

## Version 2.0 - Safety and reach (not started)

- **History with encrypted passwords** (from a main password) and the passwords of the servers in the credential store of the system, instead of clear text in the files
- **More checks before posting**: test of the archive (the free disk space check and the "simulate" with archive, parts and time are done in 1.7)
- **Traffic counter** with a warning near the quota of the provider
- **More languages**, with a simple way for the community to translate
- **Contextual help and search** in the Help section (it works in every language)
- **Digitally signed Windows installer** (Windows would stop warning about an unknown program)
- **macOS version** (Qt supports it and GitHub can build it); it needs someone with a Mac to test it, otherwise it is dropped
- **AppImage for Linux** (one file that starts on almost every distribution) and **winget and Scoop** for Windows (install with one command)

## Version 2.1 - Update and remote control (not started)

- **Update from inside the program**: the check for a new version exists since 1.3; this would download the new version, check its checksum and ask before anything is installed. After the signed installer of 2.0
- **The graphical program controls another ngPost** (on a NAS or in Docker) through the API of 1.8: the same windows for the posts that run somewhere else
- **Full web interface** (idea from issue #199): everything the desktop program does, from the browser of a NAS, VPS or Docker: servers, all the settings and new posts by hand, not only the queue and the history of the panel of 1.8. It needs a file chooser on the server and safe handling of the passwords of the servers; to decide after seeing how the panel of 1.8 is used

## Version 2.2 - Qt 6 (not started)

- **Move to Qt 6**, a version of its own because it changes the base of the program. To decide when the time comes: Qt 6 may not support Windows 32 bit and older Windows versions, and for now the 32 bit version stays
