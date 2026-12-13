#!/usr/bin/env python3
"""End-to-end tests of the command line ngPost against a fake NNTP server.

usage: python3 tests/run_tests.py /path/to/ngPost
"""
import glob
import hashlib
import shutil
import os
import re
import urllib.parse
import subprocess
import sys
import tempfile
import time
import traceback
import xml.etree.ElementTree as ET

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from nntp_stub import NntpStub  # noqa: E402

NGPOST = None
LAST_OUTPUT = ""            # output of the last ngPost run, printed when a test fails
ARTICLE_SIZE = 50000        # small articles => many articles for small files


def sha(b):
    return hashlib.sha256(b).hexdigest()


def make_file(path, size, seed):
    # deterministic pseudo random bytes that contain every byte value
    # (so the yEnc escaping of =, CR, LF, NUL and '.' is really exercised)
    out, x = bytearray(), seed
    while len(out) < size:
        x = (x * 1103515245 + 12345) & 0x7FFFFFFF
        out.append((x >> 16) & 0xFF)
    with open(path, "wb") as f:
        f.write(out)
    return bytes(out)


def run_ngpost(stub, work, inputs, nzb, extra=(), conns=3, timeout=120, password=None):
    env = dict(os.environ, HOME=work,          # no user config can interfere
               NGPOST_SECOND_ROUND_DELAY_MS="2000")
    cmd = [NGPOST, "-h", "127.0.0.1", "-P", str(stub.port), "-u", stub.user,
           "-p", password or stub.password, "-n", str(conns), "-g", "alt.binaries.test",
           "-a", str(ARTICLE_SIZE), "-o", nzb, "-q"]
    cmd += list(extra)
    for i in inputs:
        cmd += ["-i", i]
    r = subprocess.run(cmd, env=env, cwd=work, capture_output=True,
                       text=True, timeout=timeout)
    global LAST_OUTPUT
    LAST_OUTPUT = "exit code %d\n%s%s" % (r.returncode, r.stdout, r.stderr)
    if r.returncode < 0:
        raise AssertionError("ngPost crashed (signal %d)\n%s%s" % (-r.returncode, r.stdout, r.stderr))
    return r


def ngpost_conf_cmd(stubs, work, inputs, nzb, conns=2, threads=None, extra=(), env_extra=None, conf_extra=""):
    """command and environment to post with a configuration file declaring one server per stub"""
    conf = os.path.join(work, "test.conf")
    with open(conf, "w") as f:
        f.write("GROUPS = alt.binaries.test\nARTICLE_SIZE = %d\nRESUME_WAIT = 2\nSOCK_TIMEOUT = 10\n" % ARTICLE_SIZE)
        if threads:
            f.write("THREAD = %d\n" % threads)
        f.write(conf_extra)
        for st in stubs:
            f.write("\n[server]\nhost = 127.0.0.1\nport = %d\nssl = false\nuser = %s\npass = %s\n"
                    "connection = %d\nenabled = %s\nnzbCheck = %s\nbackup = %s\n" % (st.port, st.user, st.password, conns,
                                                                       "true" if st.enabled else "false",
                                                                       "true" if st.nzbcheck else "false",
                                                                       "true" if getattr(st, "backup", False) else "false"))
    env = dict(os.environ, HOME=work, NGPOST_SECOND_ROUND_DELAY_MS="2000")
    env.update(env_extra or {})
    cmd = [NGPOST, "--conf", conf, "-q"] + (["-o", nzb] if nzb else []) + list(extra)
    for i in inputs:
        cmd += ["-i", i]
    return cmd, env


def run_ngpost_conf(stubs, work, inputs, nzb, conns=2, threads=None, extra=(), timeout=180, env_extra=None,
                    conf_extra=""):
    """post with a configuration file declaring one server per stub"""
    cmd, env = ngpost_conf_cmd(stubs, work, inputs, nzb, conns, threads, extra, env_extra, conf_extra)
    r = subprocess.run(cmd, env=env, cwd=work, capture_output=True, text=True, timeout=timeout)
    global LAST_OUTPUT
    LAST_OUTPUT = "exit code %d\n%s%s" % (r.returncode, r.stdout, r.stderr)
    if r.returncode < 0:
        raise AssertionError("ngPost crashed (signal %d)\n%s%s" % (-r.returncode, r.stdout, r.stderr))
    return r


def merged_accepted(stubs):
    """the articles accepted by all the stubs, as if it was one server"""
    class All:
        pass
    a = All()
    a.accepted = {}
    for st in stubs:
        a.accepted.update(st.accepted)
    a.rebuild_files = lambda: NntpStub.rebuild_files(a)
    return a


def read_nzb(path):
    """-> {file subject: [message ids]}"""
    ns = "{http://www.newzbin.com/DTD/2003/nzb}"
    root = ET.parse(path).getroot()
    files = {}
    for f in root.iter(ns + "file"):
        files[f.get("subject")] = [s.text for s in f.iter(ns + "segment")]
    return files


def check(cond, msg):
    if not cond:
        raise AssertionError(msg)


def common_checks(stub, nzb, originals):
    check(os.path.exists(nzb), "the nzb file was not written")
    bad = [(a.msg_id, a.errors) for a in stub.accepted.values() if a.errors]
    check(not bad, "articles with yEnc errors: %s" % bad[:3])
    nzb_ids = {m for ids in read_nzb(nzb).values() for m in ids}
    check(nzb_ids == set(stub.accepted), "the message ids of the nzb (%d) differ from the "
          "articles received by the server (%d)" % (len(nzb_ids), len(stub.accepted)))
    if originals is not None:
        rebuilt = stub.rebuild_files()
        check(set(rebuilt) == set(originals), "files on the server %s, expected %s"
              % (sorted(rebuilt), sorted(originals)))
        for name, data in originals.items():
            check(sha(rebuilt[name]) == sha(data), "content of %s is different" % name)


