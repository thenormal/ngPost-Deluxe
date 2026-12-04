## ngPost Deluxe 1.6

Seventh release of **ngPost Deluxe**, a revisited and redesigned version of the Usenet poster [ngPost](https://github.com/mbruel/ngPost) by Matthieu Bruel (GPL v3). The theme of this version is **verification and resume**: know that your post is really on the servers, never start again from zero, and post faster with less CPU.

### What's new
- **Verification of the posts**: when the upload ends, ngPost asks the server for every Article (STAT) and tells you if the post is complete. It can use a server of **another provider**, to show that the post has spread, and it **posts again by itself** the Articles that are missing and fixes the NZB. Off by default (Settings, Posts, or `--verify`). The original files are deleted or moved only after the verification.
- **A post continues where it stopped**: after a restart, a crash or lost connections, the post uses the archives and par2 files already prepared and sends only the Articles that are not on the server yet. If the files changed, it starts again from the beginning, as before.
- **Check an NZB**: History page, button or drop of an NZB file: shows the percentage of the Articles still available, file by file, with a quick check of 200 Articles. `--check` is now exact: a server that does not answer gives "not checked", not "0 missing".
- **Availability of the old posts**: once an hour, when nothing is posted, the program checks again the posts of the History and warns you when one starts to disappear from the servers (off by default; `--check_old` does it once from the command line).
- **Actions in the History**: right click on a post: **Post again**, **Write the NFO file again**, **Check again**. New columns **Verified** and **Last check**.
- **Backup servers**: a server marked "backup" is used only when all the other connections are lost or refused, so the post goes on by itself.
- **Speed test of a server** (Servers, "Speed test..."): tries 1, 2, 4, 8... connections, measures speed and round trip, advises the **number of connections** and the **Article size**, and applies them with one click.
- **Much faster encoding**: the yEnc encoding and the CRC32 use the fastest instructions of the CPU ([rapidyenc](https://github.com/animetosho/rapidyenc), the library of Nyuu): 13 to 27 times faster on one core, and about 65 % less CPU for the whole post in our tests. This also fixes a rare error: a space or tab at the very end of an Article was not escaped (about 1 Article in 130), and a server could remove it.
- The History colors follow the theme at once, and the average speed of a post no longer counts the time of its verification.

### Download
| File | For |
|---|---|
| `ngPostDeluxe-v1.6-win64-setup.exe` | **Installer** for Windows 64 bit (Windows 10 / 11), 7-Zip included |
| `ngPostDeluxe-v1.6-win32-setup.exe` | **Installer** for Windows 32 bit (par2cmdline instead of ParPar), 7-Zip included |
| `ngPostDeluxe-v1.6-win64.zip` / `ngPostDeluxe-v1.6-win32.zip` | Portable version, no installation |
| `ghcr.io/thenormal/ngpost-deluxe` | **Docker** image (Linux amd64), see [docker/README.md](https://github.com/thenormal/ngPost-Deluxe/blob/master/docker/README.md) |

**Updating from 1.5, 1.4, 1.3, 1.2, 1.1 or 1.0**: run the new installer, it replaces the old version. Your settings and history stay in `%APPDATA%\ngPost Deluxe`.

Windows may show "Windows protected your PC" because the installer is not digitally signed: click **More info**, then **Run anyway**.

**Known limits**: the verification and the checks need a server that answers the STAT command, and some providers limit how many requests you can make, so a check can be slower there; an old post can be checked only while the provider still has it. The 32 bit version has not been tested on a real computer. See the Help page for more.

Please test it and report what does not work, or suggest improvements, on the [GitHub page](https://github.com/thenormal/ngPost-Deluxe/issues). If you like the program, there is also a small optional [Ko-fi](https://ko-fi.com/thenormal) page.

### Also in versions 1.5 and 1.4
**1.5**: one list of all the posts (page Posts) with a log for each post, priority, pause and reordering, complete profiles, newsgroups and servers for each post, favorite newsgroups, NFO file in six styles, more notifications (email, ntfy, Gotify, Pushover, Slack), export and import of the settings.

**1.4**: Guided Post, Statistics, bandwidth limit, remembered last choices.

### Also in versions 1.3, 1.2, 1.1 and 1.0
**1.3**: redesigned Auto Posting, profiles, checks before posting, already-posted warning, NFO file with MediaInfo, notifications (system, Discord, Telegram, webhook), first start help, new version notice, help in 8 languages, feedback entry.

**Before**: Failed Articles recovered with **Repost missing Articles**, queue that survives a restart, progress bar and colored log, newsgroups with "chips", Docker image with a template for Unraid, new interface (side bar, light and dark themes), History page, Servers page with **Test connection**, much faster compression on Windows, faster par2 with ParPar, Windows installer with 7-Zip included, diagnostic report, interface in 8 languages.
