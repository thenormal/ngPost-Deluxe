## ngPost Deluxe 1.6.3

Small release of **ngPost Deluxe**, a revisited and redesigned version of the Usenet poster [ngPost](https://github.com/mbruel/ngPost) by Matthieu Bruel (GPL v3).

### What's fixed
- **The RAR password was ignored by RAR 7.10 and newer**: the archives were made and posted **without a password** (reported by a user of the forum). RAR 7.10 changed the name of the variable where ngPost gave it the password; ngPost now gives it in both ways. 7-Zip was not affected.
- **No more clear archive by mistake**: after the archive is made, ngPost checks with RAR that it is really protected. If it is not, the post stops with an error and nothing is uploaded.

If you posted with RAR 7.10 or newer and a password since version 1.5, those archives are not protected.

Nothing else changes from [1.6.2](https://github.com/thenormal/ngPost-Deluxe/releases/tag/v1.6.2) (progress of the check of an NZB), [1.6.1](https://github.com/thenormal/ngPost-Deluxe/releases/tag/v1.6.1) (the fix of the crash when the window is closed) and [1.6](https://github.com/thenormal/ngPost-Deluxe/releases/tag/v1.6) (verification of the posts, resume, Check an NZB, backup servers, speed test and more).

### Download
- **Windows**: `ngPostDeluxe-v1.6.3-win64-setup.exe` (or `win32`), or the portable zip. 7-Zip is included.
- **Docker / Unraid**: image `ghcr.io/thenormal/ngpost-deluxe`.

Windows may show "Windows protected your PC" because the installer is not digitally signed: click **More info**, then **Run anyway**.

The full list of changes is in the [CHANGELOG](https://github.com/thenormal/ngPost-Deluxe/blob/master/CHANGELOG.md).
