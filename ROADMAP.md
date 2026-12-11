# Roadmap

This is a working plan, not a promise: there are no release dates, and what is listed in the versions not released yet may change, move or never happen. Releases are numbered with two numbers (1.2, 1.3...). What each released version changed is in the [changelog](CHANGELOG.md).

Your opinion counts: if an idea matters to you (or something is missing), say it in the [issues](https://github.com/thenormal/ngPost-Deluxe/issues).

Legend: **Done**, **In progress**, **Not started**.

## Released

| Version | Theme |
|---|---|
| 1.6.3 | Fix release: the RAR password was ignored by RAR 7.10 and newer; a RAR archive without the password is never posted |
| 1.6.2 | Progress of the check of an NZB: numbers, time left, waiting for the server |
| 1.6.1 | Fix release: crash when the window is closed (macOS) |
| 1.6 | Verification and resume: verification of the posts, a post continues where it stopped, backup servers, check of the old posts, speed test, much faster encoding |
| 1.5 | One list and profiles: page Posts, complete profiles, NFO file in six styles, more notifications, export and import of the settings |
| 1.4 | Guided and informed: Guided Post, statistics, speed limit, more history data |
| 1.3 | Easier to use: Auto Posting redesigned, profiles, checks before posting, notifications, Help in 8 languages |
| 1.2 | Reliability: tests, retry of failed Articles, persistent queue, colored log, Help section |

Details of each version: [CHANGELOG.md](CHANGELOG.md).

## Version 1.7 - New look, Search and NZB (ready, waiting for the release)

The version starts with the new look, then comes the Search page, so the Search is built inside the new interface and does not need to be done twice. A preview of the screens (light and dark theme) was drawn and approved before the work starts.

- **New look**: in steps, one pull request each, each step usable by itself:
  1. **Base** (done, waiting for the release): new side bar with icons and badges (number of running posts), and the **Home page**, now the page the program opens on (a check box "Always open on the Home" in the Settings; if it is off, the program opens on Posts): numbers of the day, graph of the total speed, notices (missing Articles with the buttons "Check again" and "Post again"), running posts, last posts. **Light theme** by default; the dark theme stays as a choice, with also "Follow Windows"
  2. **Posts page** (done, waiting for the release): filters by state, the servers used in the details of the post, and drag and drop of files and folders on any page (the colored progress bars, the details with the log filters and the buttons Pause, Cancel and Open NZB folder were already there)
  3. **First start guide** (done, waiting for the release): while there is no server or no newsgroup, the Home shows three steps (add the server, choose a newsgroup, post) instead of empty cards, and a button to import an existing configuration
  4. **Notifications and tray** (done, waiting for the release): a click on the notification of a post opens it, an icon in the notification area with the speed, Open, Pause all and Quit, and the choice to keep running there when the window is closed (the posts go on)
  5. **Quick search with Ctrl+K** (done, waiting for the release) to jump to a page, a post, the history or an action, short animations with the choice **"Reduce animations"**, and a **log with filters** (errors, warnings) and a button "Copy for a report"
- **Search on Usenet with indexers**: a page "Search" in the side bar, to find what other people posted and prepare the NZB file ready to download. It uses the **Newznab API**, the standard that Sonarr, Radarr and SABnzbd also use, so any indexer that supports it works; you need your own account (API key) on at least one indexer. ngPost only searches and prepares the NZB: it does not download (the NZB is sent to SABnzbd or NZBGet, or saved). In three steps, one pull request each:
  1. **Base** (done, waiting for the release): settings of the indexers (name, address, API key, connection test), search by text and category, table of the results, **save the NZB** (and open it with its program)
  2. **Filters and comfort** (done, waiting for the release): size, age, newsgroup and number of files; search on all the indexers together (results merged, duplicates removed, sortable); the number of requests left for the day is shown; **availability check before the download** with the servers of the program
  3. **After the search**, in three parts:
     - **Send to SABnzbd or NZBGet** (done, waiting for the release): download programs in the page Servers, button "Send to" in the page Search; ngPost sends the NZB file itself, so the API key of the indexer stays in ngPost
     - **Saved searches with a notice** (done, waiting for the release): a search saved with its indexer, category and filters, checked again every few hours while the program is open (every 6 hours by default, from 1 to 24; each check costs one request for each indexer), a notice and a number next to Search when something new appears. No automatic sending (that is the work of Sonarr and Radarr)
     - **History of the searches** (done, waiting for the release): the last 50 searches suggested while typing, a button to clear them, a choice in the Settings to not keep them (on by default), kept in a file apart from the configuration
- **NZB tools** (done, waiting for the release): a page in the side bar to see the content of an NZB, change the title and the password, merge, split (by number of files and/or size) and remove the duplicate files; the result is always a new file
- **After the post**: send the NZB to a folder, to an address (URL) or to SABnzbd / NZBGet (the same code is used by the Search page)
  1. **Destinations and tries again** (done, waiting for the release): Settings > NZB files > After the post; only once the post is complete
  2. **In the History** (done, waiting for the release): column "NZB sent" and "Send the NZB again"
- **Search of newsgroups on the server** (done, waiting for the release): type a part of a name in a newsgroups box and the program asks the first active server only for the groups that match (no download of the whole list; if the provider does not support it, the program says so)
- **NFO file without advertising** (done, waiting for the release): options to turn off, separately, the banner and the name of the program in the NFO file (both on by default)
- **More ready-made profiles** (done, waiting for the release): Fast, Maximum protection, Hidden name without password, Keep the archives, next to Recommended
- **SFV check file** (done, waiting for the release): option "Add an SFV check file to the post" in Settings > NZB files (`--gen_sfv`): the CRC32 of each file, posted with the files and saved next to the NZB; and the tab **Verify** in NZB tools, to check what was downloaded with an SFV file
- **What's new** (done, waiting for the release): a page "What's new" in the Help (version 1.7 first, one line for each older version), a button **What's new** in the About window, and a notice on the Home the first time the program starts after an update, with a button to read it and a cross to close it (the version seen is kept in `last_seen_version`; not shown to a first installation)
- **Preview and space warning** (done, waiting for the release): a link **Preview** in Quick Post shows what the post will be (about how many archives, par2 size, number of Articles, temporary space needed and free, upload time of the upload only), `--dry_run` prints the same on the command line without connecting; and a warning in the log of the post when the temporary folder may be too small, also for Guided Post, Auto Posting and the command line
- **Copy the NZB from the Posts list** (done, waiting for the release): a button **Copy NZB** (also in the right click menu) puts the NZB file of the selected post in the clipboard, to paste it in a folder, a mail or a chat; **Open NZB folder** (it already existed) now selects the file on Windows
- **NZB files open in the NZB tools** (done, waiting for the release): a button **View content** in the page Search (saves the NZB and opens it in the NZB tools); an NZB dropped on any other page, or opened with ngPost (double click, "Open with"), opens in the NZB tools instead of being prepared as a file to post
- **Small fixes** (done, waiting for the release): mouse wheel over a number box or list that is not selected scrolls the page; the filter of the page Posts is kept after a restart; Auto Posting in small windows (empty list, numbers of the Archive card)

## Version 1.8 - Automation and web panel (not started)

- **Web panel for Docker and NAS**: queue, progress, history and pause from a browser (access with password, local network only by default), with a **REST API, a health check and metrics** (for Grafana, Uptime Kuma and similar)
- **VPN guard** and **SOCKS5 proxy in the Settings** (it exists today only in the configuration file and on the command line): a test button, and if the proxy or the VPN drops the posts stop instead of connecting directly (the real kill-switch stays in the firewall or in the VPN application)
- **Schedule**: post only at some hours or days, with a speed limit by **time slots** (for example full speed at night, limited during the day) and a limit for each server or each post
- **Pause by itself** when the computer runs on battery or when chosen programs are running (games, video calls), and start again after
- **Rules for each folder** in Auto Posting: another profile or newsgroups for each folder or extension, wait until the file is complete
- **Command before the post** (next to NZB_POST_CMD, which runs after) and **JSON output** on the command line, for scripts and Docker
- **Temporary files in RAM**: easier on Windows, and chosen automatically when there is room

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

## Version 2.2 - Qt 6 (not started)

- **Move to Qt 6**, a version of its own because it changes the base of the program (it would also allow a newer OpenSSL on Windows). To decide when the time comes: Qt 6 may not support Windows 32 bit and older Windows versions, and for now the 32 bit version stays
