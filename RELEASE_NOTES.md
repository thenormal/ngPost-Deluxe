## ngPost Deluxe 1.7.3

Small release of **ngPost Deluxe**, a revisited and redesigned version of the Usenet poster [ngPost](https://github.com/mbruel/ngPost) by Matthieu Bruel (GPL v3).

### What's fixed
- **Auto Posting with a long list**: "Post the list" with about 600 files froze the program for more than a minute and used more than 3 GB of memory, which could crash it (issue #189). Now the same list takes about 2 seconds, with a progress window and a **Cancel** button (the posts already prepared stay in the queue).
- **Progress of the verification**: with "Verify each post" on, the bar at the bottom of the window showed "Completed" during the whole verification. Now the bar and the line of the post in the page Posts count the Articles checked ("Verifying 120/308").
- **History, passwords**: a post without a password shows "-", and "Copy the password" and "Show passwords" now say when there is nothing to show or copy. A password given without an archive is kept in the History too.
- **Settings, Poster**: a line explains why the field can't be changed when the obfuscation of the Articles (or a new random Poster for each post) is on.

Nothing else changes from [1.7.2](https://github.com/thenormal/ngPost-Deluxe/releases/tag/v1.7.2).

### Download
- **Windows**: `ngPostDeluxe-v1.7.3-win64-setup.exe` (or `win32`), or the portable zip. 7-Zip is included.
- **Docker / Unraid**: image `ghcr.io/thenormal/ngpost-deluxe`.

Windows may show "Windows protected your PC" because the installer is not digitally signed: click **More info**, then **Run anyway**.
