## ngPost Deluxe 1.6.2

Small release of **ngPost Deluxe**, a revisited and redesigned version of the Usenet poster [ngPost](https://github.com/mbruel/ngPost) by Matthieu Bruel (GPL v3).

### What's better
- **Progress of the check of an NZB** (History page, "Check an NZB..."): the window now shows that it is working. The bar shows the numbers (for example "1,250 / 5,000 Articles (25 %)"), the text under it shows the time left, and the title of the window shows the percentage, so you see it in the task bar too. If a server does not answer for a few seconds, the window says that it is waiting for the server and that the program is not frozen. Suggested by a user of the forum, thank you.

Nothing else changes from [1.6.1](https://github.com/thenormal/ngPost-Deluxe/releases/tag/v1.6.1) (the fix of the crash when the window is closed) and [1.6](https://github.com/thenormal/ngPost-Deluxe/releases/tag/v1.6) (verification of the posts, resume, Check an NZB, backup servers, speed test and more).

### Download
- **Windows**: `ngPostDeluxe-v1.6.2-win64-setup.exe` (or `win32`), or the portable zip. 7-Zip is included.
- **Docker / Unraid**: image `ghcr.io/thenormal/ngpost-deluxe`.

Windows may show "Windows protected your PC" because the installer is not digitally signed: click **More info**, then **Run anyway**.

The full list of changes is in the [CHANGELOG](https://github.com/thenormal/ngPost-Deluxe/blob/master/CHANGELOG.md).
