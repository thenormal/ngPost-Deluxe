# Search

The page **Search** finds posts that other people made on Usenet and gets their NZB file. ngPost only searches and prepares the NZB: it does **not** download. The download is done by your download program (SABnzbd or NZBGet).

## What you need

- An account on an **indexer** that has the **Newznab API** (the standard that Sonarr, Radarr and SABnzbd use). Its address and your **API key** are in your profile on the indexer.
- To send the NZB files: SABnzbd or NZBGet, on this computer, on a NAS or on a server.

Both are set in the page **Servers**: the card **Indexers (page Search)** and the card **Download programs (page Search)**. Write the address (and the API key, or the user name and the password) and press **Test connection**. If an address starts with `http://` and it is not on your local network, the key or the password travels in clear text: use `https://` if you can.

Until there is an indexer, the page Search shows a button **Add an indexer**.

## Search

1. Write a part of the name, or only choose a **Category**.
2. Choose **All the indexers** or one of them, and press **Search**. With several indexers the results are put together and the same post is shown once.
3. The table can be sorted by any column. **More results** asks for the next ones.

The number of requests left for today (at the last search) is shown when the indexer tells it: the free accounts have few.

### Filters

The button **Filters** has the size (**Size from**, up to), the **Age up to** in days, the **Newsgroup** and the number of **Files at least**. They are sent with the next search (an indexer that knows them returns less results) and they also hide at once the results that do not match. A post is not hidden because of an information that its indexer does not give. **Clear the filters** removes them.

## After finding a post

Select one or more posts, then:

- **Send to SABnzbd / NZBGet**: ngPost sends the NZB file itself, so the API key of the indexer stays in ngPost. The download program downloads the posts.
- **View content**: saves the NZB file and opens it in the page [NZB tools](09c-nzb-tools.md), to see its files, sizes and password before you download.
- **Save the NZB**: the files are saved in the folder shown (**Change...** to choose another). With **Open after saving** they open with the program of your computer for `.nzb` files.
- **Check availability...**: before you download, your servers (page Servers) are asked whether the Articles are still there. The indexer counts it as a download.

## Saved searches

**Save this search** keeps the text, the indexer, the category and the filters. A saved search is checked again every few hours **while the program is open** (every 6 hours by default, from 1 to 24: **Check the saved searches every**). Each check costs **one request on each indexer**. When new posts appear you get a notice and a number next to Search in the left bar; the new posts are in bold ("New since the last time"). Nothing is downloaded or sent by itself: that is the work of Sonarr and Radarr.

Open, **Check now**, rename or remove a saved search from the list **Saved searches**.

## History of the searches

The last 50 searches are suggested while you type. In **Settings** you can turn this off, and clear the list. They are kept in a file of their own (`ngPost_search_history.json`) that is never exported with the settings.

See also [NZB files](09-nzb-files.md) and [NZB tools](09c-nzb-tools.md).
