## ngPost Deluxe 1.7.2

Small release of **ngPost Deluxe**, a revisited and redesigned version of the Usenet poster [ngPost](https://github.com/mbruel/ngPost) by Matthieu Bruel (GPL v3).

### What's fixed
- **Quick search (Ctrl+K)** looked only at the last 100 entries of the History and showed at most 12 lines, without saying that there were more. Now it searches the whole History, shows up to 50 lines (the list scrolls) and says how many were found ("50 of 87 shown"). Its last line opens all the matches in the History page, with the same words in the search box.

Nothing else changes from [1.7.1](https://github.com/thenormal/ngPost-Deluxe/releases/tag/v1.7.1).

### Download
- **Windows**: `ngPostDeluxe-v1.7.2-win64-setup.exe` (or `win32`), or the portable zip. 7-Zip is included.
- **Docker / Unraid**: image `ghcr.io/thenormal/ngpost-deluxe`.

Windows may show "Windows protected your PC" because the installer is not digitally signed: click **More info**, then **Run anyway**.
