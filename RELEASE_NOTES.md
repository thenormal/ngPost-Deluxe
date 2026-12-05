## ngPost Deluxe 1.6.1

Small fix release of **ngPost Deluxe**, a revisited and redesigned version of the Usenet poster [ngPost](https://github.com/mbruel/ngPost) by Matthieu Bruel (GPL v3).

### What's fixed
- **Crash when the window is closed** (reported on macOS, Apple Silicon): the list of files of Quick Post and Auto Posting emptied itself while the page was being destroyed and called functions of a page that no longer existed. These connections are now removed before the page is destroyed.

Nothing else changes from [1.6](https://github.com/thenormal/ngPost-Deluxe/releases/tag/v1.6) (verification of the posts, resume, Check an NZB, backup servers, speed test and more). Thanks to the user who reported the crash.

### Download
- **Windows**: `ngPostDeluxe-v1.6.1-win64-setup.exe` (or `win32`), or the portable zip. 7-Zip is included.
- **Docker / Unraid**: image `ghcr.io/thenormal/ngpost-deluxe`.

Windows may show "Windows protected your PC" because the installer is not digitally signed: click **More info**, then **Run anyway**.

The full list of changes is in the [CHANGELOG](https://github.com/thenormal/ngPost-Deluxe/blob/master/CHANGELOG.md).
