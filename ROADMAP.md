# Roadmap

This is a working plan, not a promise: there are no release dates, and what is listed in the versions not released yet may change, move or never happen. Releases are numbered with two numbers (1.2, 1.3...). What each released version changed is in the [changelog](CHANGELOG.md).

Your opinion counts: if an idea matters to you (or something is missing), say it in the [issues](https://github.com/thenormal/ngPost-Deluxe/issues).

Legend: **Done**, **In progress**, **Not started**.

## Released

| Version | Theme |
|---|---|
| 1.5 | One list and profiles: page Posts, complete profiles, NFO file in six styles, more notifications, export and import of the settings |
| 1.4 | Guided and informed: Guided Post, statistics, speed limit, more history data |
| 1.3 | Easier to use: Auto Posting redesigned, profiles, checks before posting, notifications, Help in 8 languages |
| 1.2 | Reliability: tests, retry of failed Articles, persistent queue, colored log, Help section |

Details of each version: [CHANGELOG.md](CHANGELOG.md).

## Before 1.6 - Split the biggest source file (done)

- **Split `NgPost.cpp`** (configuration, command line, list of the posts, watched folders, queue and history were all in one file) into smaller files (`NgPost_Config.cpp`, `NgPost_CommandLine.cpp`, `NgPost_PostList.cpp`, `NgPost_Monitoring.cpp`, `NgPost_QueueHistory.cpp`), **without changing what the program does**: easier and safer changes for the next versions. One change only, checked by the automated tests

## Version 1.6 - Verification and resume (ready, not released yet)

- ~~**A post is finished when it is verified**~~ (done): check that the Articles are on the server (button, optional automatic), also **on a different server** from the one used for the upload, show the result in the history, and post again by itself what is missing
- ~~**Availability check** of the old NZB files, by itself and from time to time (warns when a post starts to disappear from the servers), and a **"Check an NZB" tool**: drop any NZB and see the percentage that is still available~~ (done)
- ~~A post that stops **continues from the last Article sent** instead of starting again~~ (done)
- ~~**Backup servers and priority**: if a server fails, the posts continue on another one by themselves (it extends the second round of Articles, which already tries another server)~~ (done)
- ~~**Speed test for each server** and **automatic tuning** of the number of connections and of the Article size, from the measures of the speed and the latency~~ (done: the advice of the speed test is applied with one click)
- ~~**Actions from the history**: post again, write the NFO file again, check again~~ (done, in the right-click menu; the history now also keeps the original files of each post, so posts made before 1.6 can't post again nor write the NFO file again)
- ~~**Faster yEnc encoding**~~ (done): the yEnc encoding and the CRC32 of the Articles use the fastest instructions of the CPU (rapidyenc, the library of Nyuu): 13 to 27 times faster on one core, much less CPU while posting
- ~~**History colors follow the theme**~~ (done): when the theme is changed while the History is open, the column Status keeps the colors of the old theme (light green on the light theme, hard to read) until the program is restarted; the colors should change at once

## Version 1.7 - New look, Search and NZB (not started)

The version starts with the new look, then comes the Search page, so the Search is built inside the new interface and does not need to be done twice. A preview of the screens (light and dark theme) was drawn and approved before the work starts.

- **New look**: in steps, one pull request each, each step usable by itself:
  1. **Base**: new side bar with icons and badges (number of running posts), and the **Home page**, now the page the program opens on (a check box "Always open on the Home" in the Settings; if it is off, the program opens on Posts): numbers of the day, graph of the total speed, notices (missing Articles with the buttons "Check again" and "Post again"), running posts, last posts. **Light theme** by default; the dark theme stays as a choice, with also "Follow Windows"
  2. **Posts page**: filters by state, colored progress bar for each post, **side panel with the details of the post** (servers, speed, NZB file, buttons Pause, Open NZB, Open folder, Cancel), drag and drop of files and folders on any page
  3. **First start guide**: when no server is set, the Home shows three steps (add the server, speed test, drop the files) instead of empty cards, and a button to import an existing configuration
  4. **Notifications and tray**: Windows notifications at the end of a post and of a verification (a click opens the post), an icon in the notification area with the speed and "Pause all", and a choice to stay there when the window is closed; the posts go on
  5. **Quick search with Ctrl+K** to jump to a page, a post or an action, short animations with the choice **"Reduce animations"**, and a **log with filters** (errors, warnings) and a button "Copy to report a problem"
- **Search on Usenet with indexers**: a page "Search" in the side bar, to find what other people posted and prepare the NZB file ready to download. It uses the **Newznab API**, the standard that Sonarr, Radarr and SABnzbd also use, so any indexer that supports it works; you need your own account (API key) on at least one indexer. ngPost only searches and prepares the NZB: it does not download (the NZB is sent to SABnzbd or NZBGet, or saved). In three steps, one pull request each:
  1. **Base**: settings of the indexers (name, address, API key, connection test), search by text and category, table of the results, **save the NZB**
  2. **Filters and comfort**: size, age, newsgroup and number of files; search on all the indexers together (results merged, duplicates removed, sortable); the number of requests left for the day is shown; **availability check before the download** with the servers of the program
  3. **After the search** (decided after step 2): send the NZB to SABnzbd or NZBGet, saved searches with a notice when something new appears, history of the searches
- **NZB tools**: see the content of an NZB, merge, split, remove duplicate files, change the title and the password in the metadata
- **After the post**: send the NZB to a folder, to an address (URL) or to SABnzbd / NZBGet (the same code is used by the Search page)
- **Search of newsgroups on the server**: type a part of a name and the program asks the server only for the groups that match (no download of the whole list; if the provider does not support it, the program says so)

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
- **More checks before posting**: free disk space, test of the archive, and a "simulate" that shows archive, parts and time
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
