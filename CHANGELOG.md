# Changelog

What changed in each version of ngPost Deluxe, in more detail than the [release notes](https://github.com/thenormal/ngPost-Deluxe/releases). What is planned is in the [roadmap](ROADMAP.md).

Newest first.

## Version 1.7 - New look, Search and NZB (in progress, not released)

- **Home page**, new first entry of the side bar and the page the program opens on (Settings > General: "Always start on the Home"; `home_start`, on by default; when it is off the program opens on Posts). It shows four numbers (active posts, speed now, sent today, percentage of posts verified in the last 30 days), the graph of the total speed of the last 5 minutes, the notices (posts with missing Articles, with the buttons **Check again** and **Post again**, and the last verification completed), the running posts with their progress bar and the last 5 posts with the result of the verification. The buttons **New post** and **Check an NZB...** are at the top
- **Side bar**: the entry Posts shows a badge with the number of posts not finished
- **Posts page**: filters by state above the list (All, Running, Waiting, Done, With problems, each with its number); the details of a post show the **servers** it uses. The colored progress bars, the side details with the log filters and the buttons Pause, Stop/Cancel and Open NZB folder were already there
- **Drag and drop on any page**: files and folders dropped on Home, Posts, Servers, Settings... go to Quick Post, ready to be posted (an NZB dropped on History is still checked)
- **First start guide** on the Home: while there is no server or no newsgroup, the Home shows three steps (add the server, choose a newsgroup, post) with a button for each, and a button to import an existing configuration, instead of empty cards. When everything is set, the usual Home appears
- **Notifications and icon in the notification area**: a click on the system notification of a post opens that post in the page Posts (for several posts, the page Posts). The icon of the program stays in the notification area (Settings, General: "Show an icon in the notification area", `tray_icon`, on by default): its tooltip shows the active posts and the speed, a click shows or hides the window, and the menu has **Open**, **Pause all** (or Resume) and **Quit**. New option "When the window is closed, keep running in the notification area" (`tray_on_close`, off by default): the window is hidden and the posts go on; the program quits with Quit in the menu of the icon
- **Quick search (Ctrl+K)**, also the button "Go to..." in the side bar: one box to go to a page, a post of the list, an item of the history or an action (new post, check an NZB, pause all, change the theme, save a diagnostic report, import the settings...). Up and Down to choose, Enter to go, Esc to close
- **Log with filters** (Quick Post and Auto Posting): All, Warnings, Errors and a search box, and the button **Copy for a report** that copies the last lines of the log with the version and the system, with passwords, usernames and file names masked
- **Light animations**: a short fade when a page is shown and when the quick search opens. Settings, General: **Reduce animations** (`reduce_animations`) turns them off
- **Search on Usenet with indexers** (first step): a new page **Search** in the side bar finds what other people posted, with the indexers that have the **Newznab API** (the standard of Sonarr, Radarr and SABnzbd; you need your own account and API key). The indexers are set in the page Servers, card **Indexers** (name, address, API key hidden until asked, on/off, **Test connection**, a warning when the address is `http://`). Search by text and category (the categories come from the indexer), results with size, age, category, number of files and newsgroup, sortable, with **More results**. **Save the NZB** (button or double click, several at once) in a folder chosen in the page (`nzb_download_path`, default: the Downloads folder), and optionally **Open after saving** with the program of the computer for .nzb files (`open_nzb_after_save`). ngPost does not download. The requests are sent only when you press Search or Test, and the API key is masked in the log and in the diagnostic report. Errors of the indexer in plain words (wrong API key, limit of the day reached...). The indexers are saved in sections `[indexer]` at the end of the configuration file, with the key in clear text like the passwords of the servers, and they are never exported with the settings
- **Search, second step**: **All the indexers** together (first item of the list when there are several): the results are merged, the same post found on several indexers is shown once (same title, case, dots and spaces ignored, and about the same size), with the column **Indexer**. **Filters** (button next to Search): size from / to, age up to, a part of the newsgroup, files at least; they are sent to the indexer with the search (`minsize`, `maxsize`, `maxage`) and they hide at once the results that do not match (a post is not hidden by an information its indexer does not give). **Requests and downloads left for the day**, for the indexers that say it. **Check availability...**: the NZB of the post is checked on your own servers in the window "Check an NZB" before it is saved; a post checked and then saved is not asked again to the indexer
- **Light theme by default** for a new configuration (the theme "Follow Windows" and the dark theme stay as choices; an existing configuration keeps its choice)
- **Search, third step (part 1): send to SABnzbd or NZBGet**. A new card **Download programs** in the page Servers, under the indexers: SABnzbd (address and API key, the NZB key is enough) or NZBGet (address, username and password), a category, on/off, **Test connection** (SABnzbd shows its categories, NZBGet its version), a warning when an `http://` address is not on the local network. In the page Search, the button **Send to** sends the NZB of the selected posts (several at once) to the program, with a menu when there are several programs. ngPost downloads the NZB from the indexer and sends the file itself: the API key of the indexer is not given to the download program, and a post already got for "Check availability..." is not asked again to the indexer. The programs are saved in sections `[downloader]` at the end of the configuration file (the API key and the password in clear text, like the ones of the servers), never exported with the settings, and masked in the diagnostic report. The page Servers now scrolls when the window is small
- **Search, third step (part 3): history of the searches**. The search box suggests the last 50 texts searched while you type (any part of the text, without case; the same text is kept once). Choosing a suggestion starts the search. The texts are kept in `ngPost_search_history.json` next to the configuration: never exported with the settings. Settings > History and queue: **Suggest the last searches in the page Search** (on by default, key `search_history`) and the button **Clear the searches**. With the option off nothing new is kept and nothing is suggested; the old texts stay in the file until they are cleared
- **Search, third step (part 2): saved searches with a notice**. **Save this search** keeps the search shown (text, indexer or all of them, category, filters) with a name; the posts shown at that moment are not new. The saved searches are checked again every few hours while the program is open, also when it is in the tray (every 6 hours by default, from 1 to 24, the first check 2 minutes after the program opens, one request at a time; each check costs one request on each indexer of the search). When new posts appear: a system notification (if the system notifications are on in the Settings; a click opens the search), the number of new posts next to **Search** in the side bar and on the button **Saved searches**. The menu of the button opens, checks now, renames or removes each search, and shows the last check and its error. When a saved search is opened, its new posts are in bold. The same post on several indexers counts once. Nothing is downloaded or sent by itself. The saved searches are kept in `ngPost_searches.json` next to the configuration, never exported with the settings
- **Search**: a thin moving bar under the status shows that the program is waiting for an indexer (a search or the download of an NZB), and "Check availability..." can no longer be pressed twice while the NZB is being downloaded
- **Button cut in "Check an NZB"** (seen on Windows: "Choose..." lost its first letter): the main button of the window is now "Check" and the others are normal buttons; the same for "Start" in the speed test

## Version 1.6.3 - Fix of the RAR password

- **Fixed: archives made with RAR 7.10 or newer were not protected by the password** (reported by a user of the forum; 7-Zip was not affected). Since version 1.5 the password is no longer put on the command line (it would show in the list of processes) and RAR got it from the environment variable `RAR`; RAR 7.10 renamed that variable `RARINISWITCHES`, so it ignored the password without any message. ngPost now sets both variables, and keeps the default switches that you may already have in them
- **A RAR archive that should have a password but has none is never posted**: once the archive is made, ngPost lists it with RAR without a password. If RAR shows the files without saying that they are encrypted, the post stops with a clear error and nothing is uploaded. If RAR can't be asked (program not started, no answer), the post goes on as before

## Version 1.6.2 - Progress of the check of an NZB

- **Check an NZB** (History page): the window now shows that it is working. The bar shows the numbers (for example "1,250 / 5,000 Articles (25 %)"), the text under it shows the time left, worked out from the speed so far, and the title of the window shows the percentage, so it is seen in the task bar too. If a server does not answer for 5 seconds, the window says that it is waiting for the server and that the program is not frozen. The result and the checks themselves do not change
- The workflow that builds the Windows versions now waits for the program of its smoke test to close before removing its log (a random failure of the build on the 32 bit job)

## Version 1.6.1 - Fix for closing the window

- **Fixed a crash when the window is closed** (reported on macOS, Apple Silicon): the list of files of Quick Post and Auto Posting emptied itself while the page was being destroyed and called functions of a page that no longer existed. These connections are now removed before the page is destroyed. Nothing else changes from 1.6

## Version 1.6 - Verification and resume

- **History**: right-click menu with **Post again** (the files go to Quick Post, ready to be posted) and **Write the NFO file again** (next to the NZB, with the style chosen now). The history keeps the original files of each post in a new last column (older lines stay valid, but can't use the two actions)
- **History**: the colors of the column Status follow the theme at once, without restarting the program
- **Verification of the posts** (Settings > Posts, off by default; `--verify` or `verify_posts` on the command line): once the upload is finished, every Article is asked to the server (STAT). The servers marked **use to verify** are asked (a server of another provider shows that the post has spread; a disabled server can be used only to verify), else the servers of the post. ngPost waits before checking and tries again for the missing Articles (`verify_wait`, 30 s, and `verify_tries`, 3). The missing Articles are **posted again by themselves** and the NZB is fixed (`verify_repost`, on). The original files are deleted or moved only after the verification. The page Posts shows **Verifying**; Stop ends the verification
- **History**: new column **Verified** (OK, OK with the number posted again, missing, not checked) and right-click **Check again**, which asks the server for every Article of the NZB and updates the line. The line is written when the upload ends and updated after the verification, so a post closed during its verification is in the history and is not posted again at the next start
- **`--check`**: an Article is counted as present only when the server says so; a server that can't be reached or doesn't answer gives "not checked" (it used to give "0 missing"), and the exit code counts them. With no server marked nzbCheck, the enabled servers are used (it used to wait for ever)
- The average speed of a post no longer includes the time of its verification
- **A post continues where it stopped**: during the upload the queue saves every 30 seconds which Articles of each file are on the server (and the files prepared for the post). After ngPost is closed, a crash or lost connections, the resumed post uses the archives, par2 and NFO prepared before (no new compression) and sends only the Articles that were not saved as posted; the nzb is written complete. If those files changed or are gone, or the Article size changed, it starts again from the beginning as before
- **Backup servers** (Servers: "backup", key `backup = true`): not used at the start of a post; when all the connections to the other servers are lost or refused, the post continues on the first backup server by itself, then on the next one (order of the list). The verification asks the servers that really got the Articles
- **Speed test of a server** (Servers: "Speed test...", `--speed_test`): posts Articles of random data in alt.binaries.test with 1, 2, 4, 8... connections (a few seconds and at most 50 MB each), measures the speed, the time to connect and the round trip, and gives the **number of connections** (the smallest that reaches 90 % of the best speed) and the **Article size** (over 700 KiB only with a long round trip, at most 900 KiB). **Apply the advice** changes the server and the Article size. A server that refuses connections ends the test: it is the limit of the provider
- **Check an NZB** (History page, button or NZB file dropped on the page): checks any NZB with the servers used to verify and shows the percentage still available, file by file; **Quick check** asks only 200 Articles spread over the post
- **Availability of the old posts** (Settings > History and queue, off by default; `check_old_posts`, `check_old_days`, `check_old_sample`): once an hour, when nothing is posted, up to 10 posts of the History not checked for 7 days are checked again with a sample of 200 Articles. The result goes in the columns Verified and **Last check** (new last column of the history file); a post that starts to disappear, or gets worse, is notified (as an error). It stops when a post starts; **Check now** checks every post at once. Works with the window and with watched folders (Docker); `--check_old` checks the due posts once and exits with the number of posts with missing Articles
- **Much faster yEnc encoding and CRC32** with [rapidyenc](https://github.com/animetosho/rapidyenc) (public domain, the library of Nyuu): it uses the fastest instructions of the CPU (SSE2 to AVX-512, NEON on ARM), chosen when the program starts. On one core the encoding goes from about 330 MB/s to 4,000-9,000 MB/s: less CPU while posting (about 65 % less for the whole post in the tests) and no limit from the encoding on fast lines, NAS and weak CPUs. The body of each Article is now written once, without the two copies of before
- yEnc: a space or tab at the very end of an Article is now escaped too (before, about 1 Article in 130 ended with one, which a server could remove, making the CRC32 wrong); `pcrc32` always has 8 digits and `=yend` has the `part`, as in the yEnc 1.3 specification. The diagnostic report shows the instructions used (for example "yEnc AVX2, CRC32 PCLMUL")
- Internal: the biggest source file, `NgPost.cpp`, was split into smaller files (`NgPost_Config.cpp`, `NgPost_CommandLine.cpp`, `NgPost_PostList.cpp`, `NgPost_Monitoring.cpp`, `NgPost_QueueHistory.cpp`), without changing what the program does

## Version 1.5 - One list and profiles

Goal: one place for all the posts, profiles that keep everything, and a program that is easy to move to another computer.

- **One list of the posts**, a page Posts in the side bar (state, progress, size, speed, remaining time, NZB, password, details) instead of one tab for each post; Quick Post is a form that is empty again after each post
- **Priority, reordering and pause for each post** (buttons, right click and drag and drop in the page Posts; "Add paused" in Quick Post and Auto Posting; kept in the saved queue after a restart)
- **Complete profiles**: a profile can also keep the name template ({name}, {date}, {time}, {n}), the newsgroups, the servers and the NZB folder (each part is optional; old profiles work as before). **Newsgroups and servers for each post** in Quick Post and Auto Posting (also for the watched folders), **favorite newsgroups** (star)
- **NFO file in six styles** (Scene, Clean, Box, Elegant, Retro and the old Classic) with a banner of the program, a preview of an example post in the program to choose the style, and an option for only ASCII characters (`--nfo_style`, `--nfo_ascii`)
- **Watched folders are remembered**: if the program is closed while Auto Posting watches folders, the next start offers to watch them again (Watch again / Forget / Decide later)
- **A progress bar and a graph of the speed for each post** (page Posts; the graph is kept until the program is closed)
- **Log for each post** with the time of each line, filters by category (Debug hidden at first), search and copy
- **More notifications**: email (SMTP with STARTTLS, SSL/TLS or no encryption), ntfy, Gotify, Pushover and Slack (next to system, Discord, Telegram and webhook), with the same rules: one message at the end or one for each post, never the passwords; none of the addresses, tokens or passwords is exported with the settings
- **Export and import of the settings and the profiles** (Settings, History and queue; `--export_settings`, `--import_settings`): settings, profiles, favorite newsgroups, notifications chosen and, if wanted, servers; never passwords, tokens, notification addresses or folders of the computer; imported servers stay off until the password is typed; the old config is kept as `.before-import`
- **Log on one line**: the Log box under Quick Post and Auto Posting is now a single line ("▸ Log") that opens with a click, and opens by itself when an error arrives; all the options are visible without scrolling; closing the Log again gives all the room back to the page
- **NFO card on one line** in Quick Post and Auto Posting ("▸ NFO file: on, style Scene"): it opens with a click, closed at each start; the empty box of the files is lower, so the pages fit in the window with less scrolling
- Auto Posting, Watch mode: the page fits a 1280 px window (narrower number boxes in the Archive card)

## Version 1.4 - Guided and informed

Goal: help the user to post step by step, and show what was posted.

- **Guided Post**: a wizard in the side bar (what to do, what to post, options, where) with the same checks as Quick Post and Auto Posting; it remembers the last choices and can start several posts together
- **Statistics** in the History page (List / Statistics): totals and charts for a period, rankings, export as PDF, web page, CSV or PNG images
- **History records more**: servers used, options, how the post was started, exact size (old histories stay valid)
- **Speed limit**: one limit in MB/s for all the connections and all the posts together (Settings, Posts, Upload; `--max_speed`, keys `limit_speed` and `max_speed`), it can be changed while posting; shown in the diagnostic report.
- Quick Post: a profile with a random name replaces the name taken from the first file
- **Remembers the last choices**: options and selected profile of Quick Post and Auto Posting, paths, Auto Posting mode and NFO text are saved automatically; with automatic compression (`PACK`) the matching profile is shown
- The Post button is always visible (fixed bar under the scrolling page)
- Compression: warning for a synchronized temporary folder, text of 7-Zip read in the console code page, message when the source files are slow to read, a missing source stops the compression with a clear error, no `-r` for 7-Zip (it searched missing paths on all the drives), at most 20 lines of messages from the compressor in the log

## Version 1.3 - Easier to use

Goal: the program should be simple for someone who opens it for the first time, especially the Auto Posting page, and it should tell you what happens.

#### Auto Posting, redesigned (the biggest part of this version)

- Three clear choices at the top, in plain words: post what I choose, scan a folder once, watch a folder and post what arrives
- A ready profile, "Recommended for automatic posting" (compression, random name and password, par2 10 %), with the single settings under "Advanced options"
- Checks in plain words before starting (for example: folders need compression), fixed with one click instead of an error message
- Preview of what will be posted (sizes), with a box to leave an item out
- After posting, the user chooses: do nothing (default), **move to a "Posted" folder** (never overwrites, ignored by the scan and the watching; `--move_posted` and `move_posted` in the configuration file), or delete the files
- Items already in the history found when posting a list (scan or choice): one window lists them (name, size, date of the previous post) with a "Post again" box, off by default, instead of one question for each post; the ones not posted again stay in the list, unchecked and grey. An existing NZB file now gets a number (`name_1.nzb`) instead of a question. The folder watching keeps skipping them with a line in the log
- State of the folder watching always visible (folder, how many posts today), with a pause button

#### Everything else

- **Profiles** of options (menu in Quick Post and Auto Posting: Recommended, Custom and the profiles saved by the user), one **NFO file** card shared by Quick Post and Auto Posting (moved from Settings), par2 starts at 10 % and the password is in the Archive card of Quick Post
- **Quick Post**: checks before posting (a window in plain words with a one-click fix: no server or group, folders without compression, rar / 7z or par2 not found, empty password, NZB folder not writable; warnings with "Post anyway": temporary folder, MediaInfo) and a summary line (items, size, size to upload, upload time from the real speed of the last upload). Auto Posting has the same checks, once for the whole group and also before watching a folder
- Fix: the "One release" note of Quick Post must not appear during or after the upload (the list then shows the volumes of the archive)
- Fix: in a Quick Post tab whose post is finished, adding new files should show the "One release" note again (the finished state is not reset when the user adds files)
- Uninstaller: ask whether to also delete the settings and the history kept in `%APPDATA%\ngPost Deluxe` (default: keep them)
- **Feedback** entry in the About window: report a bug or suggest an idea. It opens the new-issue page of GitHub already filled in (no access key in the program, nothing is sent without the user seeing it), with the diagnostic report to attach and issue forms in the repository
- Warning when a post is already in the history (same name and size), before it is posted again (Quick Post asks, auto posting and command line skip it; `--allow_repost` and a Settings option turn it off)
- NFO file generator for a post: written next to the nzb, optionally posted with the files, optional password and free text (Settings, card NFO file; `--gen_nfo`). the options are in the shared options card of Quick Post and Auto Posting
- Media information in the NFO file with MediaInfo (duration, video, audio, subtitles of up to 20 files; on by default, `--no_nfo_media`, `--mediainfo_path`). MediaInfo is shipped in the Windows installer and the Docker image
- **Notifications** when the posts are done or fail: system notification (GUI), Discord, Telegram and a generic webhook; one message when all the posts are done (default) or after each post; the addresses and tokens are treated like passwords
- **First start help**: until a server and a newsgroup are set, a bar on Quick Post and Auto Posting says what is missing, with a button to the right page (the "Open Settings" fix of the checks now opens the right category)
- **New version notice**: once a day the GUI asks GitHub for the latest release and shows a "Version X available" button in the sidebar that opens the release page (nothing is downloaded; release candidates are ignored; Settings, General, Interface turns it off; command line and Docker never check; key `check_updates`)
- **Help in 8 languages**: the 13 pages of the Help section are translated (Chinese, Dutch, English, French, German, Italian, Portuguese, Spanish); a page that is missing falls back to English. A test checks that every translated page has the same headings, links and command examples as the English one
- **Settings in five categories** (General, Posts, NZB files, Notifications, History and queue), saved automatically
- **Small windows**: Quick Post and Auto Posting scroll instead of squeezing the cards on top of each other; the files list shrinks first
- Fix: the translations compiled in the program (`.qm`) were out of date, so some new texts were never shown translated; a test now checks them
- **Notifications in the diagnostic report**: what is notified, system notification on/available and shown, which channels are set (yes/no only, never the addresses or tokens), messages sent and failed this session, last failure

## Version 1.2 - Reliability

Goal: a post should not be lost because of a bad connection, a crash or a restart, and it should be easy to see what is going on.

- Automated tests on every change (command line build and a fake Usenet server)
- Articles that fail are tried again by another connection or another server, with a second round at the end of the post
- **Post the missing Articles again** with one click (the nzb file is fixed, nothing is posted twice)
- **Persistent queue**: the posts that are not finished come back after a restart (resume, discard or decide later)
- Colored log and duration of each phase (compression, par2, upload)
- Progress bar with the phase, the remaining time and colors
- Newsgroups box with "chips" (suggestions and checks) and a menu for where the posts go when there are several groups
- Help section inside the program (offline, in English; other languages can be added later)
- Guide for Docker / Unraid behind a VPN container (gluetun)
- Latency measures in the diagnostic report