# ------------------------------------------------------------------ scenarios
def test_single_file(work):
    stub = NntpStub().start()
    try:
        src = os.path.join(work, "movie.bin")
        data = make_file(src, 420_000, 1)
        nzb = os.path.join(work, "out.nzb")
        r = run_ngpost(stub, work, [src], nzb)
        check(r.returncode == 0, "exit code %d\n%s%s" % (r.returncode, r.stdout, r.stderr))
        common_checks(stub, nzb, {"movie.bin": data})
        check(len(stub.accepted) == -(-len(data) // ARTICLE_SIZE), "unexpected number of articles")
    finally:
        stub.stop()


def test_several_files_and_folder(work):
    stub = NntpStub().start()
    try:
        folder = os.path.join(work, "album")
        os.makedirs(folder)
        originals = {}
        for name, size, seed in (("a.dat", 123_457, 2), ("b.dat", 49_999, 3), ("c.dat", 1, 4)):
            originals[name] = make_file(os.path.join(folder, name), size, seed)
        other = os.path.join(work, "z.dat")
        originals["z.dat"] = make_file(other, 200_001, 5)
        nzb = os.path.join(work, "out.nzb")
        r = run_ngpost(stub, work, [folder, other], nzb, conns=4)
        check(r.returncode == 0, "exit code %d\n%s%s" % (r.returncode, r.stdout, r.stderr))
        common_checks(stub, nzb, originals)
    finally:
        stub.stop()


def test_obfuscation(work):
    stub = NntpStub().start()
    try:
        src = os.path.join(work, "secret.bin")
        data = make_file(src, 260_000, 6)
        nzb = os.path.join(work, "out.nzb")
        r = run_ngpost(stub, work, [src], nzb, extra=["-x"])
        check(r.returncode == 0, "exit code %d\n%s%s" % (r.returncode, r.stdout, r.stderr))
        common_checks(stub, nzb, None)
        check(not any("secret" in a.subject for a in stub.accepted.values()),
              "the real file name appears in an article subject")
        check(sum(len(a.data) for a in stub.accepted.values()) == len(data),
              "the total size received is not the size of the file")
    finally:
        stub.stop()


def test_retry_after_refusals(work):
    # the server refuses the first try of every third article (part 3, 6, 9...)
    def policy(article, attempt):
        if article.part % 3 == 0 and attempt == 1:
            return b"441 posting failed"
        return None

    stub = NntpStub(policy=policy).start()
    try:
        src = os.path.join(work, "retry.bin")
        data = make_file(src, 600_000, 7)
        nzb = os.path.join(work, "out.nzb")
        r = run_ngpost(stub, work, [src], nzb)
        check(stub.refused > 0, "the test did not refuse any article")
        check(r.returncode == 0, "exit code %d\n%s%s" % (r.returncode, r.stdout, r.stderr))
        common_checks(stub, nzb, {"retry.bin": data})
    finally:
        stub.stop()


def test_wrong_password(work):
    # a refused login must stop the post (exit code != 0), not wait and retry for ever,
    # and the password must never be written in the output
    stub = NntpStub(password="good").start()
    try:
        src = os.path.join(work, "x.bin")
        make_file(src, 60_000, 8)
        nzb = os.path.join(work, "out.nzb")
        r = run_ngpost(stub, work, [src], nzb, timeout=40, password="WRONGpass42")
        check(r.returncode != 0, "ngPost exited with 0 although the login was refused")
        check(stub.bad_auth > 0, "the server never saw a bad password")
        check(len(stub.accepted) == 0, "articles were accepted with a wrong password")
        check("WRONGpass42" not in r.stdout + r.stderr, "the password appears in the output")
    finally:
        stub.stop()


def test_some_logins_refused(work):
    # only some connections are refused (like a connection limit): the others must finish the post
    stub = NntpStub(refuse_logins=2).start()
    try:
        src = os.path.join(work, "partial.bin")
        data = make_file(src, 300_000, 9)
        nzb = os.path.join(work, "out.nzb")
        run_ngpost(stub, work, [src], nzb, conns=4, timeout=60)
        check(stub.bad_auth >= 1, "no login was refused")
        try:
            common_checks(stub, nzb, {"partial.bin": data})
        except AssertionError as e:
            raise AssertionError("%s\nserver events (s, connection, event):\n%s" % (
                e, "\n".join("  %s" % (x,) for x in stub.events)))
    finally:
        stub.stop()


def test_article_always_refused_on_one_connection(work):
    # connection #1 refuses every article: the others must post them
    def policy(article, attempt, connection):
        return b"441 posting failed" if connection == 1 else None

    stub = NntpStub(policy=policy).start()
    try:
        src = os.path.join(work, "onecon.bin")
        data = make_file(src, 500_000, 10)
        nzb = os.path.join(work, "out.nzb")
        r = run_ngpost(stub, work, [src], nzb, conns=3)
        check(stub.refused > 0, "connection #1 did not refuse anything")
        check(r.returncode == 0, "exit code %d" % r.returncode)
        common_checks(stub, nzb, {"onecon.bin": data})
    finally:
        stub.stop()


def test_server_going_down(work):
    # 2 servers, 2 threads: the second server goes down after 2 articles, so one Poster loses all its
    # connections; its Articles must be posted by the other one
    good = NntpStub().start()
    bad = NntpStub(die_after=2).start()
    try:
        src = os.path.join(work, "down.bin")
        data = make_file(src, 1_500_000, 11)
        nzb = os.path.join(work, "out.nzb")
        r = run_ngpost_conf([good, bad], work, [src], nzb, conns=2, threads=2)
        check(bad.dead, "the second server never went down")
        # exit code 1 is fine here (the lost connections are reported as errors), what matters is the content
        common_checks(merged_accepted([good, bad]), nzb, {"down.bin": data})
    finally:
        good.stop()
        bad.stop()


def test_other_server_used(work):
    # the first server refuses every article: they must go to the second one
    refusing = NntpStub(policy=lambda article, attempt: b"441 posting failed").start()
    good = NntpStub().start()
    try:
        src = os.path.join(work, "other.bin")
        data = make_file(src, 400_000, 12)
        nzb = os.path.join(work, "out.nzb")
        r = run_ngpost_conf([refusing, good], work, [src], nzb, conns=2, threads=1)
        check(refusing.refused > 0, "the first server did not refuse anything")
        check(r.returncode == 0, "exit code %d" % r.returncode)
        common_checks(good, nzb, {"other.bin": data})
    finally:
        refusing.stop()
        good.stop()


def test_second_round(work):
    # the server refuses everything during 3 seconds after the first article: the articles that
    # failed everywhere must be posted by the second round
    import time
    state = {"start": None}

    def policy(article, attempt):
        if article.part == 1:
            state["start"] = state["start"] or time.time()
            return None
        if state["start"] and time.time() - state["start"] < 3:
            return b"441 posting failed"
        return None

    stub = NntpStub(policy=policy).start()
    try:
        src = os.path.join(work, "round2.bin")
        data = make_file(src, 300_000, 13)
        nzb = os.path.join(work, "out.nzb")
        r = run_ngpost_conf([stub], work, [src], nzb, conns=2, threads=1,
                            env_extra={"NGPOST_SECOND_ROUND_DELAY_MS": "4000"})
        out = r.stdout + r.stderr
        check("new attempt" in out, "no second round announced")
        check(r.returncode == 0, "exit code %d" % r.returncode)
        common_checks(stub, nzb, {"round2.bin": data})
    finally:
        stub.stop()


def test_too_many_failures(work):
    # more than 200 articles fail everywhere: no second round, the post ends with errors
    global ARTICLE_SIZE
    stub = NntpStub(policy=lambda article, attempt: b"441 posting failed" if article.part > 1 else None).start()
    saved = ARTICLE_SIZE
    ARTICLE_SIZE = 2000
    try:
        src = os.path.join(work, "many.bin")
        make_file(src, 2000 * 230, 14)
        nzb = os.path.join(work, "out.nzb")
        r = run_ngpost_conf([stub], work, [src], nzb, conns=2, threads=1,
                            env_extra={"NGPOST_SECOND_ROUND_DELAY_MS": "500"}, timeout=240)
        out = r.stdout + r.stderr
        check("there won't be a second attempt" in out, "the limit of 200 failed articles was not applied")
        check("new attempt" not in out, "a second round was started anyway")
        check(r.returncode != 0, "exit code 0 although articles failed")
        check(len(stub.accepted) == 1, "%d articles accepted, expected 1" % len(stub.accepted))
    finally:
        ARTICLE_SIZE = saved
        stub.stop()


def test_repost_missing(work):
    # two articles fail even in the second round: the post ends with errors and its nzb lists
    # two Message-IDs that don't exist. Posting them again must fix the nzb.
    stub = NntpStub(policy=lambda article, attempt: b"441 posting failed"
                    if article.part in (3, 5) and stub.gaps < 2 else None).start()
    try:
        src = os.path.join(work, "repost.bin")
        data = make_file(src, 420_000, 21)
        nzb = os.path.join(work, "out.nzb")
        r = run_ngpost_conf([stub], work, [src], nzb, conns=2, threads=1,
                            env_extra={"NGPOST_SECOND_ROUND_DELAY_MS": "1000", "NGPOST_REPOST_MISSING": "1"})
        out = r.stdout + r.stderr
        check("new attempt" in out, "no second round announced")
        check("give up on Article" in out, "the 2 articles were not given up before the repost")
        check("2 missing Articles posted" in out, "the missing Articles were not posted again:\n" + out[-1500:])
        check("All the Articles are now posted" in out, "the repost did not finish cleanly")
        common_checks(stub, nzb, {"repost.bin": data})
        check(len(stub.accepted) == 9, "%d articles accepted, expected 9" % len(stub.accepted))
        check(sum(len(ids) for ids in read_nzb(nzb).values()) == 9, "the nzb has not 9 segments")
    finally:
        stub.stop()


def test_repost_nothing_to_do(work):
    # a post without failures must not start any repost
    stub = NntpStub().start()
    try:
        src = os.path.join(work, "fine.bin")
        data = make_file(src, 150_000, 22)
        nzb = os.path.join(work, "out.nzb")
        r = run_ngpost_conf([stub], work, [src], nzb, conns=2, threads=1,
                            env_extra={"NGPOST_REPOST_MISSING": "1"})
        out = r.stdout + r.stderr
        check(r.returncode == 0, "exit code %d" % r.returncode)
        check("missing Articles" not in out, "a repost was started for nothing")
        common_checks(stub, nzb, {"fine.bin": data})
    finally:
        stub.stop()


def test_repost_still_failing(work):
    # the server still refuses the articles when we post them again: the nzb must stay valid and the
    # post must say that articles are still missing
    stub = NntpStub(policy=lambda article, attempt: b"441 posting failed" if article.part == 2 else None).start()
    try:
        src = os.path.join(work, "still.bin")
        make_file(src, 200_000, 23)
        nzb = os.path.join(work, "out.nzb")
        r = run_ngpost_conf([stub], work, [src], nzb, conns=2, threads=1,
                            env_extra={"NGPOST_SECOND_ROUND_DELAY_MS": "500", "NGPOST_REPOST_MISSING": "1"})
        out = r.stdout + r.stderr
        check("1 Articles are still missing" in out, "the missing Article was not reported:\n" + out[-1500:])
        check(r.returncode != 0, "exit code 0 although an article is missing")
        check(sum(len(ids) for ids in read_nzb(nzb).values()) == 4, "the nzb has not 4 segments")
    finally:
        stub.stop()


def _post_and_delete(work, repost):
    """--auto --compress --rm_posted with an article that fails everywhere (until the repost if repost is on)"""
    stub = NntpStub(policy=lambda article, attempt: b"441 posting failed"
                    if article.part == 2 and (not repost or stub.gaps < 2) else None).start()
    try:
        folder = os.path.join(work, "in")
        tmp = os.path.join(work, "tmp")
        os.makedirs(folder)
        os.makedirs(tmp)
        src = os.path.join(folder, "del.bin")
        make_file(src, 200_000, 31)
        env = {"NGPOST_SECOND_ROUND_DELAY_MS": "500", "NGPOST_POSTLIST_DUMP": os.path.join(work, "postlist.json")}
        if repost:
            env["NGPOST_REPOST_MISSING"] = "1"
        r = run_ngpost_conf([stub], work, [], os.path.join(work, "out"), conns=2, threads=1,
                            extra=["--auto", folder, "--compress", "--rm_posted"], env_extra=env,
                            conf_extra="TMP_DIR = %s\nRAR_PATH = %s\nRAR_SIZE = 0\n" % (tmp, shutil.which("7z")))
        return r, src, tmp
    finally:
        stub.stop()


def test_originals_kept_when_articles_failed(work):
    # "delete the files once posted" must not delete anything when some articles couldn't be posted,
    # and the archives must stay so the missing articles can be posted again
    if not shutil.which("7z"):
        print("SKIP  (7z is not installed)")
        return
    r, src, tmp = _post_and_delete(work, repost=False)
    out = r.stdout + r.stderr
    check(os.path.exists(src), "the original file was deleted although an article failed:\n" + out[-1500:])
    check(glob.glob(os.path.join(tmp, "*", "*.7z")), "the archive was deleted although an article failed")
    check("have NOT been deleted" in out, "no message about the files that were kept")
    import json
    posts = json.load(open(os.path.join(work, "postlist.json")))["posts"]
    check([p["state"] for p in posts] == ["done_with_errors"], "list of the posts: %s" % [(p["name"], p["state"]) for p in posts])
    check(posts[0]["failed"] > 0, "no failed Article in the list: %s" % posts[0])


def test_repost_cleans_and_deletes_originals(work):
    # once the missing articles are posted: archives removed and (as asked) the original file deleted
    if not shutil.which("7z"):
        print("SKIP  (7z is not installed)")
        return
    r, src, tmp = _post_and_delete(work, repost=True)
    out = r.stdout + r.stderr
    check("All the Articles are now posted" in out, "the repost did not finish cleanly:\n" + out[-1500:])
    check(not os.path.exists(src), "the original file was not deleted after the repost")
    check(not glob.glob(os.path.join(tmp, "*", "*")), "the archive was not deleted after the repost")


# ---------------------------------------------------------------- persistent queue
def queue_entries(work):
    import json
    path = os.path.join(work, "ngPost_queue.json")
    if not os.path.exists(path):
        return []
    with open(path) as f:
        return json.load(f)["posts"]


def start_and_kill(stub, work, inputs, nzb, after, conf_extra="", extra=()):
    """start a post and kill ngPost (SIGKILL, like a crash) once the server has accepted `after` articles"""
    import time
    cmd, env = ngpost_conf_cmd([stub], work, inputs, nzb, conns=1, threads=1, extra=extra, conf_extra=conf_extra)
    proc = subprocess.Popen(cmd, env=env, cwd=work, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    t0 = time.time()
    while len(stub.accepted) < after and time.time() - t0 < 60 and proc.poll() is None:
        time.sleep(0.02)
    check(proc.poll() is None, "ngPost finished before it could be interrupted")
    proc.kill()
    proc.wait()


def slow(article, attempt):
    import time
    time.sleep(0.15)
    return None


def test_queue_resume_after_crash(work):
    # ngPost is killed in the middle of a compressed post: the post stays in the queue, a normal start
    # only says so, and --resume_queue posts it again from the beginning (new archive, nzb overwritten)
    seven = shutil.which("7z")
    if not seven:
        print("SKIP  (7z is not installed)")
        return
    tmp = os.path.join(work, "tmp")
    os.makedirs(tmp)
    conf_extra = "TMP_DIR = %s\nRAR_PATH = %s\nRAR_SIZE = 0\n" % (tmp, seven)
    src = os.path.join(work, "crash.bin")
    data = make_file(src, 600_000, 51)
    nzb = os.path.join(work, "crash.nzb")

    stub = NntpStub(policy=slow).start()
    try:
        start_and_kill(stub, work, [src], nzb, after=3, conf_extra=conf_extra,
                       extra=["--compress", "--rar_name", "crasharch", "--rar_pass", "secret"])
    finally:
        stub.stop()
    entries = queue_entries(work)
    check(len(entries) == 1 and entries[0]["state"] == "waiting", "the interrupted post is not in the queue: %s" % entries)
    check(entries[0]["rarPass"] == "secret", "the archive password was not saved")
    check(os.path.isdir(os.path.join(tmp, "crasharch")), "the archive of the interrupted post is not there (test setup)")

    # a normal post does not touch the waiting post, it only tells about it
    stub = NntpStub().start()
    try:
        other = os.path.join(work, "other.bin")
        make_file(other, 100_000, 52)
        r = run_ngpost_conf([stub], work, [other], os.path.join(work, "other.nzb"), conns=1, threads=1)
        out = r.stdout + r.stderr
        check(r.returncode == 0, "exit code %d" % r.returncode)
        check("--resume_queue" in out, "nothing said about the unfinished post:\n" + out[-1500:])
        check(len(queue_entries(work)) == 1, "the queue changed: %s" % queue_entries(work))
    finally:
        stub.stop()

    # resume
    stub = NntpStub().start()
    try:
        r = run_ngpost_conf([stub], work, [], None, conns=2, threads=1, extra=["--resume_queue"],
                            conf_extra=conf_extra)
        out = r.stdout + r.stderr
        check(r.returncode == 0, "exit code %d\n%s" % (r.returncode, out[-2000:]))
        # (since 1.6 it continues with the archive of the first start when it is still there)
        check("posting again from the beginning" in out or "continuing crash.nzb" in out, "the post was not started again")
        check(queue_entries(work) == [], "the queue is not empty after the post: %s" % queue_entries(work))
        common_checks(stub, nzb, None)
        rebuilt = stub.rebuild_files()
        check(set(rebuilt) == {"crasharch.7z"}, "files on the server: %s" % sorted(rebuilt))
        out_dir = os.path.join(work, "extract")
        os.makedirs(out_dir)
        arch = os.path.join(work, "check.7z")
        with open(arch, "wb") as f:
            f.write(rebuilt["crasharch.7z"])
        subprocess.run([seven, "x", "-psecret", "-o" + out_dir, arch], capture_output=True, check=True)
        with open(os.path.join(out_dir, "crash.bin"), "rb") as f:
            check(sha(f.read()) == sha(data), "the file in the archive is different")
    finally:
        stub.stop()


def test_check_old_posts(work):
    # --check_old: the posts of the history are checked again with a sample of their Articles; a post that
    # disappears gets MISSING in the history and one notification, which is not sent again if it doesn't get worse
    stub = NntpStub().start()
    sink = HttpSink()
    try:
        hist = os.path.join(work, "history.csv")
        base = "POST_HISTORY = %s\nnotify_webhook = http://127.0.0.1:%d/hook\n" % (hist, sink.port)
        for name, seed in (("kept.bin", 61), ("gone.bin", 62)):
            src = os.path.join(work, name)
            make_file(src, 200_000, seed)
            r = run_ngpost_conf([stub], work, [src], os.path.join(work, name.replace(".bin", ".nzb")), conf_extra=base + "notify_ok = off\n")
            check(r.returncode == 0, "post failed\n" + LAST_OUTPUT)
        n = sum(1 for a in stub.accepted.values() if a.name == "gone.bin")
        check(n == 4, "test setup: gone.bin has %d Articles, expected 4" % n)
        sink.requests.clear()
        stub.lost = lambda article, nb: article.name == "gone.bin" and article.part in (1, 2)

        def check_old(days):
            cmd, env = ngpost_conf_cmd([stub], work, [], None, extra=["--check_old"],
                                       conf_extra=base + "check_old_days = %d\ncheck_old_sample = 3\n" % days)
            r = subprocess.run(cmd, env=env, cwd=work, capture_output=True, text=True, timeout=120)
            return r.returncode, r.stdout + r.stderr
        code, out = check_old(0)
        check(code == 1, "exit code %d, expected 1 post with missing Articles\n%s" % (code, out))
        lines = {l.split(";")[1]: l.split(";") for l in open(hist, encoding="utf-8").read().splitlines()[1:]}
        check(lines["kept.nzb"][18] == "OK" and lines["kept.nzb"][19], "kept.nzb: %r" % lines["kept.nzb"])
        check(lines["gone.nzb"][18] == "MISSING (2/3)" and lines["gone.nzb"][19], "gone.nzb: %r" % lines["gone.nzb"])
        gone_ids = [m for m, a in stub.accepted.items() if a.name == "gone.bin"]
        check(sum(stub.stats.get(m, 0) for m in gone_ids) == 3, "not a sample of 3 Articles: %r" % stub.stats)
        import time
        time.sleep(0.5)
        check(len(sink.requests) == 1 and "gone.nzb" in sink.requests[0][1] and "kept.nzb" not in sink.requests[0][1],
              "notification: %r" % sink.requests)

        # checked less than 7 days ago: nothing to do
        code, out = check_old(7)
        check(code == 0 and "no post to check" in out, "a recent check was done again: %d\n%s" % (code, out))
        # checked again, not worse: no new notification
        code, out = check_old(0)
        time.sleep(0.5)
        check(code == 1 and len(sink.requests) == 1, "a second notification for the same missing Articles: %r" % sink.requests)
    finally:
        stub.stop()
        sink.stop()


def test_verify_crash_not_posted_again(work):
    # ngPost is killed while it waits to verify: the upload was finished, so the queue must not keep the post
    # (a restart would post everything again) and the history has it
    import time
    stub = NntpStub().start()
    try:
        hist = os.path.join(work, "history.csv")
        src = os.path.join(work, "vcrash.bin")
        make_file(src, 200_000, 47)
        cmd, env = ngpost_conf_cmd([stub], work, [src], os.path.join(work, "vcrash.nzb"), conns=1, threads=1,
                                   conf_extra="VERIFY_POSTS = on\nVERIFY_WAIT = 60\nPOST_HISTORY = %s\n" % hist)
        proc = subprocess.Popen(cmd, env=env, cwd=work, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
        out, t0 = "", time.time()
        while time.time() - t0 < 60 and proc.poll() is None:
            line = proc.stdout.readline()
            out += line
            if "Verification" in line:
                break
        check(proc.poll() is None, "ngPost finished before the verification\n" + out)
        time.sleep(0.5)
        proc.kill()
        proc.wait()
        check(queue_entries(work) == [], "the uploaded post is still in the queue: %s" % queue_entries(work))
        # and it is in the history (written when the upload ended), as not checked
        f = last_history(hist)
        check(f[1] == "vcrash.nzb" and f[18].startswith("NOT CHECKED"), "history line: %r" % f)
    finally:
        stub.stop()


def kill_during_upload(stub, work, inputs, nzb, after, conf_extra="", extra=()):
    """start a post, let it save its progress often, and kill ngPost (like a crash) after `after` articles"""
    import time
    cmd, env = ngpost_conf_cmd([stub], work, inputs, nzb, conns=1, threads=1, extra=extra, conf_extra=conf_extra,
                               env_extra={"NGPOST_PROGRESS_SAVE_MS": "100"})
    proc = subprocess.Popen(cmd, env=env, cwd=work, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    t0 = time.time()
    while len(stub.accepted) < after and time.time() - t0 < 60 and proc.poll() is None:
        time.sleep(0.02)
    time.sleep(0.4)  # at least one save of the progress after `after` articles
    check(proc.poll() is None, "ngPost finished before it could be interrupted")
    proc.kill()
    proc.wait()


def test_queue_continue_after_crash(work):
    # ngPost is killed in the middle of a post: --resume_queue continues it, only the Articles that were not
    # saved as posted are sent, and the nzb lists all the Articles (the old ones and the new ones)
    stub = NntpStub(policy=slow).start()
    try:
        src = os.path.join(work, "cont.bin")
        data = make_file(src, 600_000, 71)
        nzb = os.path.join(work, "cont.nzb")
        kill_during_upload(stub, work, [src], nzb, after=5)
        entries = queue_entries(work)
        check(len(entries) == 1 and "progress" in entries[0], "no progress in the queue: %s" % entries)
        saved = sum(len(f["posted"]) for f in entries[0]["progress"]["files"])
        check(saved >= 5, "only %d Articles saved as posted" % saved)
        import time
        time.sleep(0.5)  # an Article that was being sent when ngPost was killed is accepted now
        before = len(stub.accepted)

        stub.policy = lambda article, attempt: None
        r = run_ngpost_conf([stub], work, [], None, conns=2, threads=1, extra=["--resume_queue"])
        out = r.stdout + r.stderr
        check(r.returncode == 0, "exit code %d\n%s" % (r.returncode, out[-2000:]))
        check("continuing cont.nzb where it stopped (%d Articles" % saved in out, "not continued:\n" + out[-2000:])
        check(queue_entries(work) == [], "the queue is not empty: %s" % queue_entries(work))
        n = len(stub.accepted) - before
        check(n == 12 - saved, "%d Articles posted after the restart, expected %d" % (n, 12 - saved))
        ids = [i for l in read_nzb(nzb).values() for i in l]
        check(len(ids) == 12 and all(i in stub.accepted for i in ids), "the nzb is not complete: %d segments" % len(ids))
        parts = sorted(stub.accepted[i].part for i in ids)
        check(parts == list(range(1, 13)), "parts in the nzb: %s" % parts)
        check(stub.rebuild_files().get("cont.bin") == data or
              b"".join(stub.accepted[i].data for i in sorted(ids, key=lambda i: stub.accepted[i].part)) == data,
              "the file rebuilt from the nzb is different")
    finally:
        stub.stop()


def test_queue_continue_compressed(work):
    # a compressed post continues with the archive of the first start: no new compression, same archive name
    seven = shutil.which("7z")
    if not seven:
        print("SKIP  (7z is not installed)")
        return
    tmp = os.path.join(work, "tmp")
    os.makedirs(tmp)
    conf_extra = "TMP_DIR = %s\nRAR_PATH = %s\nRAR_SIZE = 0\n" % (tmp, seven)
    stub = NntpStub(policy=slow).start()
    try:
        src = os.path.join(work, "contz.bin")
        data = make_file(src, 600_000, 72)
        nzb = os.path.join(work, "contz.nzb")
        kill_during_upload(stub, work, [src], nzb, after=4, conf_extra=conf_extra,
                           extra=["--compress", "--rar_name", "contarch", "--rar_pass", "secret"])
        stub.policy = lambda article, attempt: None
        r = run_ngpost_conf([stub], work, [], None, conns=2, threads=1, extra=["--resume_queue"], conf_extra=conf_extra)
        out = r.stdout + r.stderr
        check(r.returncode == 0, "exit code %d\n%s" % (r.returncode, out[-2000:]))
        check("Continuing the post" in out and "Compressing" not in out, "compressed again:\n" + out[-2000:])
        ids = [i for l in read_nzb(nzb).values() for i in l]
        check(all(i in stub.accepted for i in ids), "the nzb has Articles the server doesn't have")
        arch = b"".join(stub.accepted[i].data for i in sorted(ids, key=lambda i: stub.accepted[i].part))
        out_dir = os.path.join(work, "extract")
        os.makedirs(out_dir)
        path = os.path.join(work, "check.7z")
        with open(path, "wb") as f:
            f.write(arch)
        subprocess.run([seven, "x", "-psecret", "-o" + out_dir, path], capture_output=True, check=True)
        with open(os.path.join(out_dir, "contz.bin"), "rb") as f:
            check(f.read() == data, "the file in the archive is different")
        check(not os.path.exists(os.path.join(tmp, "contarch")), "the archive was not deleted at the end")
    finally:
        stub.stop()


def test_backup_server(work):
    # a backup server is not used while the main server works; when the main server goes down (or refuses the
    # logins), the post continues on the backup server by itself and the nzb is complete
    main = NntpStub().start()
    backup = NntpStub(backup=True).start()
    try:
        src = os.path.join(work, "ok.bin")
        data = make_file(src, 300_000, 81)
        r = run_ngpost_conf([main, backup], work, [src], os.path.join(work, "ok.nzb"))
        check(r.returncode == 0, "post failed\n" + LAST_OUTPUT)
        check(len(backup.accepted) == 0 and backup._nconn == 0, "the backup server was used while the main one works")
    finally:
        main.stop()
        backup.stop()

    main = NntpStub(policy=slow, die_after=4).start()
    backup = NntpStub(backup=True).start()
    try:
        src = os.path.join(work, "down.bin")
        data = make_file(src, 600_000, 82)
        nzb = os.path.join(work, "down.nzb")
        r = run_ngpost_conf([main, backup], work, [src], nzb, conns=2, threads=1)
        out = r.stdout + r.stderr
        check("continues on the backup server" in out, "no switch to the backup server:\n" + out[-2500:])
        check(len(backup.accepted) > 0, "nothing posted on the backup server")
        both = merged_accepted([main, backup])
        ids = [i for l in read_nzb(nzb).values() for i in l]
        check(len(ids) == 12 and all(i in both.accepted for i in ids), "the nzb is not complete:\n" + out[-2500:])
        arts = sorted((both.accepted[i] for i in ids), key=lambda a: a.part)
        check(b"".join(a.data for a in arts) == data, "the file rebuilt from the nzb is different")
    finally:
        main.stop()
        backup.stop()

    main = NntpStub(refuse_logins=1000).start()
    backup = NntpStub(backup=True).start()
    try:
        src = os.path.join(work, "refused.bin")
        data = make_file(src, 300_000, 83)
        nzb = os.path.join(work, "refused.nzb")
        r = run_ngpost_conf([main, backup], work, [src], nzb, conns=2, threads=1)
        out = r.stdout + r.stderr
        check("continues on the backup server" in out and len(main.accepted) == 0, "no switch after refused logins:\n" + out[-2500:])
        common_checks(backup, nzb, {"refused.bin": data})
    finally:
        main.stop()
        backup.stop()


def test_speed_test(work):
    # --speed_test: posts random Articles in alt.binaries.test with 1, 2, 4, 8 connections; a server that sends
    # 300 KB/s per connection and 900 KB/s in all is full with 4 connections (8 bring nothing): 4 is the advice
    stub = NntpStub(rate=300_000, total_rate=900_000).start()
    try:
        cmd, env = ngpost_conf_cmd([stub], work, [], None, conns=8, extra=["--speed_test"],
                                   env_extra={"NGPOST_SPEEDTEST_STEP_MS": "2000"})
        r = subprocess.run(cmd, env=env, cwd=work, capture_output=True, text=True, timeout=120)
        out = r.stdout + r.stderr
        check(r.returncode == 0, "exit code %d\n%s" % (r.returncode, out))
        speeds = {int(c): float(v.replace(",", ".")) for c, v in re.findall(r"(\d+) connection\(s\): ([\d.,]+) MB/s", out)}
        check(sorted(speeds) == [1, 2, 4, 8], "steps: %s\n%s" % (speeds, out))
        check(speeds[1] < speeds[2] < speeds[4] and speeds[8] < speeds[4] * 1.15, "speeds: %s" % speeds)
        # 4 connections are what the server needs; on a slow or busy machine (CI) the speed of 4 can fall just under
        # 90 % of the best one and 8 is advised: that is right too, as long as 4 was clearly not as fast as the best
        m = re.search(r"advice: (\d+) connection\(s\) \(now 8\)", out)
        check(m is not None, "advice:\n" + out)
        advised = int(m.group(1))
        check(advised == 4 or (advised == 8 and speeds[4] < 0.95 * max(speeds.values())), "advice %d with the speeds %s:\n%s" % (advised, speeds, out))
        check(stub.accepted and all(a.groups == "alt.binaries.test" for a in stub.accepted.values()),
              "Articles posted elsewhere than alt.binaries.test")
        check(all(not a.errors for a in stub.accepted.values()), "invalid yEnc Articles: %s" % [a.errors for a in stub.accepted.values()][:3])
    finally:
        stub.stop()

    # a server that accepts only 3 connections: the test stops there and says so
    stub = NntpStub(max_conns=3).start()
    try:
        cmd, env = ngpost_conf_cmd([stub], work, [], None, conns=8, extra=["--speed_test"],
                                   env_extra={"NGPOST_SPEEDTEST_STEP_MS": "500"})
        r = subprocess.run(cmd, env=env, cwd=work, capture_output=True, text=True, timeout=120)
        out = r.stdout + r.stderr
        check("the server accepted only 3 connection(s)" in out and "8 connection(s):" not in out, "limit not seen:\n" + out)
        check("advice:" in out, "no advice:\n" + out)
    finally:
        stub.stop()


def test_queue_file_gone(work):
    # the file of an unfinished post has been deleted: the post is dropped with a clear message
    src = os.path.join(work, "gone.bin")
    make_file(src, 400_000, 53)
    stub = NntpStub(policy=slow).start()
    try:
        start_and_kill(stub, work, [src], os.path.join(work, "gone.nzb"), after=2)
    finally:
        stub.stop()
    check(len(queue_entries(work)) == 1, "the interrupted post is not in the queue")
    os.remove(src)
    stub = NntpStub().start()
    try:
        r = run_ngpost_conf([stub], work, [], None, extra=["--resume_queue"])
        out = r.stdout + r.stderr
        check("not there anymore" in out, "no message about the missing file:\n" + out[-1500:])
        check(queue_entries(work) == [], "the post is still in the queue")
        check(len(stub.accepted) == 0, "something was posted")
    finally:
        stub.stop()


def test_queue_missing_articles(work):
    # a post ends with an Article that couldn't be posted: it is kept in the queue as "missing",
    # and --resume_queue posts only that Article and fixes the nzb
    stub1 = NntpStub(policy=lambda article, attempt: b"441 posting failed" if article.part == 2 else None).start()
    src = os.path.join(work, "miss.bin")
    data = make_file(src, 200_000, 54)
    nzb = os.path.join(work, "miss.nzb")
    try:
        r = run_ngpost_conf([stub1], work, [src], nzb, conns=2, threads=1,
                            env_extra={"NGPOST_SECOND_ROUND_DELAY_MS": "500"})
        check(r.returncode != 0, "exit code 0 although an article failed")
    finally:
        stub1.stop()
    entries = queue_entries(work)
    check(len(entries) == 1 and entries[0]["state"] == "missing", "the missing Article is not in the queue: %s" % entries)

    stub2 = NntpStub().start()
    try:
        r = run_ngpost_conf([stub2], work, [], None, extra=["--resume_queue"])
        out = r.stdout + r.stderr
        check(r.returncode == 0, "exit code %d\n%s" % (r.returncode, out[-2000:]))
        check("1 missing Articles posted" in out, "the missing Article was not posted:\n" + out[-1500:])
        check(len(stub2.accepted) == 1, "%d articles posted, expected 1" % len(stub2.accepted))
        check(queue_entries(work) == [], "the queue is not empty")
        both = merged_accepted([stub1, stub2])
        common_checks(both, nzb, {"miss.bin": data})
    finally:
        stub2.stop()


def test_queue_used_by_another_ngpost(work):
    # two ngPost with the same config: only the first one uses the queue
    import time
    src = os.path.join(work, "first.bin")
    make_file(src, 400_000, 55)
    stub = NntpStub(policy=slow).start()
    cmd, env = ngpost_conf_cmd([stub], work, [src], os.path.join(work, "first.nzb"), conns=1, threads=1)
    first = subprocess.Popen(cmd, env=env, cwd=work, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    try:
        t0 = time.time()
        while len(stub.accepted) < 1 and time.time() - t0 < 30:
            time.sleep(0.02)
        second = os.path.join(work, "second.bin")
        make_file(second, 60_000, 56)
        r = run_ngpost_conf([stub], work, [second], os.path.join(work, "second.nzb"), conns=1, threads=1)
        out = r.stdout + r.stderr
        check(r.returncode == 0, "exit code %d" % r.returncode)
        check("used by another ngPost" in out, "no message about the queue in use:\n" + out[-1500:])
        entries = queue_entries(work)
        check(len(entries) == 1 and entries[0]["files"] == [src], "the second ngPost wrote in the queue: %s" % entries)
    finally:
        first.kill()
        first.wait()
        stub.stop()


def test_phase_durations(work):
    # a compressed post tells how long each phase took, a plain post has no such summary
    seven = shutil.which("7z")
    if not seven:
        print("SKIP  (7z is not installed)")
        return
    tmp = os.path.join(work, "tmp")
    os.makedirs(tmp)
    conf_extra = "TMP_DIR = %s\nRAR_PATH = %s\nRAR_SIZE = 0\n" % (tmp, seven)
    src = os.path.join(work, "dur.bin")
    make_file(src, 300_000, 61)
    stub = NntpStub().start()
    try:
        r = run_ngpost_conf([stub], work, [src], os.path.join(work, "dur.nzb"), conns=1, threads=1,
                            conf_extra=conf_extra, extra=["--compress", "--rar_name", "durarch"])
        out = r.stdout + r.stderr
        check(r.returncode == 0, "exit code %d" % r.returncode)
        check("Compression done in" in out, "no end of compression line:\n" + out[-1500:])
        check("Compression " in out and "Upload " in out and "Total " in out,
              "no summary of the durations:\n" + out[-1500:])

        plain = os.path.join(work, "plain.bin")
        make_file(plain, 100_000, 62)
        r = run_ngpost_conf([stub], work, [plain], os.path.join(work, "plain.nzb"), conns=1, threads=1)
        out = r.stdout + r.stderr
        check(r.returncode == 0, "exit code %d" % r.returncode)
        check("Total " not in out, "a plain post should not print the summary:\n" + out[-1500:])
    finally:
        stub.stop()


def test_progress_line_has_eta(work):
    # the progress line of the command line tells the remaining time (smoothed on the last seconds)
    src = os.path.join(work, "eta.bin")
    make_file(src, 1_000_000, 71)
    stub = NntpStub(policy=slow).start()
    try:
        r = run_ngpost_conf([stub], work, [src], os.path.join(work, "eta.nzb"), conns=1, threads=1,
                            extra=["--disp_progress", "BAR"])
        out = r.stdout + r.stderr
        check(r.returncode == 0, "exit code %d" % r.returncode)
        check("ETA " in out, "no remaining time in the progress line:\n" + out[-1500:])
        check("nan" not in out.lower(), "invalid number in the progress line:\n" + out[-1500:])
        check("100 %" in out, "the progress line did not reach 100 %:\n" + out[-1500:])
    finally:
        stub.stop()


def test_groups_are_cleaned(work):
    # spaces around the groups, empty names and doubles are removed (a space in a group name is refused by the server)
    import re
    src = os.path.join(work, "grp.bin")
    make_file(src, 100_000, 81)
    nzb = os.path.join(work, "grp.nzb")
    stub = NntpStub().start()
    try:
        r = run_ngpost_conf([stub], work, [src], nzb, conns=1, threads=1,
                            extra=["-g", "alt.test.one, alt.test.two ,, alt.test.one"])
        check(r.returncode == 0, "exit code %d" % r.returncode)
        groups = sorted(set(re.findall(r"<group>(.*?)</group>", open(nzb).read())))
        check(groups == ["alt.test.one", "alt.test.two"], "groups in the nzb: %s" % groups)
        for art in stub.accepted.values():
            check(all(g == g.strip() and g for g in art.groups), "group with a space: %s" % art.groups)
    finally:
        stub.stop()


def test_latency_is_measured(work):
    # the end of a post tells the round trip (POST -> 340): about the delay of the server, not of the size of the data
    import re

    def median_round_trip(delay, name, seed):
        src = os.path.join(work, name + ".bin")
        make_file(src, 200_000, seed)
        stub = NntpStub(post_delay=delay).start()
        try:
            r = run_ngpost_conf([stub], work, [src], os.path.join(work, name + ".nzb"), conns=1, threads=1)
            out = r.stdout + r.stderr
            check(r.returncode == 0, "exit code %d" % r.returncode)
            m = re.search(r"Latency \(median.*?round trip ([0-9.]+) ms", out)
            check(m is not None, "no latency line:\n" + out[-1500:])
            return float(m.group(1))
        finally:
            stub.stop()

    near = median_round_trip(0, "near", 91)
    far = median_round_trip(0.3, "far", 92)
    check(near < 200, "round trip of a near server: %s ms" % near)
    check(250 <= far < 1500, "round trip of a server with a delay of 300 ms: %s ms" % far)


def test_help_pages(work):
    # the pages of the Help section: titled, linked together, and all embedded in the program
    import re
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    help_dir = os.path.join(root, "src", "resources", "help")
    en = sorted(f for f in os.listdir(os.path.join(help_dir, "en")) if f.endswith(".md"))
    check(len(en) >= 13, "only %d pages" % len(en))
    qrc = open(os.path.join(root, "src", "resources", "resources.qrc")).read()
    for lang in sorted(os.listdir(help_dir)):
        for f in sorted(os.listdir(os.path.join(help_dir, lang))):
            text = open(os.path.join(help_dir, lang, f), encoding="utf-8").read()
            check("<file>help/%s/%s</file>" % (lang, f) in qrc, "%s/%s is not in resources.qrc" % (lang, f))
            check(text.lstrip().startswith("# "), "%s/%s has no title" % (lang, f))
            if lang != "en":
                check(f in en, "%s/%s has no English page" % (lang, f))
            if lang != "en" and f in en:
                # a translation has the same structure as the English page: same sections, same links, same code blocks
                src = open(os.path.join(help_dir, "en", f), encoding="utf-8").read()
                check(len(re.findall(r"^#{1,3} ", text, re.M)) == len(re.findall(r"^#{1,3} ", src, re.M)), "%s/%s has not the same headings as the English page" % (lang, f))
                check(re.findall(r"\]\(([^)]+)\)", text) == re.findall(r"\]\(([^)]+)\)", src), "%s/%s has not the same links as the English page" % (lang, f))
                check(re.findall(r"^    \S.*$", text, re.M) == re.findall(r"^    \S.*$", src, re.M), "%s/%s has not the same command examples as the English page" % (lang, f))
            for link in re.findall(r"\]\(([^)]+)\)", text):
                if not link.startswith("http"):
                    check(link in en, "%s/%s links to a missing page: %s" % (lang, f, link))


def test_feedback_forms(work):
    # the Feedback window opens a prefilled issue: its template names and field ids must exist in the issue forms
    import re
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    code = open(os.path.join(root, "src", "hmi", "FeedbackDialog.cpp"), encoding="utf-8").read()
    templates = re.findall(r'"(\w+\.yml)"', code)
    check(sorted(templates) == ["bug_report.yml", "feature_request.yml"], "templates used: %s" % templates)
    fields = re.findall(r'addQueryItem\("(?!template)([a-z]+)"', code)
    check(sorted(fields) == ["system", "version"], "prefilled fields: %s" % fields)
    for t in templates:
        form = open(os.path.join(root, ".github", "ISSUE_TEMPLATE", t), encoding="utf-8").read()
        ids = re.findall(r"^\s+id: (\w+)", form, re.M)
        for f in fields:
            check(f in ids, "%s has no field '%s'" % (t, f))
        check(re.search(r"^name: .+", form, re.M) and re.search(r"^description: .+", form, re.M), "%s: name/description missing" % t)
    cfg = open(os.path.join(root, ".github", "ISSUE_TEMPLATE", "config.yml"), encoding="utf-8").read()
    check("blank_issues_enabled: false" in cfg, "blank issues are not disabled")


def test_duplicate_is_skipped(work):
    # a post already in the history (same nzb name and size) is skipped, unless --allow_repost; a different size is posted
    stub = NntpStub().start()
    try:
        src = os.path.join(work, "movie.bin")
        make_file(src, 200_000, 7)
        hist = os.path.join(work, "history.csv")
        nzb = os.path.join(work, "out.nzb")
        conf = os.path.join(work, "dup.conf")
        with open(conf, "w") as f:
            f.write("POST_HISTORY = %s\n" % hist)
        extra = ["--conf", conf]
        r = run_ngpost(stub, work, [src], nzb, extra=extra)
        check(r.returncode == 0 and os.path.exists(hist), "first post failed\n%s%s" % (r.stdout, r.stderr))
        nb = len(stub.accepted)
        check(nb > 0, "nothing posted")

        os.remove(nzb)
        r = run_ngpost(stub, work, [src], nzb, extra=extra, timeout=30)
        check("already in the history" in LAST_OUTPUT, "no skip message\n" + LAST_OUTPUT)
        check(len(stub.accepted) == nb and not os.path.exists(nzb), "the duplicate was posted")

        r = run_ngpost(stub, work, [src], nzb, extra=extra + ["--allow_repost"])
        check(r.returncode == 0 and len(stub.accepted) == 2 * nb, "--allow_repost did not post again\n" + LAST_OUTPUT)

        make_file(src, 200_001, 8)   # same name, other size: not the same post
        r = run_ngpost(stub, work, [src], nzb, extra=extra)
        check(len(stub.accepted) > 2 * nb, "a different size was skipped\n" + LAST_OUTPUT)

        # a compressed post is recognised too (the history keeps the size of the original files, not of the archives)
        seven = shutil.which("7z")
        if seven:
            tmp = os.path.join(work, "tmp")
            os.makedirs(tmp)
            conf_extra = "POST_HISTORY = %s\nTMP_DIR = %s\nRAR_PATH = %s\nRAR_SIZE = 0\n" % (hist, tmp, seven)
            clip = os.path.join(work, "clip.bin")
            make_file(clip, 150_000, 9)
            nzb2 = os.path.join(work, "clip.nzb")
            cextra = ["--compress", "--rar_name", "cliparch"]
            r = run_ngpost_conf([stub], work, [clip], nzb2, conns=1, threads=1, conf_extra=conf_extra, extra=cextra)
            check(r.returncode == 0, "compressed post failed\n" + LAST_OUTPUT)
            nb2 = len(stub.accepted)
            os.remove(nzb2)
            r = run_ngpost_conf([stub], work, [clip], nzb2, conns=1, threads=1, conf_extra=conf_extra, extra=cextra, timeout=30)
            check("already in the history" in LAST_OUTPUT and len(stub.accepted) == nb2,
                  "the compressed duplicate was not skipped\n" + LAST_OUTPUT)
    finally:
        stub.stop()


def test_history_columns(work):
    # the history keeps the servers used, the options and how the post was started (columns added in 1.4 for the statistics);
    # the lines written before stay valid and are left as they are
    stub = NntpStub().start()
    try:
        hist = os.path.join(work, "history.csv")
        old = "2026/01/02 03:04:05;old.nzb;1.00 MB;5.00 MB/s;;;alt.binaries.test;me@x;OK;1;00:00:01;/x/old.nzb;1000\n"
        with open(hist, "w", encoding="utf-8") as f:
            f.write(old)
        conf = os.path.join(work, "cols.conf")
        with open(conf, "w") as f:
            f.write("POST_HISTORY = %s\n" % hist)
        src = os.path.join(work, "cols.bin")
        make_file(src, 150_000, 31)
        r = run_ngpost(stub, work, [src], os.path.join(work, "cols.nzb"), extra=["--conf", conf])
        check(r.returncode == 0, "post failed\n" + LAST_OUTPUT)
        lines = open(hist, encoding="utf-8").read().splitlines()
        check(lines[0] + "\n" == old, "the old line was changed: %s" % lines[0])
        check(len(lines) == 2, "expected the old line and one more, got %d" % len(lines))
        f = lines[1].split(";")
        check(len(f) == 21, "expected 21 columns, got %d: %s" % (len(f), lines[1]))
        check(f[20] == "", "NZB sent column of a post with no destination: %r" % f[20])
        check(f[19] == "", "last check column of a new post: %r" % f[19])
        check(f[18] == "", "verified column of a post not verified: %r" % f[18])
        # column added in 1.6: the original files (to post again), '|' between the paths
        check(f[17] == os.path.abspath(src), "source column: %r" % f[17])
        check(f[16].isdigit() and int(f[16]) >= 150_000, "bytes column: %r" % f[16])
        check(f[13] == "127.0.0.1", "servers column: %r" % f[13])
        check(f[14] == "none", "options column: %r" % f[14])
        check(f[15] == "cli", "kind column: %r" % f[15])

        # a path with the separators in it stays one field and can be read back
        odd = os.path.join(work, "od;d|na%me.bin")
        make_file(odd, 100_000, 33)
        r = run_ngpost(stub, work, [odd], os.path.join(work, "odd.nzb"), extra=["--conf", conf])
        check(r.returncode == 0, "post with a strange name failed\n" + LAST_OUTPUT)
        f = open(hist, encoding="utf-8").read().splitlines()[-1].split(";")
        check(len(f) == 21 and "|" not in f[17] and f[17].count("%") == 3, "escaped source: %r" % f)
        check(urllib.parse.unquote(f[17]) == os.path.abspath(odd), "decoded source: %r" % f[17])

        seven = shutil.which("7z")
        if seven:  # a compressed post with a password
            tmp = os.path.join(work, "tmp")
            os.makedirs(tmp)
            conf_extra = "POST_HISTORY = %s\nTMP_DIR = %s\nRAR_PATH = %s\nRAR_SIZE = 0\n" % (hist, tmp, seven)
            clip = os.path.join(work, "colsclip.bin")
            make_file(clip, 120_000, 32)
            r = run_ngpost_conf([stub], work, [clip], os.path.join(work, "colsclip.nzb"), conns=1, threads=1, conf_extra=conf_extra,
                                extra=["--compress", "--rar_name", "colsarch", "--rar_pass", "secret"])
            check(r.returncode == 0, "compressed post failed\n" + LAST_OUTPUT)
            f = open(hist, encoding="utf-8").read().splitlines()[-1].split(";")
            check(len(f) == 21 and f[14] == "compress+password", "options of a compressed post: %r" % f)
    finally:
        stub.stop()


VERIFY_CONF = "VERIFY_POSTS = on\nVERIFY_WAIT = 0\n"


def last_history(hist):
    return open(hist, encoding="utf-8").read().splitlines()[-1].split(";")


def test_history_password_without_archive(work):
    # a password given without compression is written in the NZB: the history keeps it too (it showed nothing before 1.7.3)
    stub = NntpStub().start()
    try:
        hist = os.path.join(work, "history.csv")
        conf = os.path.join(work, "pass.conf")
        with open(conf, "w") as f:
            f.write("POST_HISTORY = %s\n" % hist)
        src = os.path.join(work, "nopack.bin")
        make_file(src, 120_000, 37)
        nzb = os.path.join(work, "nopack.nzb")
        r = run_ngpost(stub, work, [src], nzb, extra=["--conf", conf, "--rar_pass", "Secret42"])
        check(r.returncode == 0, "post failed\n" + LAST_OUTPUT)
        check('<meta type="password">Secret42</meta>' in open(nzb, encoding="utf-8").read(), "no password in the NZB")
        f = open(hist, encoding="utf-8").read().splitlines()[-1].split(";")
        check(f[4] == "", "archive column of a post without archive: %r" % f[4])
        check(f[5] == "Secret42", "password column: %r" % f[5])
    finally:
        stub.stop()


def test_nzb_password_xml_characters(work):
    # a password with & < > " must not break the XML of the NZB (it was written as it is: the NZB could not be read)
    import xml.etree.ElementTree as ET
    stub = NntpStub().start()
    try:
        src = os.path.join(work, "xmlpass.bin")
        make_file(src, 60_000, 41)
        nzb = os.path.join(work, "xmlpass.nzb")
        password = 'a&b<c>d"e\'f'
        r = run_ngpost(stub, work, [src], nzb, extra=["--rar_pass", password])
        check(r.returncode == 0, "post failed\n" + LAST_OUTPUT)
        root = ET.parse(nzb).getroot()          # not valid XML before the fix
        ns = {"n": "http://www.newzbin.com/DTD/2003/nzb"}
        metas = {m.get("type"): m.text for m in root.findall("n:head/n:meta", ns)}
        check(metas.get("password") == password, "password read back: %r" % metas.get("password"))
    finally:
        stub.stop()


def test_verify_ok(work):
    # verification on: every Article is asked to the server (STAT) and the history says OK
    stub = NntpStub().start()
    try:
        hist = os.path.join(work, "history.csv")
        src = os.path.join(work, "verif.bin")
        data = make_file(src, 300_000, 41)
        nzb = os.path.join(work, "verif.nzb")
        r = run_ngpost_conf([stub], work, [src], nzb, conf_extra=VERIFY_CONF + "POST_HISTORY = %s\n" % hist)
        out = r.stdout + r.stderr
        check(r.returncode == 0, "post failed\n" + LAST_OUTPUT)
        common_checks(stub, nzb, {"verif.bin": data})
        ids = [i for l in read_nzb(nzb).values() for i in l]
        check(all(stub.stats.get(i) == 1 for i in ids), "not every Article was checked once: %r" % stub.stats)
        check("Verification done" in out, "no verification message\n" + out[-1500:])
        f = last_history(hist)
        check(len(f) == 21 and f[18] == "OK", "verified column: %r" % f)
    finally:
        stub.stop()


def test_verify_missing_is_posted_again(work):
    # the server accepts an Article but doesn't keep it: the verification finds it (after its tries),
    # posts it again by itself, fixes the nzb, and the history ends with OK (1 posted again)
    first = {}

    def lost(article, nb):
        key = (article.name, article.part)
        first.setdefault(key, article.msg_id)
        return article.part == 2 and first[key] == article.msg_id
    stub = NntpStub(lost=lost).start()
    try:
        hist = os.path.join(work, "history.csv")
        src = os.path.join(work, "lost.bin")
        data = make_file(src, 300_000, 42)
        nzb = os.path.join(work, "lost.nzb")
        watch = os.path.join(work, "watch")
        r = run_ngpost_conf([stub], work, [src], nzb,
                            conf_extra=VERIFY_CONF + "VERIFY_TRIES = 2\nPOST_HISTORY = %s\nnzb_copy = ON\nnzb_copy_folder = %s\n" % (hist, watch))
        out = r.stdout + r.stderr
        # after the post: the NZB is copied once, after the missing Article is posted again (the fixed NZB)
        copies = glob.glob(os.path.join(watch, "*.nzb"))
        check(len(copies) == 1 and open(copies[0], "rb").read() == open(nzb, "rb").read(),
              "the fixed NZB was not copied once: %s\n%s" % (copies, out[-2000:]))
        check("1 Article(s) on" in out and "missing on the server" in out, "the missing Article was not found\n" + out[-2000:])
        check("1 missing Articles posted" in out, "the missing Article was not posted again\n" + out[-2000:])
        lost_ids = [m for m, a in stub.accepted.items() if a.part == 2 and first.get((a.name, 2)) == m]
        check(len(lost_ids) == 1 and stub.stats.get(lost_ids[0]) == 2, "the lost Article was not asked twice: %r" % stub.stats)
        ids = [i for l in read_nzb(nzb).values() for i in l]
        check(lost_ids[0] not in ids, "the nzb still has the lost Article")
        check(all(i in stub.accepted for i in ids), "the nzb has an Article the server doesn't have")
        f = last_history(hist)
        check(f[18] == "OK (1 posted again)", "verified column: %r" % f)
        check(len(open(hist, encoding="utf-8").read().splitlines()) == 2, "the history must have the header and one line")
    finally:
        stub.stop()


def test_verify_on_another_server(work):
    # a server used only to check (disabled for the upload, nzbCheck = true): it is the one asked, not the
    # server of the upload. If it doesn't have the post yet, the Articles are missing (no repost asked here)
    up = NntpStub().start()
    other = NntpStub(nzbcheck=True, enabled=False).start()
    try:
        hist = os.path.join(work, "history.csv")
        conf = VERIFY_CONF + "VERIFY_TRIES = 1\nVERIFY_REPOST = off\nPOST_HISTORY = %s\n" % hist
        src = os.path.join(work, "far.bin")
        make_file(src, 200_000, 43)
        r = run_ngpost_conf([up, other], work, [src], os.path.join(work, "far.nzb"), conf_extra=conf)
        check(len(other.accepted) == 0, "the server for the check was used for the upload")
        check(not up.stats, "the server of the upload was asked instead of the other one")
        f = last_history(hist)
        n = len(up.accepted)
        check(f[18] == "MISSING (%d/%d)" % (n, n), "verified column: %r\n%s" % (f, LAST_OUTPUT[-1500:]))
        check("missing Articles posted" not in r.stdout + r.stderr, "a repost was made although verify_repost is off")

        # once the post has spread to the other server, it is found there
        other.peers = [up]
        src2 = os.path.join(work, "far2.bin")
        make_file(src2, 200_000, 44)
        run_ngpost_conf([up, other], work, [src2], os.path.join(work, "far2.nzb"), conf_extra=conf)
        check(last_history(hist)[18] == "OK", "verified column after propagation: %r" % last_history(hist))
        check(not up.stats, "the server of the upload was asked")
    finally:
        up.stop()
        other.stop()


def test_verify_server_unreachable(work):
    # the server of the check is down: the Articles are "not checked", never OK
    up = NntpStub().start()
    down = NntpStub(nzbcheck=True, enabled=False).start()
    down.stop()
    try:
        hist = os.path.join(work, "history.csv")
        src = os.path.join(work, "down.bin")
        make_file(src, 200_000, 45)
        run_ngpost_conf([up, down], work, [src], os.path.join(work, "down.nzb"),
                        conf_extra=VERIFY_CONF + "VERIFY_TRIES = 1\nPOST_HISTORY = %s\n" % hist)
        n = len(up.accepted)
        f = last_history(hist)
        check(f[18] == "NOT CHECKED (%d/%d)" % (n, n), "verified column: %r\n%s" % (f, LAST_OUTPUT[-1500:]))
    finally:
        up.stop()


def test_check_nzb_command_line(work):
    # --check: exit code 0 when everything is there, else the number of Articles missing or not checked
    stub = NntpStub().start()
    try:
        src = os.path.join(work, "chk.bin")
        make_file(src, 300_000, 46)
        nzb = os.path.join(work, "chk.nzb")
        r = run_ngpost_conf([stub], work, [src], nzb)
        check(r.returncode == 0, "post failed\n" + LAST_OUTPUT)
        n = sum(len(l) for l in read_nzb(nzb).values())

        def run_check(stubs):
            cmd, env = ngpost_conf_cmd(stubs, work, [], None, extra=["--check", nzb])
            r = subprocess.run(cmd, env=env, cwd=work, capture_output=True, text=True, timeout=120)
            return r.returncode, r.stdout + r.stderr
        code, out = run_check([stub])
        check(code == 0, "check of a complete post: exit code %d\n%s" % (code, out))
        stub.lost = lambda article, nb: article.part == 1
        code, out = run_check([stub])
        check(code == 1, "one Article lost: exit code %d\n%s" % (code, out))
        stub.stop()
        code, out = run_check([stub])
        check(code == n, "server down: exit code %d, expected %d (not checked is not OK)\n%s" % (code, n, out))
    finally:
        stub.stop()


def test_nfo_file(work):
    # the NFO: next to the nzb, with the password only if asked, in the post if asked, no names when they are hidden
    stub = NntpStub().start()
    try:
        folder = os.path.join(work, "album")
        os.makedirs(folder)
        make_file(os.path.join(folder, "track1.dat"), 120_000, 21)
        make_file(os.path.join(folder, "track2.dat"), 80_000, 22)
        single = os.path.join(work, "movie.bin")
        make_file(single, 100_000, 23)
        text = os.path.join(work, "note.txt")
        with open(text, "w") as f:
            f.write("Hello from the poster\nsecond line")

        # 1. next to the nzb, not in the post, with the free text
        nzb = os.path.join(work, "one.nzb")
        r = run_ngpost(stub, work, [single, folder], nzb, extra=["--nfo_style", "classic", "--gen_nfo", "--nfo_text", text])
        check(r.returncode == 0, "exit code %d\n%s" % (r.returncode, LAST_OUTPUT))
        nfo = os.path.join(work, "one.nfo")
        check(os.path.exists(nfo), "no NFO next to the nzb\n" + LAST_OUTPUT)
        content = open(nfo, encoding="utf-8").read()
        for needle in ("one", "movie.bin", "track1.dat", "track2.dat", "3 file(s)", "Hello from the poster", "second line"):
            check(needle in content, "'%s' is missing in the NFO:\n%s" % (needle, content))
        check("Password" not in content, "a password is in the NFO:\n" + content)
        check(".nfo" not in open(nzb, encoding="utf-8").read(), "the NFO is in the nzb but was not asked")
        nb = len(stub.accepted)

        # 2. in the post: the nzb lists it and more articles are posted
        nzb2 = os.path.join(work, "two.nzb")
        r = run_ngpost(stub, work, [single], nzb2, extra=["--nfo_style", "classic", "--nfo_in_post"])
        check(r.returncode == 0, "exit code %d\n%s" % (r.returncode, LAST_OUTPUT))
        check(os.path.exists(os.path.join(work, "two.nfo")), "no NFO next to the nzb (nfo_in_post)")
        check("two.nfo" in open(nzb2, encoding="utf-8").read(), "the NFO is not in the nzb")

        # 3. file names hidden: the NFO in the post must not list them
        nzb3 = os.path.join(work, "three.nzb")
        r = run_ngpost(stub, work, [single], nzb3, extra=["--nfo_style", "classic", "--nfo_in_post", "--obfuscate"])
        check(r.returncode == 0, "exit code %d\n%s" % (r.returncode, LAST_OUTPUT))
        hidden = open(os.path.join(work, "three.nfo"), encoding="utf-8").read()
        check("movie.bin" not in hidden and "hidden" in hidden, "names are shown in a post that hides them:\n" + hidden)

        # 4. password only with --nfo_password (compressed post)
        seven = shutil.which("7z")
        if seven:
            tmp = os.path.join(work, "tmp")
            os.makedirs(tmp)
            conf_extra = "TMP_DIR = %s\nRAR_PATH = %s\nRAR_SIZE = 0\n" % (tmp, seven)
            for flag, expected in (([], False), (["--nfo_password"], True)):
                nzb4 = os.path.join(work, "pw%d.nzb" % expected)
                r = run_ngpost_conf([stub], work, [single], nzb4, conns=1, threads=1, conf_extra=conf_extra,
                                    extra=["--nfo_style", "classic", "--compress", "--rar_name", "nfoarch", "--rar_pass", "topsecret", "--gen_nfo"] + flag)
                check(r.returncode == 0, "exit code %d\n%s" % (r.returncode, LAST_OUTPUT))
                c = open(os.path.join(work, "pw%d.nfo" % expected), encoding="utf-8").read()
                check(("topsecret" in c) == expected, "password in the NFO: %s (expected %s)\n%s" % ("topsecret" in c, expected, c))
                check("Archive" in c, "no archive line in the NFO:\n" + c)
    finally:
        stub.stop()


def test_sfv_file(work):
    # the SFV check file: next to the nzb with the right CRC32, in the post, not in the post when names are hidden,
    # nothing without --gen_sfv, the files of the post are the ones that are listed (no par2)
    import zlib
    stub = NntpStub().start()
    try:
        folder = os.path.join(work, "album")
        os.makedirs(folder)
        make_file(os.path.join(folder, "track1.dat"), 120_000, 31)
        make_file(os.path.join(folder, "track2.dat"), 80_000, 32)
        single = os.path.join(work, "movie.bin")
        make_file(single, 100_000, 33)

        def crc_of(path):
            return "%08X" % (zlib.crc32(open(path, "rb").read()) & 0xFFFFFFFF)

        # 1. nothing without the option
        nzb0 = os.path.join(work, "none.nzb")
        r = run_ngpost(stub, work, [single], nzb0)
        check(r.returncode == 0, "exit code %d\n%s" % (r.returncode, LAST_OUTPUT))
        check(not os.path.exists(os.path.join(work, "none.sfv")), "an SFV was written but not asked")

        # 2. next to the nzb and in the post
        nzb = os.path.join(work, "one.nzb")
        r = run_ngpost(stub, work, [single, folder], nzb, extra=["--gen_sfv"])
        check(r.returncode == 0, "exit code %d\n%s" % (r.returncode, LAST_OUTPUT))
        sfv = os.path.join(work, "one.sfv")
        check(os.path.exists(sfv), "no SFV next to the nzb\n" + LAST_OUTPUT)
        content = open(sfv, "rb").read().decode("utf-8")
        check("\r\n" in content and content.startswith("; Generated by"), "bad SFV format:\n" + content)
        lines = [l for l in content.split("\r\n") if l and not l.startswith(";")]
        got = dict((l.rsplit(" ", 1)[0], l.rsplit(" ", 1)[1]) for l in lines)
        expected = {"movie.bin": crc_of(single),
                    "track1.dat": crc_of(os.path.join(folder, "track1.dat")),
                    "track2.dat": crc_of(os.path.join(folder, "track2.dat"))}
        check(got == expected, "wrong SFV lines: %s (expected %s)" % (got, expected))
        check("one.sfv" in open(nzb, encoding="utf-8").read(), "the SFV is not in the nzb (it must be posted)")

        # 3. names hidden: only the local copy, not in the post
        nzb3 = os.path.join(work, "three.nzb")
        r = run_ngpost(stub, work, [single], nzb3, extra=["--gen_sfv", "--obfuscate"])
        check(r.returncode == 0, "exit code %d\n%s" % (r.returncode, LAST_OUTPUT))
        local = os.path.join(work, "three.sfv")
        check(os.path.exists(local), "no local SFV when the names are hidden")
        check("movie.bin" in open(local, encoding="utf-8").read(), "the local SFV has no real names")
        check("three.sfv" not in open(nzb3, encoding="utf-8").read(), "the SFV is posted in a post that hides the names")

        # 4. compressed post: the archives are listed, with their real CRC32, and nothing else
        seven = shutil.which("7z")
        if seven:
            tmp = os.path.join(work, "tmp")
            os.makedirs(tmp)
            conf_extra = "TMP_DIR = %s\nRAR_PATH = %s\nRAR_SIZE = 0\n" % (tmp, seven)
            nzb4 = os.path.join(work, "four.nzb")
            r = run_ngpost_conf([stub], work, [single], nzb4, conns=1, threads=1, conf_extra=conf_extra,
                                extra=["--compress", "--rar_name", "sfvarch", "--gen_sfv"])
            check(r.returncode == 0, "exit code %d\n%s" % (r.returncode, LAST_OUTPUT))
            c = open(os.path.join(work, "four.sfv"), "rb").read().decode("utf-8")
            names = [l.rsplit(" ", 1)[0] for l in c.split("\r\n") if l and not l.startswith(";")]
            check(names and all(n.startswith("sfvarch") for n in names), "the SFV lists other files than the archive: %s" % names)
            check(not any(n.endswith(".par2") for n in names), "par2 files in the SFV: %s" % names)
    finally:
        stub.stop()


def test_nfo_media_info(work):
    # MediaInfo in the NFO: layout, 20 files max, no names when hidden, program missing, can be switched off, real MediaInfo
    import json
    stub = NntpStub().start()
    try:
        fake = os.path.join(work, "fakemediainfo")
        marker = os.path.join(work, "fake_was_called")
        with open(fake, "w") as f:
            f.write("""#!/usr/bin/env python3
import sys, json
open(%r, "a").write(sys.argv[-1] + "\\n")
tracks = [{"@type": "General", "Duration": "6130.4", "FileSize": "8800000000"},
          {"@type": "Video", "Format": "HEVC", "Format_Profile": "Main 10@L5.1@Main", "Width": "3840", "Height": "2160",
           "FrameRate": "23.976", "HDR_Format": "SMPTE ST 2086", "HDR_Format_Compatibility": "HDR10"},
          {"@type": "Audio", "Language": "en", "Format": "E-AC-3", "Channels": "6", "BitRate": "640000"},
          {"@type": "Audio", "Language": "it", "Format": "AC-3", "Channels": "2", "BitRate": "192000"},
          {"@type": "Text", "Language": "en", "Format": "UTF-8"},
          {"@type": "Text", "Language": "it", "Format": "PGS"}]
print(json.dumps({"media": {"@ref": sys.argv[-1], "track": tracks}}))
""" % marker)
        os.chmod(fake, 0o755)

        movie = os.path.join(work, "movie.mkv")
        make_file(movie, 100_000, 31)
        other = os.path.join(work, "readme.dat")
        make_file(other, 10_000, 32)

        # 1. layout
        nzb = os.path.join(work, "m1.nzb")
        r = run_ngpost(stub, work, [movie, other], nzb, extra=["--nfo_style", "classic", "--gen_nfo", "--mediainfo_path", fake])
        check(r.returncode == 0, "exit code %d\n%s" % (r.returncode, LAST_OUTPUT))
        c = open(os.path.join(work, "m1.nfo"), encoding="utf-8").read()
        for needle in ("Media information", "movie.mkv - 01:42:10, 8.20 GB", "Video     : HEVC Main 10, 3840x2160, 23.976 fps, HDR10",
                       "Audio     : English, E-AC-3, 5.1, 640 kb/s", "Audio     : Italian, AC-3, 2.0, 192 kb/s",
                       "Subtitles : English (SRT), Italian (PGS)"):
            check(needle in c, "'%s' is missing in the NFO:\n%s" % (needle, c))
        check("readme.dat -" not in c, "a file that is not a media file is described:\n" + c)
        with open(marker) as f:
            check(f.read().count("\n") == 1, "MediaInfo should only be run for the media file")

        # 2. 20 files at most
        many = os.path.join(work, "many")
        os.makedirs(many)
        for i in range(22):
            make_file(os.path.join(many, "e%02d.mkv" % i), 5_000, 40 + i)
        nzb = os.path.join(work, "m2.nzb")
        r = run_ngpost(stub, work, [many], nzb, extra=["--nfo_style", "classic", "--gen_nfo", "--mediainfo_path", fake])
        check(r.returncode == 0, "exit code %d\n%s" % (r.returncode, LAST_OUTPUT))
        c = open(os.path.join(work, "m2.nfo"), encoding="utf-8").read()
        check(c.count("Video     :") == 20, "20 files should be described, got %d" % c.count("Video     :"))
        check("... and 2 more media file(s)" in c, "the note about the other files is missing:\n" + c)

        # 3. names hidden: not written, MediaInfo not even run
        os.remove(marker)
        nzb = os.path.join(work, "m3.nzb")
        r = run_ngpost(stub, work, [movie], nzb, extra=["--nfo_style", "classic", "--nfo_in_post", "--obfuscate", "--mediainfo_path", fake])
        check(r.returncode == 0, "exit code %d\n%s" % (r.returncode, LAST_OUTPUT))
        c = open(os.path.join(work, "m3.nfo"), encoding="utf-8").read()
        check("movie.mkv" not in c and "HEVC" not in c and "not written" in c, "media information with hidden names:\n" + c)
        check(not os.path.exists(marker), "MediaInfo was run although the names are hidden")

        # 4. switched off
        nzb = os.path.join(work, "m4.nzb")
        r = run_ngpost(stub, work, [movie], nzb, extra=["--nfo_style", "classic", "--gen_nfo", "--no_nfo_media", "--mediainfo_path", fake])
        check(r.returncode == 0, "exit code %d\n%s" % (r.returncode, LAST_OUTPUT))
        c = open(os.path.join(work, "m4.nfo"), encoding="utf-8").read()
        check("Media information" not in c, "media information although --no_nfo_media:\n" + c)
        check(not os.path.exists(marker), "MediaInfo was run although --no_nfo_media")

        # 5. program not found: the post works, the NFO has no media section, one line in the log
        nzb = os.path.join(work, "m5.nzb")
        r = run_ngpost(stub, work, [movie], nzb, extra=["--nfo_style", "classic", "--gen_nfo", "--mediainfo_path", os.path.join(work, "nothing_here")])
        check(r.returncode == 0, "exit code %d\n%s" % (r.returncode, LAST_OUTPUT))
        c = open(os.path.join(work, "m5.nfo"), encoding="utf-8").read()
        check("movie.mkv" in c and "Media information" not in c, "unexpected NFO without MediaInfo:\n" + c)
        check("MediaInfo was not found" in LAST_OUTPUT, "no message about the missing MediaInfo\n" + LAST_OUTPUT)

        # 6. the real MediaInfo, on a small video made by ffmpeg
        real, ffmpeg = shutil.which("mediainfo"), shutil.which("ffmpeg")
        if real and ffmpeg:
            video = os.path.join(work, "clip.mkv")
            subprocess.run([ffmpeg, "-loglevel", "error", "-f", "lavfi", "-i", "testsrc=d=1:s=320x240:r=25",
                            "-f", "lavfi", "-i", "sine=d=1", "-c:v", "mpeg4", "-c:a", "mp3",
                            "-metadata:s:a:0", "language=ita", video], check=True)
            nzb = os.path.join(work, "m6.nzb")
            r = run_ngpost(stub, work, [video], nzb, extra=["--nfo_style", "classic", "--gen_nfo"])
            check(r.returncode == 0, "exit code %d\n%s" % (r.returncode, LAST_OUTPUT))
            c = open(os.path.join(work, "m6.nfo"), encoding="utf-8").read()
            for needle in ("clip.mkv - 00:00:01", "320x240", "25 fps", "Italian"):
                check(needle in c, "'%s' is missing in the NFO made with the real MediaInfo:\n%s" % (needle, c))
        else:
            print("      (real MediaInfo or ffmpeg not installed: this part is skipped)")
    finally:
        stub.stop()


def test_profiles_and_par2_default(work):
    # the profiles of the GUI are lines "profile = ..." of the config file: bad lines are ignored, the post works;
    # par2 starts at 10 %: --gen_par2 without a percentage is no longer refused for that reason
    stub = NntpStub().start()
    try:
        f = os.path.join(work, "data.bin")
        make_file(f, 50_000, 51)
        conf_extra = "profile = Film|1|1|0|1|5|1\nprofile = broken line\nprofile = |1|1|1|1|10|0\nprofile = Big|1|1|1|1|900|0\n"
        nzb = os.path.join(work, "prof.nzb")
        r = run_ngpost_conf([stub], work, [f], nzb, conns=1, threads=1, conf_extra=conf_extra)
        check(r.returncode == 0, "exit code %d\n%s" % (r.returncode, LAST_OUTPUT))
        check(os.path.exists(nzb), "no nzb")

        nzb2 = os.path.join(work, "par.nzb")
        r = run_ngpost_conf([stub], work, [f], nzb2, conns=1, threads=1, extra=["--gen_par2"])
        check("redundancy percentage is null" not in LAST_OUTPUT, "par2 should start at 10 %\n" + LAST_OUTPUT)
    finally:
        stub.stop()


def test_post_checker_unit(work):
    # the checks done before a Quick Post (logic without GUI): a small program is built with qmake and run
    qmake = shutil.which("qmake") or shutil.which("qmake-qt5")
    if not qmake:
        print("      (qmake not found: this test is skipped)")
        return
    here = os.path.dirname(os.path.abspath(__file__))
    build = os.path.join(work, "unit_build")
    os.makedirs(build)
    r = subprocess.run([qmake, os.path.join(here, "unit", "post_checker_test.pro")], cwd=build, capture_output=True, text=True)
    check(r.returncode == 0, "qmake failed\n" + r.stdout + r.stderr)
    r = subprocess.run(["make", "-j4"], cwd=build, capture_output=True, text=True)
    check(r.returncode == 0, "build failed\n" + r.stdout[-2000:] + r.stderr[-2000:])
    r = subprocess.run([os.path.join(build, "post_checker_test")], capture_output=True, text=True)
    check(r.returncode == 0, "unit test failed\n" + r.stdout + r.stderr)


def _post_and_move(work, fail, extra_name_in_posted=False):
    """--auto --compress --move_posted Posted, with an article that fails everywhere if fail is on"""
    stub = NntpStub(policy=lambda article, attempt: b"441 posting failed" if fail and article.part == 2 else None).start()
    try:
        folder = os.path.join(work, "in")
        tmp = os.path.join(work, "tmp")
        os.makedirs(os.path.join(folder, "Posted"))
        os.makedirs(tmp)
        make_file(os.path.join(folder, "Posted", "old.bin"), 1000, 41)   # an old post: must be ignored
        src = os.path.join(folder, "mv.bin")
        make_file(src, 200_000, 42)
        if extra_name_in_posted:
            make_file(os.path.join(folder, "Posted", "mv.bin"), 1234, 43)  # same name already there
        r = run_ngpost_conf([stub], work, [], os.path.join(work, "out"), conns=2, threads=1,
                            extra=["--auto", folder, "--compress", "--move_posted", "Posted"],
                            env_extra={"NGPOST_SECOND_ROUND_DELAY_MS": "500"},
                            conf_extra="TMP_DIR = %s\nRAR_PATH = %s\nRAR_SIZE = 0\n" % (tmp, shutil.which("7z")))
        return r, folder, src
    finally:
        stub.stop()


def test_move_posted(work):
    # --move_posted: the posted file goes to the Posted folder next to it, the Posted folder is not posted itself
    if not shutil.which("7z"):
        print("SKIP  (7z is not installed)")
        return
    r, folder, src = _post_and_move(work, fail=False)
    out = r.stdout + r.stderr
    check(r.returncode == 0, "the post failed:\n" + out[-1500:])
    check(not os.path.exists(src), "the file is still in the folder:\n" + out[-1500:])
    check(os.path.exists(os.path.join(folder, "Posted", "mv.bin")), "the file is not in the Posted folder")
    check(os.path.exists(os.path.join(folder, "Posted", "old.bin")), "the old content of the Posted folder was touched")
    check("Moved the posted file" in out, "no message about the move")
    nzbs = glob.glob(os.path.join(work, "**", "*.nzb"), recursive=True)
    check(not any("Posted" in os.path.basename(n) for n in nzbs), "the Posted folder was posted as a post: %s" % nzbs)


def test_move_posted_never_overwrites(work):
    if not shutil.which("7z"):
        print("SKIP  (7z is not installed)")
        return
    r, folder, src = _post_and_move(work, fail=False, extra_name_in_posted=True)
    check(r.returncode == 0, "the post failed:\n" + (r.stdout + r.stderr)[-1500:])
    check(os.path.getsize(os.path.join(folder, "Posted", "mv.bin")) == 1234, "a file of the Posted folder was overwritten")
    check(os.path.getsize(os.path.join(folder, "Posted", "mv (2).bin")) == 200_000, "the file was not moved as 'mv (2).bin'")


def test_move_posted_kept_when_articles_failed(work):
    if not shutil.which("7z"):
        print("SKIP  (7z is not installed)")
        return
    r, folder, src = _post_and_move(work, fail=True)
    out = r.stdout + r.stderr
    check(os.path.exists(src), "the file was moved although an article failed:\n" + out[-1500:])
    check(not os.path.exists(os.path.join(folder, "Posted", "mv.bin")), "a copy is in the Posted folder")
    check("have NOT been moved" in out, "no message about the file that was kept")


def test_move_posted_options(work):
    # --move_posted needs --auto or --monitor, and can't be used with --rm_posted
    stub = NntpStub().start()
    try:
        folder = os.path.join(work, "in")
        os.makedirs(folder)
        src = os.path.join(work, "x.bin")
        make_file(src, 1000, 1)
        r = run_ngpost_conf([stub], work, [src], os.path.join(work, "o"), extra=["--move_posted", "Posted"])
        check(r.returncode != 0 and "--move_posted option is only available" in r.stdout + r.stderr,
              "--move_posted accepted without --auto:\n" + (r.stdout + r.stderr)[-800:])
        r = run_ngpost_conf([stub], work, [], os.path.join(work, "o"),
                            extra=["--auto", folder, "--compress", "--rm_posted", "--move_posted", "Posted"])
        check(r.returncode != 0 and "can't be used together" in r.stdout + r.stderr,
              "--rm_posted with --move_posted accepted:\n" + (r.stdout + r.stderr)[-800:])
    finally:
        stub.stop()


def test_posted_mover_unit(work):
    # the move of the posted files (names, other disk, never overwrite): a small program built with qmake
    qmake = shutil.which("qmake") or shutil.which("qmake-qt5")
    if not qmake:
        print("      (qmake not found: this test is skipped)")
        return
    here = os.path.dirname(os.path.abspath(__file__))
    build = os.path.join(work, "unit_mover")
    os.makedirs(build)
    r = subprocess.run([qmake, os.path.join(here, "unit", "posted_mover_test.pro")], cwd=build, capture_output=True, text=True)
    check(r.returncode == 0, "qmake failed\n" + r.stdout + r.stderr)
    r = subprocess.run(["make", "-j4"], cwd=build, capture_output=True, text=True)
    check(r.returncode == 0, "build failed\n" + r.stdout[-2000:] + r.stderr[-2000:])
    r = subprocess.run([os.path.join(build, "posted_mover_test")], capture_output=True, text=True)
    check(r.returncode == 0, "unit test failed\n" + r.stdout + r.stderr)


def test_newznab_unit(work):
    # search on the indexers: answers of Newznab, addresses, API key never shown, and a fake indexer on this computer
    qmake = shutil.which("qmake") or shutil.which("qmake-qt5")
    if not qmake:
        print("      (qmake not found: this test is skipped)")
        return
    here = os.path.dirname(os.path.abspath(__file__))
    build = os.path.join(work, "unit_newznab")
    os.makedirs(build)
    r = subprocess.run([qmake, os.path.join(here, "unit", "newznab_test.pro")], cwd=build, capture_output=True, text=True)
    check(r.returncode == 0, "qmake failed\n" + r.stdout + r.stderr)
    r = subprocess.run(["make", "-j4"], cwd=build, capture_output=True, text=True)
    check(r.returncode == 0, "build failed\n" + r.stdout[-2000:] + r.stderr[-2000:])
    r = subprocess.run([os.path.join(build, "newznab_test")], capture_output=True, text=True, timeout=120)
    check(r.returncode == 0, "unit test failed\n" + r.stdout + r.stderr)


def test_downloader_unit(work):
    # SABnzbd and NZBGet: requests, answers, secrets never shown, and fake programs on this computer
    qmake = shutil.which("qmake") or shutil.which("qmake-qt5")
    if not qmake:
        print("      (qmake not found: this test is skipped)")
        return
    here = os.path.dirname(os.path.abspath(__file__))
    build = os.path.join(work, "unit_downloader")
    os.makedirs(build)
    r = subprocess.run([qmake, os.path.join(here, "unit", "downloader_test.pro")], cwd=build, capture_output=True, text=True)
    check(r.returncode == 0, "qmake failed\n" + r.stdout + r.stderr)
    r = subprocess.run(["make", "-j4"], cwd=build, capture_output=True, text=True)
    check(r.returncode == 0, "build failed\n" + r.stdout[-2000:] + r.stderr[-2000:])
    r = subprocess.run([os.path.join(build, "downloader_test")], capture_output=True, text=True, timeout=120)
    check(r.returncode == 0, "unit test failed\n" + r.stdout + r.stderr)


def test_saved_searches_unit(work):
    # saved searches: new posts, file, checks one after the other with a fake indexer
    qmake = shutil.which("qmake") or shutil.which("qmake-qt5")
    if not qmake:
        print("      (qmake not found: this test is skipped)")
        return
    here = os.path.dirname(os.path.abspath(__file__))
    build = os.path.join(work, "unit_saved_searches")
    os.makedirs(build)
    r = subprocess.run([qmake, os.path.join(here, "unit", "saved_searches_test.pro")], cwd=build, capture_output=True, text=True)
    check(r.returncode == 0, "qmake failed\n" + r.stdout + r.stderr)
    r = subprocess.run(["make", "-j4"], cwd=build, capture_output=True, text=True)
    check(r.returncode == 0, "build failed\n" + r.stdout[-2000:] + r.stderr[-2000:])
    r = subprocess.run([os.path.join(build, "saved_searches_test")], capture_output=True, text=True, timeout=120)
    check(r.returncode == 0, "unit test failed\n" + r.stdout + r.stderr)


def test_search_history_unit(work):
    # history of the searches: 50 last texts, no double, file, clear
    qmake = shutil.which("qmake") or shutil.which("qmake-qt5")
    if not qmake:
        print("      (qmake not found: this test is skipped)")
        return
    here = os.path.dirname(os.path.abspath(__file__))
    build = os.path.join(work, "unit_search_history")
    os.makedirs(build)
    r = subprocess.run([qmake, os.path.join(here, "unit", "search_history_test.pro")], cwd=build, capture_output=True, text=True)
    check(r.returncode == 0, "qmake failed\n" + r.stdout + r.stderr)
    r = subprocess.run(["make", "-j4"], cwd=build, capture_output=True, text=True)
    check(r.returncode == 0, "build failed\n" + r.stdout[-2000:] + r.stderr[-2000:])
    r = subprocess.run([os.path.join(build, "search_history_test")], capture_output=True, text=True, timeout=120)
    check(r.returncode == 0, "unit test failed\n" + r.stdout + r.stderr)


def test_nzb_editor_unit(work):
    # NZB tools: read, write, merge, split, duplicates, title and password (a small program built with qmake)
    qmake = shutil.which("qmake") or shutil.which("qmake-qt5")
    if not qmake:
        print("      (qmake not found: this test is skipped)")
        return
    here = os.path.dirname(os.path.abspath(__file__))
    build = os.path.join(work, "unit_nzb_editor")
    os.makedirs(build)
    r = subprocess.run([qmake, os.path.join(here, "unit", "nzb_editor_test.pro")], cwd=build, capture_output=True, text=True)
    check(r.returncode == 0, "qmake failed\n" + r.stdout + r.stderr)
    r = subprocess.run(["make", "-j4"], cwd=build, capture_output=True, text=True)
    check(r.returncode == 0, "build failed\n" + r.stdout[-2000:] + r.stderr[-2000:])
    r = subprocess.run([os.path.join(build, "nzb_editor_test")], capture_output=True, text=True, timeout=120)
    check(r.returncode == 0, "unit test failed\n" + r.stdout + r.stderr)


def test_group_search_unit(work):
    # search of newsgroups on a server (fake server on the local machine): a small program built with qmake
    qmake = shutil.which("qmake") or shutil.which("qmake-qt5")
    if not qmake:
        print("      (qmake not found: this test is skipped)")
        return
    here = os.path.dirname(os.path.abspath(__file__))
    build = os.path.join(work, "unit_group_search")
    os.makedirs(build)
    r = subprocess.run([qmake, os.path.join(here, "unit", "group_search_test.pro")], cwd=build, capture_output=True, text=True)
    check(r.returncode == 0, "qmake failed\n" + r.stdout + r.stderr)
    r = subprocess.run(["make", "-j4"], cwd=build, capture_output=True, text=True)
    check(r.returncode == 0, "build failed\n" + r.stdout[-2000:] + r.stderr[-2000:])
    r = subprocess.run([os.path.join(build, "group_search_test")], capture_output=True, text=True, timeout=120)
    check(r.returncode == 0, "unit test failed\n" + r.stdout + r.stderr)


def test_version_numbers_agree(work):
    # the version shown by the program (APP_VERSION), the one of the .exe (VERSION) and the one of the installer must be the same number
    here = os.path.dirname(os.path.abspath(__file__))
    root = os.path.dirname(here)
    pri = open(os.path.join(root, "src", "ngPost.pri"), encoding="utf-8").read()
    iss = open(os.path.join(root, "installer", "ngPostDeluxe.iss"), encoding="utf-8").read()
    app = re.search(r'APP_VERSION=\\"([0-9.]+)\\"', pri)
    exe = re.search(r'^\s*VERSION\s*=\s*([0-9.]+)', pri, re.M)
    inno = re.search(r'#define AppVersion "([0-9.]+)"', iss)
    check(app and exe and inno, "a version number was not found (ngPost.pri / ngPostDeluxe.iss)")
    check(exe.group(1) == app.group(1) + ".0", "VERSION %s of the .exe does not match APP_VERSION %s of the program" % (exe.group(1), app.group(1)))
    check(inno.group(1) == app.group(1), "AppVersion %s of the installer does not match APP_VERSION %s" % (inno.group(1), app.group(1)))


def test_version_number_unit(work):
    # comparison of the version numbers (new version notice): a small program built with qmake
    qmake = shutil.which("qmake") or shutil.which("qmake-qt5")
    if not qmake:
        print("      (qmake not found: this test is skipped)")
        return
    here = os.path.dirname(os.path.abspath(__file__))
    build = os.path.join(work, "unit_version")
    os.makedirs(build)
    r = subprocess.run([qmake, os.path.join(here, "unit", "version_number_test.pro")], cwd=build, capture_output=True, text=True)
    check(r.returncode == 0, "qmake failed\n" + r.stdout + r.stderr)
    r = subprocess.run(["make", "-j4"], cwd=build, capture_output=True, text=True)
    check(r.returncode == 0, "build failed\n" + r.stdout[-2000:] + r.stderr[-2000:])
    r = subprocess.run([os.path.join(build, "version_number_test")], capture_output=True, text=True)
    check(r.returncode == 0, "unit test failed\n" + r.stdout + r.stderr)


def test_speed_limiter_unit(work):
    # the slots of time of the speed limit: a small program built with qmake
    qmake = shutil.which("qmake") or shutil.which("qmake-qt5")
    if not qmake:
        print("      (qmake not found: this test is skipped)")
        return
    here = os.path.dirname(os.path.abspath(__file__))
    build = os.path.join(work, "unit_speed")
    os.makedirs(build)
    r = subprocess.run([qmake, os.path.join(here, "unit", "speed_limiter_test.pro")], cwd=build, capture_output=True, text=True)
    check(r.returncode == 0, "qmake failed\n" + r.stdout + r.stderr)
    r = subprocess.run(["make", "-j4"], cwd=build, capture_output=True, text=True)
    check(r.returncode == 0, "build failed\n" + r.stdout[-2000:] + r.stderr[-2000:])
    r = subprocess.run([os.path.join(build, "speed_limiter_test")], capture_output=True, text=True)
    check(r.returncode == 0, "unit test failed\n" + r.stdout + r.stderr)


def test_process_text_unit(work):
    # the text of 7-Zip / rar in the code page of the console: a small program built with qmake
    qmake = shutil.which("qmake") or shutil.which("qmake-qt5")
    if not qmake:
        print("      (qmake not found: this test is skipped)")
        return
    here = os.path.dirname(os.path.abspath(__file__))
    build = os.path.join(work, "unit_text")
    os.makedirs(build)
    r = subprocess.run([qmake, os.path.join(here, "unit", "process_text_test.pro")], cwd=build, capture_output=True, text=True)
    check(r.returncode == 0, "qmake failed\n" + r.stdout + r.stderr)
    r = subprocess.run(["make", "-j4"], cwd=build, capture_output=True, text=True)
    check(r.returncode == 0, "build failed\n" + r.stdout[-2000:] + r.stderr[-2000:])
    r = subprocess.run([os.path.join(build, "process_text_test")], capture_output=True, text=True)
    check(r.returncode == 0, "unit test failed\n" + r.stdout + r.stderr)


def test_speed_limit(work):
    # --max_speed: all the connections together stay under the limit; without it the same post is much faster
    stub = NntpStub().start()
    try:
        src = os.path.join(work, "speed.bin")
        make_file(src, 3 * 1024 * 1024, 41)
        t = time.time()
        r = run_ngpost(stub, work, [src], os.path.join(work, "fast.nzb"), conns=4)
        fast = time.time() - t
        check(r.returncode == 0, "post without limit failed\n" + LAST_OUTPUT)
        stub.stop()
        stub = NntpStub().start()
        t = time.time()
        r = run_ngpost(stub, work, [src], os.path.join(work, "slow.nzb"), conns=4, extra=["--max_speed", "1"])
        slow = time.time() - t
        check(r.returncode == 0, "post with the limit failed\n" + LAST_OUTPUT)
        # 3 MB at 1 MB/s with 1 s of credit: about 2 s of waiting
        check(slow >= 1.7, "the limit was not applied: %.1f s" % slow)
        check(slow <= 8, "too slow with the limit: %.1f s" % slow)
        check(slow > fast + 1.2, "with the limit %.1f s, without %.1f s" % (slow, fast))
        common_checks(stub, os.path.join(work, "slow.nzb"), {"speed.bin": open(src, "rb").read()})
        r = run_ngpost(stub, work, [src], os.path.join(work, "bad.nzb"), extra=["--max_speed", "fast"])
        check(r.returncode != 0, "a wrong --max_speed was accepted")
    finally:
        stub.stop()


def test_post_request_unit(work):
    # what the user wants to post (Guided Post): page used, checks and remembered choices; a small program built with qmake
    qmake = shutil.which("qmake") or shutil.which("qmake-qt5")
    if not qmake:
        print("      (qmake not found: this test is skipped)")
        return
    here = os.path.dirname(os.path.abspath(__file__))
    build = os.path.join(work, "unit_request")
    os.makedirs(build)
    r = subprocess.run([qmake, os.path.join(here, "unit", "post_request_test.pro")], cwd=build, capture_output=True, text=True)
    check(r.returncode == 0, "qmake failed\n" + r.stdout + r.stderr)
    r = subprocess.run(["make", "-j4"], cwd=build, capture_output=True, text=True)
    check(r.returncode == 0, "build failed\n" + r.stdout[-2000:] + r.stderr[-2000:])
    r = subprocess.run([os.path.join(build, "post_request_test")], capture_output=True, text=True)
    check(r.returncode == 0, "unit test failed\n" + r.stdout + r.stderr)


def test_translations_compiled(work):
    # the .qm files (what the program really uses) must contain the translations of the .ts files:
    # after editing a .ts, run: lrelease src/lang/ngPost_xx.ts -qm src/resources/lang/ngPost_xx.qm
    import xml.etree.ElementTree as ET
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    for lang in ["de", "es", "fr", "it", "nl", "pt", "zh"]:
        qm = open(os.path.join(root, "src", "resources", "lang", "ngPost_%s.qm" % lang), "rb").read()
        missing = []
        for msg in ET.parse(os.path.join(root, "src", "lang", "ngPost_%s.ts" % lang)).getroot().iter("message"):
            tr = msg.find("translation")
            text = tr.text if tr is not None else None
            if not text or tr.get("type") in ("unfinished", "obsolete", "vanished") or len(text) > 80 or "\n" in text:
                continue
            if text.encode("utf-16-be") not in qm:
                missing.append(text)
        check(not missing, "ngPost_%s.qm is out of date (%d translations missing, for example: %s). Run lrelease." % (lang, len(missing), missing[:2]))


class HttpSink:
    """small HTTP server that keeps the POST requests it receives (for the notifications)"""
    def __init__(self):
        import http.server
        import threading
        self.requests = []
        self.headers = []   # the headers of each request, same order as requests
        self._lock = threading.Lock()   # the requests arrive together: both lists must be filled as one step
        sink = self

        class Handler(http.server.BaseHTTPRequestHandler):
            def do_POST(self):
                n = int(self.headers.get("Content-Length", 0))
                body = self.rfile.read(n).decode("utf-8")
                with sink._lock:
                    sink.headers.append(dict(self.headers.items()))
                    sink.requests.append((self.path, body))
                self.send_response(200)
                self.send_header("Content-Length", "0")
                self.end_headers()

            def log_message(self, *a):
                pass

        self.server = http.server.ThreadingHTTPServer(("127.0.0.1", 0), Handler)
        self.port = self.server.server_address[1]
        threading.Thread(target=self.server.serve_forever, daemon=True).start()

    def stop(self):
        self.server.shutdown()
        self.server.server_close()


class SmtpStub:
    """small SMTP server (no encryption) that keeps the messages and the logins it receives (for the notifications by email)"""
    def __init__(self, plain=True, password="mailpass"):
        import socketserver
        import threading
        self.mails = []     # {"from", "to", "data"}
        self.logins = []    # (method, user, password)
        stub = self

        class Handler(socketserver.StreamRequestHandler):
            def handle(self):
                import base64
                def send(t):
                    self.wfile.write((t + "\r\n").encode())
                send("220 stub ESMTP")
                mail = {"from": None, "to": [], "data": ""}
                while True:
                    line = self.rfile.readline().decode("utf-8", "replace").rstrip("\r\n")
                    if not line:
                        return
                    cmd = line.upper()
                    if cmd.startswith("EHLO"):
                        send("250-stub")
                        send("250 AUTH " + ("PLAIN LOGIN" if plain else "LOGIN"))
                    elif cmd.startswith("AUTH PLAIN"):
                        parts = base64.b64decode(line.split(" ", 2)[2]).split(b"\0")
                        stub.logins.append(("PLAIN", parts[1].decode(), parts[2].decode()))
                        send("235 ok" if parts[2].decode() == password else "535 no")
                    elif cmd.startswith("AUTH LOGIN"):
                        send("334 VXNlcm5hbWU6")
                        user = base64.b64decode(self.rfile.readline().strip()).decode()
                        send("334 UGFzc3dvcmQ6")
                        pw = base64.b64decode(self.rfile.readline().strip()).decode()
                        stub.logins.append(("LOGIN", user, pw))
                        send("235 ok" if pw == password else "535 no")
                    elif cmd.startswith("MAIL FROM:"):
                        mail = {"from": line[10:].strip(" <>"), "to": [], "data": ""}
                        send("250 ok")
                    elif cmd.startswith("RCPT TO:"):
                        mail["to"].append(line[8:].strip(" <>"))
                        send("250 ok")
                    elif cmd == "DATA":
                        send("354 go")
                        data = b""
                        while not data.endswith(b"\r\n.\r\n"):
                            data += self.rfile.readline()
                        mail["data"] = data.decode("utf-8", "replace")
                        stub.mails.append(mail)
                        send("250 queued")
                    elif cmd == "QUIT":
                        send("221 bye")
                        return
                    else:
                        send("250 ok")

        class Server(socketserver.ThreadingTCPServer):
            allow_reuse_address = True
            daemon_threads = True

        self.server = Server(("127.0.0.1", 0), Handler)
        self.port = self.server.server_address[1]
        threading.Thread(target=self.server.serve_forever, daemon=True).start()

    def stop(self):
        self.server.shutdown()
        self.server.server_close()


def test_more_notifications(work):
    # Slack, ntfy, Gotify, Pushover and email: the right request for each, the title/text, no password in the messages
    import json, base64, email
    stub = NntpStub().start()
    sink = HttpSink()
    smtp = SmtpStub(plain=True)
    smtp_login = SmtpStub(plain=False)
    try:
        src = os.path.join(work, "more.bin")
        make_file(src, 90_000, 33)
        base = "http://127.0.0.1:%d" % sink.port
        conf = ("notify_slack = %(b)s/slack\n"
                "notify_ntfy = %(b)s/mytopic\nnotify_ntfy_token = tk_ntfy\n"
                "notify_gotify_url = %(b)s/gotify/\nnotify_gotify_token = gotok\n"
                "notify_pushover_token = pushtok\nnotify_pushover_user = pushuser\n"
                "notify_email_host = 127.0.0.1\nnotify_email_port = %(p)d\nnotify_email_security = none\n"
                "notify_email_user = pino@example.com\nnotify_email_pass = mailpass\nnotify_email_to = a@example.com, b@example.com\n"
                % {"b": base, "p": smtp.port})
        r = run_ngpost_conf([stub], work, [src], os.path.join(work, "m1.nzb"), conns=1, threads=1, conf_extra=conf,
                            env_extra={"NGPOST_PUSHOVER_API": base + "/pushover"})
        check(r.returncode == 0, "exit code %d\n%s" % (r.returncode, LAST_OUTPUT))
        got = {path: (body, hdr) for (path, body), hdr in zip(sink.requests, sink.headers)}
        check(sorted(got) == ["/gotify/message".replace("/gotify/message", "/gotify/message"), "/mytopic", "/pushover/1/messages.json", "/slack"],
              "requests: %s" % sorted(got))
        check("m1.nzb" in json.loads(got["/slack"][0])["text"], "Slack: %s" % got["/slack"][0])
        body, hdr = got["/mytopic"]
        check("m1.nzb" in body and "finished" in hdr.get("Title", "") and hdr.get("Authorization") == "Bearer tk_ntfy", "ntfy: %s %s" % (body, hdr))
        body, hdr = got["/gotify/message"]
        check(hdr.get("X-Gotify-Key") == "gotok" and "m1.nzb" in json.loads(body)["message"], "Gotify: %s %s" % (body, hdr))
        po = json.loads(got["/pushover/1/messages.json"][0])
        check(po["token"] == "pushtok" and po["user"] == "pushuser" and "m1.nzb" in po["message"], "Pushover: %s" % po)

        check(len(smtp.mails) == 1, "email: %d messages" % len(smtp.mails))
        mail = smtp.mails[0]
        check(mail["from"] == "pino@example.com" and mail["to"] == ["a@example.com", "b@example.com"], "email envelope: %s" % mail)
        check(smtp.logins == [("PLAIN", "pino@example.com", "mailpass")], "email login: %s" % smtp.logins)
        msg = email.message_from_string(mail["data"][:-5])
        text = msg.get_payload(decode=True).decode("utf-8")
        check("finished" in msg["Subject"] and "m1.nzb" in text, "email content: %s / %s" % (msg["Subject"], text))
        for secret in ("mailpass", "tk_ntfy", "gotok", "pushtok"):
            check(secret not in mail["data"] and secret not in text, "'%s' is in the email" % secret)
        for path, (body, hdr) in got.items():
            for secret in ("mailpass",):
                check(secret not in body, "the mail password is in a message")

        # a server that only knows AUTH LOGIN, a wrong password, from set explicitly
        r = run_ngpost_conf([stub], work, [src], os.path.join(work, "m2.nzb"), conns=1, threads=1,
                            conf_extra=("notify_email_host = 127.0.0.1\nnotify_email_port = %d\nnotify_email_security = none\n"
                                        "notify_email_user = u1\nnotify_email_pass = mailpass\nnotify_email_from = sender@example.com\n"
                                        "notify_email_to = dest@example.com\n" % smtp_login.port))
        check(r.returncode == 0, "exit code %d\n%s" % (r.returncode, LAST_OUTPUT))
        check(smtp_login.logins == [("LOGIN", "u1", "mailpass")] and len(smtp_login.mails) == 1, "AUTH LOGIN: %s %d" % (smtp_login.logins, len(smtp_login.mails)))
        check(smtp_login.mails[0]["from"] == "sender@example.com", "from: %s" % smtp_login.mails[0])

        r = run_ngpost_conf([stub], work, [src], os.path.join(work, "m3.nzb"), conns=1, threads=1,
                            conf_extra=("notify_email_host = 127.0.0.1\nnotify_email_port = %d\nnotify_email_security = none\n"
                                        "notify_email_user = u1\nnotify_email_pass = WRONGPASS\nnotify_email_from = sender@example.com\n"
                                        "notify_email_to = dest@example.com\n" % smtp_login.port))
        check(r.returncode == 0 and os.path.exists(os.path.join(work, "m3.nzb")), "the post failed because of the email\n" + LAST_OUTPUT)
        check("WRONGPASS" not in LAST_OUTPUT, "the password is in the log")
        check(len(smtp_login.mails) == 1, "a message was accepted with a wrong password")
    finally:
        sink.stop()
        smtp.stop()
        smtp_login.stop()
        stub.stop()


def test_notifications(work):
    # a message when the posts end: generic webhook, Discord, Telegram; nothing is sent when nothing is set
    import json
    stub = NntpStub().start()
    sink = HttpSink()
    try:
        src = os.path.join(work, "notif.bin")
        make_file(src, 90_000, 31)
        base = "http://127.0.0.1:%d" % sink.port

        # nothing configured: nothing sent
        run_ngpost_conf([stub], work, [src], os.path.join(work, "n0.nzb"), conns=1, threads=1)
        check(not sink.requests, "a notification was sent without any setting")

        # generic webhook, after each post
        r = run_ngpost_conf([stub], work, [src], os.path.join(work, "n1.nzb"), conns=1, threads=1,
                            conf_extra="notify_webhook = %s/hook\nnotify_when = each\n" % base)
        check(r.returncode == 0, "exit code %d\n%s" % (r.returncode, LAST_OUTPUT))
        check(len(sink.requests) == 1 and sink.requests[0][0] == "/hook", "webhook requests: %s" % sink.requests)
        body = json.loads(sink.requests[0][1])
        check("n1.nzb" in body["text"] and "finished" in body["title"], "unexpected message: %s" % body)

        # Discord: {"content": ...}
        sink.requests.clear()
        run_ngpost_conf([stub], work, [src], os.path.join(work, "n2.nzb"), conns=1, threads=1,
                        conf_extra="notify_discord = %s/discord\n" % base)
        check(len(sink.requests) == 1 and "n2.nzb" in json.loads(sink.requests[0][1]).get("content", ""),
              "Discord requests: %s" % sink.requests)

        # Telegram: the address of the API is replaced for the test
        sink.requests.clear()
        cmd, env = ngpost_conf_cmd([stub], work, [src], os.path.join(work, "n3.nzb"), 1, 1,
                                   env_extra={"NGPOST_TELEGRAM_API": base},
                                   conf_extra="notify_telegram_token = tok123\nnotify_telegram_chat = 4242\n")
        subprocess.run(cmd, env=env, cwd=work, capture_output=True, text=True, timeout=120)
        check(len(sink.requests) == 1 and sink.requests[0][0] == "/bottok123/sendMessage", "Telegram requests: %s" % sink.requests)
        check(json.loads(sink.requests[0][1])["chat_id"] == "4242", "wrong chat id")

        # the notifications of errors can be turned off, the post is not affected
        sink.requests.clear()
        run_ngpost_conf([stub], work, [src], os.path.join(work, "n4.nzb"), conns=1, threads=1,
                        conf_extra="notify_webhook = %s/hook\nnotify_ok = off\n" % base)
        check(not sink.requests, "a success was notified with notify_ok = off")

        # the server of the notifications is down: the post still ends well
        dead = HttpSink()
        dead_port = dead.port
        dead.stop()
        r = run_ngpost_conf([stub], work, [src], os.path.join(work, "n5.nzb"), conns=1, threads=1,
                            conf_extra="notify_webhook = http://127.0.0.1:%d/x\n" % dead_port)
        check(r.returncode == 0 and os.path.exists(os.path.join(work, "n5.nzb")), "the post failed because of the notification\n" + LAST_OUTPUT)
    finally:
        sink.stop()
        stub.stop()


def test_notification_when_all_done(work):
    # two posts (auto posting) => ONE message at the end by default, two with notify_when = each; no password in it
    import json
    seven = shutil.which("7z")
    if not seven:
        print("SKIP  (7z is not installed)")
        return
    stub = NntpStub().start()
    sink = HttpSink()
    try:
        tmp = os.path.join(work, "tmp")
        os.makedirs(tmp)
        os.makedirs(os.path.join(work, "inbox"))
        for name, seed in (("alpha", 41), ("beta", 42)):
            make_file(os.path.join(work, "inbox", name + ".bin"), 60_000, seed)
        nzbdir = os.path.join(work, "nzbs")
        os.makedirs(nzbdir)
        base = "TMP_DIR = %s\nRAR_PATH = %s\nRAR_SIZE = 0\nnzbPath = %s\n" % (tmp, seven, nzbdir)
        hook = "notify_webhook = http://127.0.0.1:%d/hook\n" % sink.port
        extra = ["--auto", os.path.join(work, "inbox"), "--compress", "--rar_pass", "topsecret"]
        r = run_ngpost_conf([stub], work, [], None, conns=1, threads=1, conf_extra=base + hook, extra=extra)
        check(r.returncode == 0, "exit code %d\n%s" % (r.returncode, LAST_OUTPUT))
        check(len(sink.requests) == 1, "%d messages instead of one: %s" % (len(sink.requests), sink.requests))
        text = json.loads(sink.requests[0][1])
        check("alpha" in text["text"] and "beta" in text["text"] and "2 post" in text["title"], "unexpected message: %s" % text)
        check("topsecret" not in sink.requests[0][1], "the password is in the notification")
    finally:
        sink.stop()
        stub.stop()


def test_7z_folder_without_recursion(work):
    # a folder is compressed with 7-Zip without "-r" (7-Zip takes the folders by name, "-r" would make it
    # search a name that doesn't exist anymore on all the drives): all the files must still be in the archive
    if not shutil.which("7z"):
        print("SKIP  (7z is not installed)")
        return
    tmp = os.path.join(work, "tmp")
    os.makedirs(tmp)
    folder = os.path.join(work, "album")
    os.makedirs(os.path.join(folder, "sub"))
    make_file(os.path.join(folder, "a.bin"), 50_000, 61)
    make_file(os.path.join(folder, "sub", "b.bin"), 50_000, 62)
    stub = NntpStub().start()
    try:
        r = run_ngpost_conf([stub], work, [folder], os.path.join(work, "album.nzb"), conns=1, threads=1,
                            extra=["--compress", "--rar_name", "albumarch", "--debug"],
                            conf_extra="TMP_DIR = %s\nRAR_PATH = %s\nRAR_SIZE = 0\n" % (tmp, shutil.which("7z")))
        out = r.stdout + r.stderr
        check(r.returncode == 0, "exit code %d:\n%s" % (r.returncode, out[-1500:]))
        check(" -r" not in out.split("Compressing files")[-1].split("\n")[0], "-r given to 7-Zip:\n" + out[-1500:])
        archives = glob.glob(os.path.join(tmp, "*", "*.7z"))
        if archives:
            listing = subprocess.run([shutil.which("7z"), "l", archives[0]], capture_output=True, text=True).stdout
            check("a.bin" in listing and "b.bin" in listing, "files missing in the archive:\n" + listing)
    finally:
        stub.stop()


def test_post_list(work):
    # the list of the posts of the session (base of the page Posts and of the web panel): one entry for each post,
    # its state at the end, its sizes and its own log (NGPOST_POSTLIST_DUMP writes it each time a post ends)
    import json
    if not shutil.which("7z"):
        print("SKIP  (7z is not installed)")
        return
    tmp = os.path.join(work, "tmp")
    os.makedirs(tmp)
    dump = os.path.join(work, "postlist.json")
    src = os.path.join(work, "listed.bin")
    make_file(src, 300_000, 71)
    stub = NntpStub().start()
    try:
        r = run_ngpost_conf([stub], work, [src], os.path.join(work, "listed.nzb"), conns=2, threads=1,
                            extra=["--compress", "--rar_name", "listarch", "--rar_pass", "pw123"],
                            env_extra={"NGPOST_POSTLIST_DUMP": dump},
                            conf_extra="TMP_DIR = %s\nRAR_PATH = %s\nRAR_SIZE = 0\n" % (tmp, shutil.which("7z")))
    finally:
        stub.stop()
    out = r.stdout + r.stderr
    check(r.returncode == 0, "exit code %d:\n%s" % (r.returncode, out[-1500:]))
    check(os.path.exists(dump), "the list of the posts was not written")
    posts = json.load(open(dump))["posts"]
    check(len(posts) == 1, "posts: %s" % posts)
    p = posts[0]
    check(p["state"] == "done", "state: %s" % p["state"])
    check(p["origin"] == "cli", "origin: %s" % p["origin"])
    check(p["progress"] == 100 and p["sizeTotal"] > 300_000 and p["sizeDone"] == p["sizeTotal"], "sizes: %s" % p)
    check(p["articles"] > 0 and p["uploaded"] == p["articles"] and p["failed"] == 0, "articles: %s" % p)
    check(p["password"] == "pw123" and p["archive"] == "listarch" and p["compressed"], "archive: %s" % p)
    check(p["files"] and p["files"][0].endswith("listed.bin"), "files: %s" % p["files"])
    check(p["started"] and p["finished"], "times: %s" % p)
    texts = [l["text"] for l in p["log"]]
    check(any("Compress" in t for t in texts), "no compression in the log of the post:\n" + "\n".join(texts[:40]))
    check(len(texts) >= 3, "log too short: %s" % texts)


def test_post_list_unit(work):
    # PostList: states, progress, log of each post (also from another thread), JSON; a small program built with qmake
    qmake = shutil.which("qmake") or shutil.which("qmake-qt5")
    if not qmake:
        print("      (qmake not found: this test is skipped)")
        return
    here = os.path.dirname(os.path.abspath(__file__))
    build = os.path.join(work, "unit_post_list")
    os.makedirs(build)
    r = subprocess.run([qmake, os.path.join(here, "unit", "post_list_test.pro")], cwd=build, capture_output=True, text=True)
    check(r.returncode == 0, "qmake failed\n" + r.stdout + r.stderr)
    r = subprocess.run(["make", "-j4"], cwd=build, capture_output=True, text=True)
    check(r.returncode == 0, "build failed\n" + r.stdout[-2000:] + r.stderr[-2000:])
    r = subprocess.run([os.path.join(build, "post_list_test")], capture_output=True, text=True)
    check(r.returncode == 0, "unit test failed\n" + r.stdout + r.stderr)


def test_queue_order_unit(work):
    # QueueOrder (priority, moves, drag and drop, pause, post being prepared) and the order of the page Posts
    qmake = shutil.which("qmake") or shutil.which("qmake-qt5")
    if not qmake:
        print("      (qmake not found: this test is skipped)")
        return
    here = os.path.dirname(os.path.abspath(__file__))
    build = os.path.join(work, "unit_queue_order")
    os.makedirs(build)
    r = subprocess.run([qmake, os.path.join(here, "unit", "queue_order_test.pro")], cwd=build, capture_output=True, text=True)
    check(r.returncode == 0, "qmake failed\n" + r.stdout + r.stderr)
    r = subprocess.run(["make", "-j4"], cwd=build, capture_output=True, text=True)
    check(r.returncode == 0, "build failed\n" + r.stdout[-2000:] + r.stderr[-2000:])
    r = subprocess.run([os.path.join(build, "queue_order_test")], capture_output=True, text=True)
    check(r.returncode == 0, "unit test failed\n" + r.stdout + r.stderr)


def test_queue_keeps_order_priority_pause(work):
    # the queue file keeps the priority and the pause of each post; resumed, the posts start in the order
    # of the file (the order chosen by the user, whatever the priorities); the command line posts the paused ones too
    import json
    import re
    stub = NntpStub(policy=slow).start()
    first = os.path.join(work, "first.bin")
    make_file(first, 400_000, 61)
    try:
        start_and_kill(stub, work, [first], os.path.join(work, "first.nzb"), after=2)
    finally:
        stub.stop()
    entries = queue_entries(work)
    check(len(entries) == 1, "the interrupted post is not in the queue: %s" % entries)
    check(entries[0].get("priority") == "normal" and entries[0].get("paused") is False,
          "priority / pause not saved: %s" % entries[0])

    posts, datas = [], {}
    for name, prio, paused, seed in [("cee", "low", False, 62), ("aye", "high", True, 63), ("bee", "normal", False, 64)]:
        path = os.path.join(work, name + ".bin")
        datas[name + ".bin"] = make_file(path, 60_000, seed)
        entry = dict(entries[0])
        entry.update({"id": "test-" + name, "files": [path], "nzb": os.path.join(work, name + ".nzb"),
                      "nzbFinal": False, "priority": prio, "paused": paused})
        posts.append(entry)
    path = os.path.join(work, "ngPost_queue.json")
    with open(path) as f:
        root = json.load(f)
    root["posts"] = posts
    with open(path, "w") as f:
        json.dump(root, f)

    stub = NntpStub().start()
    try:
        r = run_ngpost_conf([stub], work, [], None, conns=2, threads=1, extra=["--resume_queue"])
        out = r.stdout + r.stderr
        check(r.returncode == 0, "exit code %d\n%s" % (r.returncode, out[-2000:]))
        order = re.findall(r"Start posting: (\w+)", out)
        check(order == ["cee", "aye", "bee"], "posts started in the order %s\n%s" % (order, out[-2500:]))
        check(queue_entries(work) == [], "the queue is not empty after the posts: %s" % queue_entries(work))
        rebuilt = stub.rebuild_files()
        check(set(rebuilt) == set(datas), "files on the server: %s" % sorted(rebuilt))
    finally:
        stub.stop()


def test_post_profile_unit(work):
    # PostProfile / PostTargets: old and new profile lines of the config file, name templates
    qmake = shutil.which("qmake") or shutil.which("qmake-qt5")
    if not qmake:
        print("      (qmake not found: this test is skipped)")
        return
    here = os.path.dirname(os.path.abspath(__file__))
    build = os.path.join(work, "unit_post_profile")
    os.makedirs(build)
    r = subprocess.run([qmake, os.path.join(here, "unit", "post_profile_test.pro")], cwd=build, capture_output=True, text=True)
    check(r.returncode == 0, "qmake failed\n" + r.stdout + r.stderr)
    r = subprocess.run(["make", "-j4"], cwd=build, capture_output=True, text=True)
    check(r.returncode == 0, "build failed\n" + r.stdout[-2000:] + r.stderr[-2000:])
    r = subprocess.run([os.path.join(build, "post_profile_test")], capture_output=True, text=True)
    check(r.returncode == 0, "unit test failed\n" + r.stdout + r.stderr)


def test_nfo_styles(work):
    # the six styles of the NFO file (and the ASCII version): same facts in each, 80 columns, hidden names, wrong style
    stub = NntpStub().start()
    try:
        folder = os.path.join(work, "album")
        os.makedirs(folder)
        make_file(os.path.join(folder, "track1.dat"), 60_000, 81)
        single = os.path.join(work, "movie.bin")
        make_file(single, 50_000, 82)
        text = os.path.join(work, "note.txt")
        with open(text, "w") as f:
            f.write("Hello from the poster")
        check(NGPOST_STYLES_DEFAULT_IS_SCENE(work, stub, single), "the default style is not Scene")
        for style in ("classic", "clean", "box", "scene", "elegant", "retro"):
            for ascii_only in (False, True):
                tag = "%s%s" % (style, " (ascii)" if ascii_only else "")
                name = "st_%s%d" % (style, ascii_only)
                nzb = os.path.join(work, name + ".nzb")
                extra = ["--gen_nfo", "--nfo_text", text, "--nfo_style", style] + (["--nfo_ascii"] if ascii_only else [])
                r = run_ngpost(stub, work, [single, folder], nzb, extra=extra)
                check(r.returncode == 0, "%s: exit code %d\n%s" % (tag, r.returncode, LAST_OUTPUT))
                raw = open(os.path.join(work, name + ".nfo"), "rb").read()
                content = raw.decode("utf-8-sig")
                for needle in (name, "movie.bin", "track1.dat", "Hello from the poster"):
                    check(needle in content, "%s: '%s' is missing in the NFO:\n%s" % (tag, needle, content))
                check(max(len(l) for l in content.splitlines()) <= 80, "%s: a line is wider than 80 columns" % tag)
                check(raw.startswith(b"\xef\xbb\xbf") == any(ord(c) > 127 for c in content), "%s: BOM" % tag)
                if ascii_only:
                    check(all(ord(c) < 128 for c in content), "%s: characters out of ASCII" % tag)
                check("Password" not in content, "%s: a password is in the NFO" % tag)

        # names hidden in the posted NFO
        for style in ("clean", "scene"):
            nzb = os.path.join(work, "hid_%s.nzb" % style)
            r = run_ngpost(stub, work, [single], nzb, extra=["--nfo_in_post", "--obfuscate", "--nfo_style", style])
            check(r.returncode == 0, "exit code %d\n%s" % (r.returncode, LAST_OUTPUT))
            hidden = open(os.path.join(work, "hid_%s.nfo" % style), encoding="utf-8-sig").read()
            check("movie.bin" not in hidden and "hidden" in hidden, "%s: names are shown in a post that hides them:\n%s" % (style, hidden))

        # the banner and the name of the program can be turned off (--no_nfo_banner, --no_nfo_credit)
        for style in ("classic", "clean", "box", "scene", "elegant", "retro"):
            name = "opt_%s" % style
            r = run_ngpost(stub, work, [single], os.path.join(work, name + ".nzb"),
                           extra=["--gen_nfo", "--nfo_style", style, "--no_nfo_banner", "--no_nfo_credit"])
            check(r.returncode == 0, "%s: exit code %d\n%s" % (style, r.returncode, LAST_OUTPUT))
            bare = open(os.path.join(work, name + ".nfo"), encoding="utf-8-sig").read()
            check("movie.bin" in bare and name in bare, "%s: content lost without banner and credit:\n%s" % (style, bare))
            check("ngpost" not in bare.lower() and "github" not in bare.lower() and "posted with" not in bare.lower(),
                  "%s: the NFO still names the program:\n%s" % (style, bare))
        name = "opt_credit_only"
        r = run_ngpost(stub, work, [single], os.path.join(work, name + ".nzb"), extra=["--gen_nfo", "--nfo_style", "clean", "--no_nfo_banner"])
        check(r.returncode == 0, "exit code %d\n%s" % (r.returncode, LAST_OUTPUT))
        only = open(os.path.join(work, name + ".nfo"), encoding="utf-8-sig").read()
        check("github.com" in only, "the credit line must stay when only the banner is off:\n" + only)

        # a style that does not exist: error, nothing is posted
        r = run_ngpost(stub, work, [single], os.path.join(work, "bad.nzb"), extra=["--gen_nfo", "--nfo_style", "fancy"])
        check(r.returncode != 0 and "nfo_style" in LAST_OUTPUT, "a wrong style should be an error\n" + LAST_OUTPUT)
        check(not os.path.exists(os.path.join(work, "bad.nfo")), "an NFO was written with a wrong style")
    finally:
        stub.stop()


def NGPOST_STYLES_DEFAULT_IS_SCENE(work, stub, single):
    nzb = os.path.join(work, "dflt.nzb")
    r = run_ngpost(stub, work, [single], nzb, extra=["--gen_nfo"])
    content = open(os.path.join(work, "dflt.nfo"), encoding="utf-8-sig").read()
    return r.returncode == 0 and "RELEASE" in content and "\u2590" in content


def test_nfo_writer_unit(work):
    # NfoWriter: six styles, ASCII, widths, long names, hidden names
    qmake = shutil.which("qmake") or shutil.which("qmake-qt5")
    if not qmake:
        print("      (qmake not found: this test is skipped)")
        return
    here = os.path.dirname(os.path.abspath(__file__))
    build = os.path.join(work, "unit_nfo_writer")
    os.makedirs(build)
    r = subprocess.run([qmake, os.path.join(here, "unit", "nfo_writer_test.pro")], cwd=build, capture_output=True, text=True)
    check(r.returncode == 0, "qmake failed\n" + r.stdout + r.stderr)
    r = subprocess.run(["make", "-j4"], cwd=build, capture_output=True, text=True)
    check(r.returncode == 0, "build failed\n" + r.stdout[-2000:] + r.stderr[-2000:])
    r = subprocess.run([os.path.join(build, "nfo_writer_test")], capture_output=True, text=True)
    check(r.returncode == 0, "unit test failed\n" + r.stdout + r.stderr)


def test_settings_transfer_unit(work):
    # SettingsTransfer: what is exported (never a secret nor a path), how an import merges into a configuration
    qmake = shutil.which("qmake") or shutil.which("qmake-qt5")
    if not qmake:
        print("      (qmake not found: this test is skipped)")
        return
    here = os.path.dirname(os.path.abspath(__file__))
    build = os.path.join(work, "unit_settings_transfer")
    os.makedirs(build)
    r = subprocess.run([qmake, os.path.join(here, "unit", "settings_transfer_test.pro")], cwd=build, capture_output=True, text=True)
    check(r.returncode == 0, "qmake failed\n" + r.stdout + r.stderr)
    r = subprocess.run(["make", "-j4"], cwd=build, capture_output=True, text=True)
    check(r.returncode == 0, "build failed\n" + r.stdout[-2000:] + r.stderr[-2000:])
    r = subprocess.run([os.path.join(build, "settings_transfer_test")], capture_output=True, text=True)
    check(r.returncode == 0, "unit test failed\n" + r.stdout + r.stderr)



def test_speed_tuner_unit(work):
    # SpeedTuner: the number of connections and the Article size advised from the measures of a speed test
    qmake = shutil.which("qmake") or shutil.which("qmake-qt5")
    if not qmake:
        print("      (qmake not found: this test is skipped)")
        return
    here = os.path.dirname(os.path.abspath(__file__))
    build = os.path.join(work, "unit_speed_tuner")
    os.makedirs(build)
    r = subprocess.run([qmake, os.path.join(here, "unit", "speed_tuner_test.pro")], cwd=build, capture_output=True, text=True)
    check(r.returncode == 0, "qmake failed\n" + r.stdout + r.stderr)
    r = subprocess.run(["make", "-j4"], cwd=build, capture_output=True, text=True)
    check(r.returncode == 0, "build failed\n" + r.stdout[-2000:] + r.stderr[-2000:])
    r = subprocess.run([os.path.join(build, "speed_tuner_test")], capture_output=True, text=True)
    check(r.returncode == 0, "unit test failed\n" + r.stdout + r.stderr)


def test_yenc_unit(work):
    # Yenc (rapidyenc): the output decodes to the data with the right CRC32, follows the yEnc rules,
    # and every kernel the CPU can run (SSE2, AVX2, AVX-512...) gives the same bytes
    qmake = shutil.which("qmake") or shutil.which("qmake-qt5")
    if not qmake:
        print("      (qmake not found: this test is skipped)")
        return
    here = os.path.dirname(os.path.abspath(__file__))
    build = os.path.join(work, "unit_yenc")
    os.makedirs(build)
    r = subprocess.run([qmake, os.path.join(here, "unit", "yenc_test.pro")], cwd=build, capture_output=True, text=True)
    check(r.returncode == 0, "qmake failed\n" + r.stdout + r.stderr)
    r = subprocess.run(["make", "-j4"], cwd=build, capture_output=True, text=True)
    check(r.returncode == 0, "build failed\n" + r.stdout[-2000:] + r.stderr[-2000:])
    r = subprocess.run([os.path.join(build, "yenc_test")], capture_output=True, text=True)
    check(r.returncode == 0, "unit test failed\n" + r.stdout + r.stderr)


def test_sfv_unit(work):
    # SfvFile: format of the SFV check file, reading of files made by other programs, CRC32 of a file
    qmake = shutil.which("qmake") or shutil.which("qmake-qt5")
    if not qmake:
        print("      (qmake not found: this test is skipped)")
        return
    here = os.path.dirname(os.path.abspath(__file__))
    build = os.path.join(work, "unit_sfv")
    os.makedirs(build)
    r = subprocess.run([qmake, os.path.join(here, "unit", "sfv_file_test.pro")], cwd=build, capture_output=True, text=True)
    check(r.returncode == 0, "qmake failed\n" + r.stdout + r.stderr)
    r = subprocess.run(["make", "-j4"], cwd=build, capture_output=True, text=True)
    check(r.returncode == 0, "build failed\n" + r.stdout[-2000:] + r.stderr[-2000:])
    r = subprocess.run([os.path.join(build, "sfv_file_test")], capture_output=True, text=True)
    check(r.returncode == 0, "unit test failed\n" + r.stdout + r.stderr)


def test_post_preview_unit(work):
    # PostPreview: volumes, par2, Articles, temporary space and upload time worked out before a post
    qmake = shutil.which("qmake") or shutil.which("qmake-qt5")
    if not qmake:
        print("      (qmake not found: this test is skipped)")
        return
    here = os.path.dirname(os.path.abspath(__file__))
    build = os.path.join(work, "unit_post_preview")
    os.makedirs(build)
    r = subprocess.run([qmake, os.path.join(here, "unit", "post_preview_test.pro")], cwd=build, capture_output=True, text=True)
    check(r.returncode == 0, "qmake failed\n" + r.stdout + r.stderr)
    r = subprocess.run(["make", "-j4"], cwd=build, capture_output=True, text=True)
    check(r.returncode == 0, "build failed\n" + r.stdout[-2000:] + r.stderr[-2000:])
    r = subprocess.run([os.path.join(build, "post_preview_test")], capture_output=True, text=True)
    check(r.returncode == 0, "unit test failed\n" + r.stdout + r.stderr)


def test_dry_run(work):
    # --dry_run: the preview of the post is printed, nothing is connected, nothing is posted, no nzb is written
    stub = NntpStub().start()
    try:
        f1 = os.path.join(work, "a.bin")
        f2 = os.path.join(work, "b.bin")
        make_file(f1, 300_000, 41)
        make_file(f2, 200_000, 42)
        nzb = os.path.join(work, "dry.nzb")
        r = run_ngpost(stub, work, [f1, f2], nzb, extra=["--dry_run", "--compress", "--gen_par2", "--par2_pct", "10", "--rar_size", "1"])
        check(r.returncode == 0, "exit code %d\n%s" % (r.returncode, LAST_OUTPUT))
        check("Dry run" in r.stdout, "no preview printed\n" + LAST_OUTPUT)
        check("2 item(s)" in r.stdout, "items not shown\n" + LAST_OUTPUT)
        check("To upload" in r.stdout and "Temporary space" in r.stdout, "lines missing\n" + LAST_OUTPUT)
        check(not os.path.exists(nzb), "an nzb was written by a dry run")
        check(len(stub.accepted) == 0, "a dry run posted Articles")
    finally:
        stub.stop()


def test_wheel_guard_unit(work):
    # WheelGuard: the wheel over a number box or a list that is not selected scrolls the page instead of changing the value
    qmake = shutil.which("qmake") or shutil.which("qmake-qt5")
    if not qmake:
        print("      (qmake not found: this test is skipped)")
        return
    here = os.path.dirname(os.path.abspath(__file__))
    build = os.path.join(work, "unit_wheel_guard")
    os.makedirs(build)
    r = subprocess.run([qmake, os.path.join(here, "unit", "wheel_guard_test.pro")], cwd=build, capture_output=True, text=True)
    check(r.returncode == 0, "qmake failed\n" + r.stdout + r.stderr)
    r = subprocess.run(["make", "-j4"], cwd=build, capture_output=True, text=True)
    check(r.returncode == 0, "build failed\n" + r.stdout[-2000:] + r.stderr[-2000:])
    env = dict(os.environ, QT_QPA_PLATFORM="offscreen")
    r = subprocess.run([os.path.join(build, "wheel_guard_test")], capture_output=True, text=True, env=env)
    check(r.returncode == 0, "unit test failed\n" + r.stdout + r.stderr)


def test_post_queue_unit(work):
    # queue of the posts: the order, the writes grouped in a batch (a list of 600 posts of Auto Posting froze the program)
    qmake = shutil.which("qmake") or shutil.which("qmake-qt5")
    if not qmake:
        print("      (qmake not found: this test is skipped)")
        return
    here = os.path.dirname(os.path.abspath(__file__))
    build = os.path.join(work, "unit_post_queue")
    os.makedirs(build)
    r = subprocess.run([qmake, os.path.join(here, "unit", "post_queue_test.pro")], cwd=build, capture_output=True, text=True)
    check(r.returncode == 0, "qmake failed\n" + r.stdout + r.stderr)
    r = subprocess.run(["make", "-j4"], cwd=build, capture_output=True, text=True)
    check(r.returncode == 0, "build failed\n" + r.stdout[-2000:] + r.stderr[-2000:])
    r = subprocess.run([os.path.join(build, "post_queue_test")], capture_output=True, text=True)
    check(r.returncode == 0, "unit test failed\n" + r.stdout + r.stderr)


def test_nzb_password_unit(work):
    # password read in the head of the NZB (History of the posts without archive made before 1.7.3)
    qmake = shutil.which("qmake") or shutil.which("qmake-qt5")
    if not qmake:
        print("      (qmake not found: this test is skipped)")
        return
    here = os.path.dirname(os.path.abspath(__file__))
    build = os.path.join(work, "unit_nzb_password")
    os.makedirs(build)
    r = subprocess.run([qmake, os.path.join(here, "unit", "nzb_password_test.pro")], cwd=build, capture_output=True, text=True)
    check(r.returncode == 0, "qmake failed\n" + r.stdout + r.stderr)
    r = subprocess.run(["make", "-j4"], cwd=build, capture_output=True, text=True)
    check(r.returncode == 0, "build failed\n" + r.stdout[-2000:] + r.stderr[-2000:])
    r = subprocess.run([os.path.join(build, "nzb_password_test")], capture_output=True, text=True)
    check(r.returncode == 0, "unit test failed\n" + r.stdout + r.stderr)


def test_quick_search_unit(work):
    # quick search (Ctrl+K): the whole history is searched, the lines cut are counted, "show all in the History" is the last line
    qmake = shutil.which("qmake") or shutil.which("qmake-qt5")
    if not qmake:
        print("      (qmake not found: this test is skipped)")
        return
    here = os.path.dirname(os.path.abspath(__file__))
    build = os.path.join(work, "unit_quick_search")
    os.makedirs(build)
    r = subprocess.run([qmake, os.path.join(here, "unit", "quick_search_test.pro")], cwd=build, capture_output=True, text=True)
    check(r.returncode == 0, "qmake failed\n" + r.stdout + r.stderr)
    r = subprocess.run(["make", "-j4"], cwd=build, capture_output=True, text=True)
    check(r.returncode == 0, "build failed\n" + r.stdout[-2000:] + r.stderr[-2000:])
    env = dict(os.environ, QT_QPA_PLATFORM="offscreen")
    r = subprocess.run([os.path.join(build, "quick_search_test")], capture_output=True, text=True, env=env)
    check(r.returncode == 0, "unit test failed\n" + r.stdout + r.stderr)


def test_export_import_settings(work):
    # --export_settings / --import_settings: no password in the file, the new servers are off, the old config is kept, nothing is posted
    nzbdir = os.path.join(work, "nzb")
    os.makedirs(nzbdir)
    src = os.path.join(work, "a.conf")
    with open(src, "w") as f:
        f.write("lang = EN\nnzbPath = %s\nRAR_PASS = topsecretrar\nnfo_style = retro\nnotify_ok = ON\n"
                "notify_discord = https://discord.com/api/webhooks/1/SECRETTOKEN\nnotify_email_pass = MAILSECRET\nnotify_ntfy = https://ntfy.sh/privatetopic\nnotify_slack = https://hooks.slack.com/SLACKSECRET\nprofile = Film|1|1|1|1|10|0\n\n"
                "[server]\nhost = news.example.com\nport = 563\nssl = true\nuser = pino\npass = serverpass\nconnection = 20\nenabled = true\nnzbCheck = false\n" % nzbdir)
    exported = os.path.join(work, "exported.txt")
    r = subprocess.run([NGPOST, "--conf", src, "--export_settings", exported], capture_output=True, text=True,
                       env=dict(os.environ, HOME=work), timeout=60)
    check(r.returncode == 0, "export: exit code %d\n%s%s" % (r.returncode, r.stdout, r.stderr))
    content = open(exported).read()
    for needle in ("nfo_style = retro", "notify_ok = ON", "profile = Film|1|1|1|1|10|0", "host = news.example.com", "user = pino"):
        check(needle in content, "export: '%s' is missing" % needle)
    for secret in ("topsecretrar", "SECRETTOKEN", "serverpass", nzbdir, "pass =", "MAILSECRET", "privatetopic", "SLACKSECRET"):
        check(secret not in content, "export: '%s' must not be in the file" % secret)

    dst = os.path.join(work, "b.conf")
    with open(dst, "w") as f:
        f.write("lang = FR\nnzbPath = %s\n\n" % nzbdir)
    r = subprocess.run([NGPOST, "--conf", dst, "--import_settings", exported], capture_output=True, text=True,
                       env=dict(os.environ, HOME=work), timeout=60)
    check(r.returncode == 0, "import: exit code %d\n%s%s" % (r.returncode, r.stdout, r.stderr))
    merged = open(dst).read()
    for needle in ("nfo_style = retro", "profile = Film|1|1|1|1|10|0", "host = news.example.com", "enabled = false", "lang = EN"):
        check(needle in merged, "import: '%s' is missing in the config" % needle)
    check("nzbPath = %s" % nzbdir in merged, "import: the folder of this computer must stay")
    check(os.path.isfile(dst + ".before-import"), "import: the old config was not kept")
    check("lang = FR" in open(dst + ".before-import").read(), "import: the copy is not the old config")

    bad = os.path.join(work, "bad.txt")
    with open(bad, "w") as f:
        f.write("lang = DE\n")
    r = subprocess.run([NGPOST, "--conf", dst, "--import_settings", bad], capture_output=True, text=True,
                       env=dict(os.environ, HOME=work), timeout=60)
    check(r.returncode != 0, "import: a file that is not a file of settings must be refused")
    check("lang = EN" in open(dst).read(), "import: the config changed after a refused file")


def test_queue_post_uses_its_servers(work):
    # a post that has its own servers (profile) keeps them in the queue file and only uses them;
    # servers that are not in the configuration anymore: the enabled servers are used
    import json
    stub = NntpStub(policy=slow).start()
    first = os.path.join(work, "first.bin")
    make_file(first, 400_000, 71)
    try:
        start_and_kill(stub, work, [first], os.path.join(work, "first.nzb"), after=2)
    finally:
        stub.stop()
    entries = queue_entries(work)
    check(len(entries) == 1 and "servers" not in entries[0], "unexpected queue entry: %s" % entries)

    a, b = NntpStub().start(), NntpStub().start()
    try:
        datas = {}
        posts = []
        for name, servers, seed in [("onb", ["user@127.0.0.1:%d" % b.port], 72), ("gone", ["nobody@10.9.9.9:119"], 73)]:
            path = os.path.join(work, name + ".bin")
            datas[name] = make_file(path, 600_000, seed)
            entry = dict(entries[0])
            entry.update({"id": "test-" + name, "files": [path], "nzb": os.path.join(work, name + ".nzb"),
                          "nzbFinal": False, "servers": servers})
            posts.append(entry)
        path = os.path.join(work, "ngPost_queue.json")
        with open(path) as f:
            root = json.load(f)
        root["posts"] = posts
        with open(path, "w") as f:
            json.dump(root, f)

        r = run_ngpost_conf([a, b], work, [], None, conns=2, threads=1, extra=["--resume_queue"])
        check(r.returncode == 0, "exit code %d\n%s" % (r.returncode, LAST_OUTPUT[-2000:]))
        on_a, on_b = set(a.rebuild_files()), set(b.rebuild_files())
        check(b.rebuild_files().get("onb.bin") == datas["onb"], "the post with its own server is not complete on it")
        check("onb.bin" in on_b and "onb.bin" not in on_a,
              "the post with its own server went elsewhere: A %s, B %s" % (sorted(on_a), sorted(on_b)))
        check("gone.bin" in on_a | on_b, "the post whose server is gone was not posted: A %s, B %s\n%s"
              % (sorted(on_a), sorted(on_b), LAST_OUTPUT[-2000:]))
    finally:
        a.stop()
        b.stop()


def test_rar_password_variables(work):
    # a fake "rar" that only reads the default switches from ONE environment variable, like the real one:
    # RAR before the version 7.10, RARINISWITCHES after. The password must reach both kinds of RAR, and if a RAR
    # ignores it, the post must stop before anything is uploaded (never post a clear archive as if it were protected)
    if sys.platform == "win32":
        print("SKIP  (fake rar is a shell script)")
        return
    fake = os.path.join(work, "bin", "rar")
    os.makedirs(os.path.dirname(fake))
    with open(fake, "w") as f:
        f.write('''#!/usr/bin/env python3
import os, sys
mode = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "mode")).read().strip()
args = sys.argv[1:]
var = {"old": "RAR", "new": "RARINISWITCHES"}.get(mode)
sw = os.environ.get(var, "") if var else ""
if args[0] == "a":
    archive = [a for a in args if a.endswith(".rar")][0]
    enc = "-hp" in sw or any(a.startswith("-hp") for a in args)
    open(archive, "wb").write(b"Rar!" + (b"ENC" if enc else b"CLEAR") + os.urandom(20000))
    print("Adding    %s    OK" % archive)
elif args[0] == "lt":
    data = open(args[-1], "rb").read(8)
    if b"ENC" in data:
        print("Enter password (will not be echoed) for %s:" % args[-1])
        sys.exit(11)
    print("Flags: solid")
''')
    os.chmod(fake, 0o755)
    for mode, ok in (("old", True), ("new", True), ("none", False)):
        with open(os.path.join(work, "bin", "mode"), "w") as f:
            f.write(mode)
        tmp = os.path.join(work, "tmp-" + mode)
        os.makedirs(tmp)
        src = os.path.join(work, "rp-%s.bin" % mode)
        make_file(src, 30_000, 71)
        nzb = os.path.join(work, "rp-%s.nzb" % mode)
        stub = NntpStub().start()
        try:
            r = run_ngpost_conf([stub], work, [src], nzb, conns=1, threads=1,
                                extra=["--compress", "--rar_name", "rparch" + mode, "--rar_pass", "secret"],
                                conf_extra="TMP_DIR = %s\nRAR_PATH = %s\nRAR_SIZE = 0\n" % (tmp, fake))
            out = r.stdout + r.stderr
            if ok:
                check(r.returncode == 0 and os.path.isfile(nzb), "mode %s: the post failed:\n%s" % (mode, out[-1500:]))
            else:
                check(not os.path.isfile(nzb), "a clear RAR archive was posted:\n" + out[-1500:])
                check("WITHOUT the password" in out, "no clear error:\n" + out[-1500:])
        finally:
            stub.stop()


class FakeReceiver:
    """small HTTP server for the tests of After the post: /upload (fails the first `fail` times, or always with
    fail < 0) and /api (SABnzbd: mode=addfile)"""
    def __init__(self, fail=0):
        import http.server, threading
        self.uploads, self.sab, self.fail = [], [], fail
        outer = self

        class H(http.server.BaseHTTPRequestHandler):
            def log_message(self, *a):
                pass

            def do_POST(self):
                body = self.rfile.read(int(self.headers.get("Content-Length", 0)))
                url = urllib.parse.urlparse(self.path)
                q = dict(urllib.parse.parse_qsl(url.query))
                code, answer = 200, b"OK"
                if url.path == "/upload":
                    if outer.fail < 0 or len(outer.uploads) < outer.fail:
                        code = 500
                    outer.uploads.append((code, body))
                elif url.path == "/api":
                    outer.sab.append((q, body))
                    answer = b'{"status": true, "nzo_ids": ["SABnzbd_nzo_1"]}'
                self.send_response(code)
                self.send_header("Content-Length", str(len(answer)))
                self.end_headers()
                self.wfile.write(answer)

        self.server = http.server.ThreadingHTTPServer(("127.0.0.1", 0), H)
        self.port = self.server.server_address[1]
        threading.Thread(target=self.server.serve_forever, daemon=True).start()

    def stop(self):
        self.server.shutdown()


def after_post_conf(work, recv, watch, extra=""):
    return ("nzb_copy = ON\nnzb_copy_folder = %s\nNZB_UPLOAD_URL = http://127.0.0.1:%d/upload\n"
            "nzb_send = ON\nnzb_send_to = MySab\nnzb_send_category = tv\n"
            "NZB_POST_CMD = touch \"%s/cmd___nzbName__\"\n%s"
            "\n[downloader]\nname = MySab\ntype = sabnzbd\nurl = http://127.0.0.1:%d\napi_key = sabkey\ncategory = movies\n\n"
            % (watch, recv.port, work, extra, recv.port))


def test_after_post_destinations(work):
    # once the post is complete, its NZB is copied in a folder (never over another file), sent to NZB_UPLOAD_URL
    # (tried again after a failure) and to SABnzbd with the category chosen, and NZB_POST_CMD runs; the
    # command line waits for the sendings before closing
    if sys.platform == "win32":
        print("SKIP  (uses touch)")
        return
    recv = FakeReceiver(fail=1)
    hist = os.path.join(work, "history.csv")
    watch = os.path.join(work, "watch", "sub")   # created by ngPost
    stub = NntpStub().start()
    try:
        src = os.path.join(work, "after.bin")
        make_file(src, 100_000, 81)
        nzb = os.path.join(work, "after.nzb")
        os.makedirs(watch)
        with open(os.path.join(watch, "after.nzb"), "w") as f:
            f.write("an older file")
        r = run_ngpost_conf([stub], work, [src], nzb, conns=1, threads=1,
                            env_extra={"NGPOST_AFTER_RETRY_MS": "300"}, conf_extra=after_post_conf(work, recv, watch, "POST_HISTORY = %s\n" % hist))
        out = r.stdout + r.stderr
        check(r.returncode == 0 and os.path.isfile(nzb), "the post failed:\n" + out[-2000:])
        data = open(nzb, "rb").read()
        with open(os.path.join(watch, "after.nzb")) as f:
            check(f.read() == "an older file", "a file of the folder was overwritten")
        copy = os.path.join(watch, "after (2).nzb")
        check(os.path.isfile(copy) and open(copy, "rb").read() == data, "no copy in the folder:\n" + out[-2000:])
        check(not glob.glob(os.path.join(watch, "*.part")), "a .part file was left in the folder")
        check([c for c, _ in recv.uploads] == [500, 200], "uploads: %s\n%s" % ([c for c, _ in recv.uploads], out[-2000:]))
        check(b'filename="after.nzb"' in recv.uploads[-1][1] and data in recv.uploads[-1][1], "the uploaded file is wrong")
        check(len(recv.sab) == 1 and recv.sab[0][0].get("mode") == "addfile" and recv.sab[0][0].get("cat") == "tv"
              and recv.sab[0][0].get("apikey") == "sabkey", "SABnzbd: %s" % [q for q, _ in recv.sab])
        check("Next try in" in out and "sent to" in out, "the tries are not in the log:\n" + out[-2000:])
        check(last_history(hist)[20] == "OK", "NZB sent column: %r" % last_history(hist))
        for _ in range(30):
            if os.path.isfile(os.path.join(work, "cmd_after")):
                break
            time.sleep(0.1)
        check(os.path.isfile(os.path.join(work, "cmd_after")), "NZB_POST_CMD did not run")
    finally:
        stub.stop()
        recv.stop()


def test_after_post_not_complete(work):
    # a post with Articles missing: its NZB is not sent anywhere and NZB_POST_CMD does not run;
    # a sending that always fails ends with an error after its tries, the NZB stays where it is
    if sys.platform == "win32":
        print("SKIP  (uses touch)")
        return
    recv = FakeReceiver()
    hist = os.path.join(work, "history.csv")
    watch = os.path.join(work, "watch")
    stub = NntpStub(policy=lambda article, attempt: b"441 posting failed" if article.part == 2 else None).start()
    try:
        src = os.path.join(work, "miss.bin")
        make_file(src, 100_000, 82)
        nzb = os.path.join(work, "miss.nzb")
        r = run_ngpost_conf([stub], work, [src], nzb, conns=1, threads=1,
                            env_extra={"NGPOST_AFTER_RETRY_MS": "200"}, conf_extra=after_post_conf(work, recv, watch, "POST_HISTORY = %s\n" % hist))
        out = r.stdout + r.stderr
        check(os.path.isfile(nzb), "no nzb:\n" + out[-2000:])
        check(last_history(hist)[20] == "NOT SENT", "NZB sent column of an incomplete post: %r" % last_history(hist))
        check("The NZB is not sent" in out, "nothing said:\n" + out[-2000:])
        check(not os.path.isdir(watch) and not recv.uploads and not recv.sab, "the NZB of an incomplete post was sent")
        time.sleep(0.5)
        check(not os.path.isfile(os.path.join(work, "cmd_miss")), "NZB_POST_CMD ran for an incomplete post")
    finally:
        stub.stop()
        recv.stop()

    recv = FakeReceiver(fail=-1)
    hist2 = os.path.join(work, "history2.csv")
    stub = NntpStub().start()
    try:
        src = os.path.join(work, "fail.bin")
        make_file(src, 50_000, 83)
        nzb = os.path.join(work, "fail.nzb")
        r = run_ngpost_conf([stub], work, [src], nzb, conns=1, threads=1, env_extra={"NGPOST_AFTER_RETRY_MS": "200"},
                            conf_extra="NZB_UPLOAD_URL = http://user:topsecretpw@127.0.0.1:%d/upload\nPOST_HISTORY = %s\n" % (recv.port, hist2))
        out = r.stdout + r.stderr
        check(last_history(hist2)[20] == "FAILED", "NZB sent column after the last try: %r" % last_history(hist2))
        check(len(recv.uploads) == 4, "%d tries instead of 4:\n%s" % (len(recv.uploads), out[-2000:]))
        check("could not be sent" in out and "It is still in" in out, "no final error:\n" + out[-2000:])
        check("topsecretpw" not in out, "the password of the address is in the log")
        check(os.path.isfile(nzb), "the NZB is gone")
    finally:
        stub.stop()
        recv.stop()


TESTS = [test_single_file, test_several_files_and_folder, test_obfuscation,
         test_retry_after_refusals, test_wrong_password, test_some_logins_refused,
         test_article_always_refused_on_one_connection, test_server_going_down,
         test_other_server_used, test_second_round, test_too_many_failures,
         test_repost_missing, test_repost_nothing_to_do, test_repost_still_failing,
         test_originals_kept_when_articles_failed, test_repost_cleans_and_deletes_originals,
         test_queue_resume_after_crash, test_queue_continue_after_crash, test_queue_continue_compressed, test_backup_server, test_speed_test, test_speed_tuner_unit, test_yenc_unit, test_sfv_unit, test_post_preview_unit, test_wheel_guard_unit, test_quick_search_unit, test_post_queue_unit, test_nzb_password_unit, test_version_numbers_agree, test_dry_run, test_sfv_file, test_queue_file_gone, test_queue_missing_articles,
         test_queue_used_by_another_ngpost, test_phase_durations, test_progress_line_has_eta, test_groups_are_cleaned,
         test_help_pages, test_latency_is_measured, test_feedback_forms,
         test_duplicate_is_skipped, test_history_columns, test_history_password_without_archive, test_nzb_password_xml_characters, test_verify_ok, test_verify_missing_is_posted_again, test_verify_on_another_server,
         test_verify_server_unreachable, test_check_nzb_command_line, test_check_old_posts, test_verify_crash_not_posted_again, test_nfo_file, test_nfo_media_info, test_profiles_and_par2_default, test_post_checker_unit, test_move_posted, test_move_posted_never_overwrites,
         test_move_posted_kept_when_articles_failed, test_move_posted_options, test_posted_mover_unit, test_newznab_unit, test_downloader_unit, test_saved_searches_unit, test_search_history_unit, test_nzb_editor_unit, test_group_search_unit, test_notifications,
         test_notification_when_all_done, test_version_number_unit, test_post_request_unit, test_translations_compiled,
         test_speed_limiter_unit, test_speed_limit, test_process_text_unit,
         test_7z_folder_without_recursion, test_rar_password_variables, test_after_post_destinations, test_after_post_not_complete, test_post_list, test_post_list_unit,
         test_queue_order_unit, test_queue_keeps_order_priority_pause, test_post_profile_unit, test_nfo_writer_unit, test_nfo_styles,
         test_queue_post_uses_its_servers, test_settings_transfer_unit, test_export_import_settings, test_more_notifications]


def main():
    global NGPOST
    if len(sys.argv) != 2 or not os.access(sys.argv[1], os.X_OK):
        sys.exit(__doc__)
    NGPOST = os.path.abspath(sys.argv[1])
    failed = 0
    for t in TESTS:
        with tempfile.TemporaryDirectory(prefix="ngpost-test-") as work:
            try:
                t(work)
                print("PASS  %s" % t.__name__)
            except Exception as e:  # noqa: BLE001
                failed += 1
                print("FAIL  %s: %s" % (t.__name__, e))
                if not isinstance(e, AssertionError):
                    traceback.print_exc()
                print("---- output of the last ngPost run ----\n%s----" % LAST_OUTPUT[-9000:])
    print("\n%d/%d tests passed" % (len(TESTS) - failed, len(TESTS)))
    sys.exit(1 if failed else 0)


if __name__ == "__main__":
    main()
