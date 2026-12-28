#!/usr/bin/env python3
"""Point templates at the newest upstream source and list what needs building.

  plan.py [--check-libs]

Rewrites srcpkgs/*/template in place and prints a JSON list of the packages
whose exact version_revision is not in the latest release. Never runs any
upstream code.
"""
import glob, hashlib, io, json, os, re, subprocess, sys, tarfile, urllib.request

REPO = "Greenstorm5417/void-packages-green"
ARCH = "x86_64"
# package: (what to follow, file holding the upstream version, regex)
CARGO = ("Cargo.toml", r'(?m)^version = "([\d.]+)"')
TRACK = {
    "mangowc": ("head", "meson.build", r"version : '([\d.]+)'"),
    "glance": ("head", *CARGO),
    "simple-bar": ("head", *CARGO),
    "simple-osd": ("head", *CARGO),
    "kisslock": ("head", None, None),
    "simple-gui-login": ("head", None, None),
    "fetch": ("tag", None, None),
    "dwl": ("tag", None, None),
    "hp-mute-leds": ("tag", None, None),
}


def log(*a):
    print(*a, file=sys.stderr)


def get(url):
    req = urllib.request.Request(url, headers={"User-Agent": "void-packages-green"})
    if url.startswith("https://api.github.com/") and os.environ.get("GH_TOKEN"):
        req.add_header("Authorization", "Bearer " + os.environ["GH_TOKEN"])
    with urllib.request.urlopen(req, timeout=60) as r:
        return r.read()


def field(text, name):
    return re.search(rf'(?m)^{name}="?([^"\n]*)"?$', text)[1]


def put(text, **kw):
    for k, v in kw.items():
        text, n = re.subn(rf"(?m)^{k}=.*$", f"{k}={v}", text)
        assert n == 1, k
    return text


def newer(a, b):
    """True if version a is newer than b, by xbps's own rules."""
    return subprocess.run(["xbps-uhelper", "cmpver", a, b]).returncode == 1


def upstream(home, mode):
    """Return (commit, tag version or None)."""
    env = dict(os.environ, GIT_TERMINAL_PROMPT="0")
    args = ["--tags"] if mode == "tag" else []
    out = subprocess.run(["git", "ls-remote", *args, home] + ([] if args else ["HEAD"]),
                         check=True, capture_output=True, text=True, env=env, timeout=60).stdout
    refs = dict(reversed(l.split("\t")) for l in out.splitlines())
    if mode == "head":
        return refs["HEAD"], None
    tags = {}
    for ref, sha in refs.items():
        m = re.fullmatch(r"refs/tags/v?(\d+(?:\.\d+)*)(\^\{\})?", ref)
        if m and (m[2] or m[1] not in tags):  # ^{} is the commit behind an annotated tag
            tags[m[1]] = sha
    best = max(tags, key=lambda v: [int(x) for x in v.split(".")])
    return tags[best], best


def bump(pkg):
    path = f"srcpkgs/{pkg}/template"
    text = open(path).read()
    mode, vfile, vre = TRACK[pkg]
    home, old = field(text, "homepage"), field(text, "version")
    commit, version = upstream(home, mode)
    if commit == field(text, "_commit") and field(text, "checksum") != "0":
        return
    assert re.fullmatch(r"[0-9a-f]{40}", commit)
    data = get(f"{home}/archive/{commit}.tar.gz")
    if mode == "head":
        with tarfile.open(fileobj=io.BytesIO(data)) as t:
            top = t.next()  # archive entries carry the commit time
            base = old.split(".git")[0]
            if vfile:
                base = re.search(vre, t.extractfile(f"{top.name.split('/')[0]}/{vfile}").read().decode())[1]
        version = f"{base}.git{top.mtime}"
    if version != old and not newer(version, old):
        log(f"{pkg}: upstream {version} is not newer than {old}, skipping")
        return
    text = put(text, _commit=commit, checksum=hashlib.sha256(data).hexdigest())
    if version != old:
        text = put(text, version=version, revision=1)
    open(path, "w").write(text)
    log(f"{pkg}: {old} -> {version} ({home}/commit/{commit})")


def pkgver(pkg):
    text = open(f"srcpkgs/{pkg}/template").read()
    return f"{pkg}-{field(text, 'version')}_{field(text, 'revision')}"


def broken_libs(pkg):
    """True if the published package needs a library version Void no longer ships."""
    r = subprocess.run(["xbps-install", "-r", "/tmp/libcheck", "-C", "/tmp/libcheck/conf", "-n",
                        f"--repository=https://github.com/{REPO}/releases/latest/download",
                        "--repository=https://repo-default.voidlinux.org/current", pkg],
                       capture_output=True, text=True)
    out = r.stdout + r.stderr
    if r.returncode and re.search(r"unresolvable shlib|unresolved shlib|MISSING", out):
        log(f"{pkg}: needs a rebuild:\n{out[-500:]}")
        return True
    if r.returncode:
        log(f"{pkg}: library check inconclusive (rc={r.returncode}):\n{out[-500:]}")
    return False


def main():
    pkgs = sorted(os.path.basename(os.path.dirname(p)) for p in glob.glob("srcpkgs/*/template"))
    for pkg in pkgs:
        if pkg not in TRACK:
            continue
        try:
            bump(pkg)
        except Exception as e:  # one dead upstream must not block the others
            print(f"::warning::{pkg}: update check failed: {e!r}", file=sys.stderr)
    assets = {a["name"] for a in json.loads(get(f"https://api.github.com/repos/{REPO}/releases/latest"))["assets"]}
    todo = []
    for pkg in pkgs:
        have = f"{pkgver(pkg)}.{ARCH}.xbps" in assets
        if have and "--check-libs" in sys.argv and broken_libs(pkg):
            path = f"srcpkgs/{pkg}/template"
            text = open(path).read()
            open(path, "w").write(put(text, revision=int(field(text, "revision")) + 1))
            have = False
        log(f"{pkgver(pkg)}: {'unchanged' if have else 'BUILD'}")
        if not have:
            todo.append(pkg)
    print(json.dumps(todo))


main()
