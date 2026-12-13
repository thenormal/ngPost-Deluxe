## ngPost Deluxe 1.7.4

Small release of **ngPost Deluxe**, a revisited and redesigned version of the Usenet poster [ngPost](https://github.com/mbruel/ngPost) by Matthieu Bruel (GPL v3).

### What's new
- **History, check of several posts** (issue #194): select several posts (Shift or Ctrl), right click and **Check again**: they are checked one after the other, with one progress window ("Post 3 of 20", with **Stop**) and one summary at the end. The result of each post goes in its column **Verified**.
- **History, password of the old posts**: a post made without an archive before 1.7.3 had no password in the History; it is now read from the NZB of the post, if the file is still there.

### What's fixed
- **NZB, password with special characters**: a password with `&`, `<`, `>` or `"` made the NZB invalid, so other programs (and **Check again**) could not read it. The characters are now escaped.

Nothing else changes from [1.7.3](https://github.com/thenormal/ngPost-Deluxe/releases/tag/v1.7.3).

### Download
- **Windows**: `ngPostDeluxe-v1.7.4-win64-setup.exe` (or `win32`), or the portable zip. 7-Zip is included.
- **Docker / Unraid**: image `ghcr.io/thenormal/ngpost-deluxe`.

Windows may show "Windows protected your PC" because the installer is not digitally signed: click **More info**, then **Run anyway**.
