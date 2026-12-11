## ngPost Deluxe 1.7.1

Small release of **ngPost Deluxe**, a revisited and redesigned version of the Usenet poster [ngPost](https://github.com/mbruel/ngPost) by Matthieu Bruel (GPL v3).

### What's fixed
- **Speed graph cut on 4K screens** (reported in issue #183): the numbers of the scale of the graphs (Posts page, Statistics) were cut with a Windows scale of 150% or more. The room for the numbers now follows the size of the text.
- **One ngPost at a time**: if ngPost is already running (hidden in the notification area, for example) and you start it again, the running window comes to the front and the new copy closes. Before, a second copy opened and could not save the queue. A `.nzb` file given to the new copy is opened in the NZB tools of the running one.

Nothing else changes from [1.7](https://github.com/thenormal/ngPost-Deluxe/releases/tag/v1.7) (new look, Search and NZB).

### Download
- **Windows**: `ngPostDeluxe-v1.7.1-win64-setup.exe` (or `win32`), or the portable zip. 7-Zip is included.
- **Docker / Unraid**: image `ghcr.io/thenormal/ngpost-deluxe`.

Windows may show "Windows protected your PC" because the installer is not digitally signed: click **More info**, then **Run anyway**.
