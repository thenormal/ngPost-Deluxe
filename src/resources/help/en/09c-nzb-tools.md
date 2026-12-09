# NZB tools

The page **NZB tools** works on NZB files: see what is inside, change the title and the password, merge, split, and remove the files that are twice.

Choose the NZB files with **Add NZB files...** or drop them on the page. The NZB you open is **never changed**: every result is a **new file next to the original**, and an existing file is never written over (a number is added to the name). An NZB file dropped on any other page of the program (not on Quick Post, Guided Post and the History, which use it themselves), or opened with ngPost (double click, **Open with**), is opened here too.

## Content

The files of the NZB with their size and the number of Articles, and above the table the title, the password and the newsgroups.

## Title and password

The title and the password are written in the head of the NZB. Change them, or leave one empty to remove it, and press **Save as a new NZB**: the file is `name_edited.nzb`.

## Merge

**Merge the NZB files of the list** puts all the NZB files of the list in one: `name_merged.nzb`. The title and the password are the ones of the first. **Remove the files that are twice** (on by default) keeps only one of the identical files.

## Split

**Split the selected NZB** cuts it in several NZB files: `name_part1.nzb`, `name_part2.nzb`... Choose a maximum number of files in a part, a maximum size, or both: a part is closed as soon as one limit is reached. A file is never cut. The window tells how many NZB files you will get, and the title of each part gets *(part 1/3)*.

## Duplicate files

**Find** looks in the selected NZB for files that are twice: the same name and the same Articles. With **Also the files with the same name and size but other Articles** it also finds a file that was posted again. The first file of each group is kept; check the ones you want to remove and press **Save without the checked files**: `name_nodup.nzb`.

## Verify

**Verify** checks the files you downloaded with the SFV file of the post (see [NZB files](09-nzb-files.md)). Choose the SFV file with **Choose SFV...** or drop it on the page, check the folder with the downloaded files (it is the folder of the SFV file by default, change it with **Choose folder...**) and press **Verify the files**.

The CRC32 of each file is computed and compared with the SFV file. The table shows for each file **OK**, **Different** (the file is damaged or incomplete: put the mouse on it to see the expected and the found CRC32) or **Missing**. At the end a line tells how many files are correct. **Stop** ends the check. Nothing is changed; to repair a file that is different you need the par2 files. A file name in the SFV file that tries to go out of the folder is never read.

## Good to know

- After every change the numbers in the subjects (`[1/10]`, `[2/10]`...) are written again, so SABnzbd and NZBGet show the right count.
- To check that the Articles of an NZB are still on the server, see [NZB files](09-nzb-files.md).
