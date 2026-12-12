# Failed articles and repost

During an upload some articles can fail (a connection drops, the server refuses them). ngPost tries each article several times. If some still fail, the post ends in orange and the log says how many articles failed.

## Repost missing articles

When some articles failed, select the post in the page **Posts**: the button **Post the missing Articles again** posts **only those articles** again and fixes the NZB file. You do not need to send the whole post again.

The repost appears as a new line in the list; when it ends without errors, nothing is missing anymore.

## Verification of the posts

In **Settings**, category **Posts**, card **Verification of the posts**, turn on **Verify each post**. Once the upload is finished, ngPost asks the server for every article (it is quick: nothing is downloaded). The post shows **Verifying** in the page **Posts**, and the History gets the result in the column **Verified**. While it runs, the bar at the bottom of the window and the line of the post count the articles checked (for example *Verifying 120/308*); during the wait before the check the bar moves without a percentage.

- **Which server**: the servers marked **use to verify** in **Servers**. A server of another provider shows that the post has really spread; it can be disabled, to be used only to verify. If no server is marked, the servers of the post are asked.
- **Wait and tries**: a new post can take some time to reach another server. ngPost waits before checking (30 seconds by default) and looks again for the missing articles (3 tries by default) before it declares them missing.
- **Post again what is missing**: on by default. The missing articles are posted again by themselves and the NZB is fixed, like the button above. The History then shows *OK (n posted again)*.
- The original files are deleted or moved (option of Auto Posting) only after the verification, and only if nothing is missing.
- An article that could not be checked (server down, no answer) is shown as **not checked**, never as OK. **Stop** in the page **Posts** stops the verification: the post stays uploaded.

## Tips

- If many articles fail, the cause is usually the connection. Lower the number of connections, or check the provider limits.
- If the same articles fail again and again, check your account and the newsgroups.
- The number of retries can be set with the option `--retry` (default 5) or in the configuration file.

See [Servers and connections](02-servers.md).
