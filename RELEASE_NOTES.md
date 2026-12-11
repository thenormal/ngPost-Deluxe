## ngPost Deluxe 1.7

Eighth release of **ngPost Deluxe**, a revisited and redesigned version of the Usenet poster [ngPost](https://github.com/mbruel/ngPost) by Matthieu Bruel (GPL v3). The theme of this version is **new look, search and NZB**: a Home page and a lighter interface, a Search on Usenet with your indexers, and a set of tools to work with the NZB files.

### What's new
- **New look**: a **Home** page (the page the program opens on) with a guide for the first start, a side bar with icons and badges, filters by state in the page Posts, **Ctrl+K** quick search to go to a page, a post or an action, a log with filters and a **Copy for a report** button, light animations (they can be turned off), a click on a notification opens the post, and an icon in the notification area. The light theme is now the default for a new configuration.
- **Search on Usenet**: a new page **Search** finds what other people posted, with your indexers (**Newznab API**: the standard of Sonarr, Radarr and SABnzbd). All the indexers together with one list of results, filters, check of availability, history and saved searches with a notice for the new results. **View content** opens the NZB in the NZB tools.
- **Send to SABnzbd or NZBGet**: from the Search, and also **after the post**: when a post is complete, its NZB can be copied in a folder, sent to an address and to SABnzbd or NZBGet, with new tries if a sending fails. The new History column **NZB sent** shows the result.
- **NZB tools**: a new page to see what is inside an NZB (files, sizes, password), and to change it into **new files** (the NZB you open is never changed). New tab **Verify**: checks the downloaded files with an **SFV** file.
- **SFV check file**: an option to add a `name.sfv` to the post and to write a copy next to the NZB.
- **Preview before posting**: the **Preview** link in Quick Post shows how many archives, the par2 size, the Articles, the temporary space and the upload time; `--dry_run` does the same from the command line. A warning is written in the log when the temporary folder may be too small, also in Guided Post, Auto Posting and the command line.
- **NFO without advertising** (asked in issue #173): two options to hide the banner and the name of the program in the NFO file.
- **More ready-made profiles**: besides Recommended, **Fast**, **Maximum protection**, **Hidden name, no password** and **Keep the archives**.
- **Newsgroups search on the server**: type 3 letters in a newsgroups box and the program asks your server which groups exist.
- **Posts page**: **Copy NZB** (the file, to paste it in a folder or a mail) and **Open NZB folder** selects the file on Windows. An NZB dropped on any page, or opened with ngPost, opens in the NZB tools.
- **What's new** page in the Help, and Help and interface in 8 languages for all the new features.
- Small fixes: the mouse wheel no longer changes a number box that is not selected, the filter of the page Posts is kept after a restart, Auto Posting in small windows, and some buttons that were cut on Windows.

### Download
| File | For |
|---|---|
| `ngPostDeluxe-v1.7-win64-setup.exe` | **Installer** for Windows 64 bit (Windows 10 / 11), 7-Zip included |
| `ngPostDeluxe-v1.7-win32-setup.exe` | **Installer** for Windows 32 bit (par2cmdline instead of ParPar), 7-Zip included |
| `ngPostDeluxe-v1.7-win64.zip` / `ngPostDeluxe-v1.7-win32.zip` | Portable version, no installation |
| `ghcr.io/thenormal/ngpost-deluxe` | **Docker** image (Linux amd64), see [docker/README.md](https://github.com/thenormal/ngPost-Deluxe/blob/master/docker/README.md) |

**Updating from 1.6, 1.5, 1.4, 1.3, 1.2, 1.1 or 1.0**: run the new installer, it replaces the old version. Your settings and history stay in `%APPDATA%\ngPost Deluxe`.

Windows may show "Windows protected your PC" because the installer is not digitally signed: click **More info**, then **Run anyway**.

**Known limits**: the Search needs your own account on an indexer with the Newznab API (the program does not give one); the sending to SABnzbd and NZBGet and the check of the posts need a server that answers the commands used, and some providers limit the requests, so a check can be slower there. The 32 bit version has not been tested on a real computer. See the Help page for more.

Please test it and report what does not work, or suggest improvements, on the [GitHub page](https://github.com/thenormal/ngPost-Deluxe/issues). If you like the program, there is also a small optional [Ko-fi](https://ko-fi.com/thenormal) page.

### Also in versions 1.6, 1.5 and 1.4
**1.6**: verification of the posts, a post continues where it stopped, backup servers, check of the old posts, speed test of a server, much faster encoding.

**1.5**: one list of all the posts (page Posts) with a log for each post, priority, pause and reordering, complete profiles, newsgroups and servers for each post, favorite newsgroups, NFO file in six styles, more notifications (email, ntfy, Gotify, Pushover, Slack), export and import of the settings.

**1.4**: Guided Post, Statistics, bandwidth limit, remembered last choices.

### Also in versions 1.3, 1.2, 1.1 and 1.0
**1.3**: redesigned Auto Posting, profiles, checks before posting, already-posted warning, NFO file with MediaInfo, notifications (system, Discord, Telegram, webhook), first start help, new version notice, help in 8 languages, feedback entry.

**Before**: Failed Articles recovered with **Repost missing Articles**, queue that survives a restart, progress bar and colored log, newsgroups with "chips", Docker image with a template for Unraid, new interface (side bar, light and dark themes), History page, Servers page with **Test connection**, much faster compression on Windows, faster par2 with ParPar, Windows installer with 7-Zip included, diagnostic report, interface in 8 languages.
