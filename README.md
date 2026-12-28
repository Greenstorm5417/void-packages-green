# void-packages-green

Personal Void Linux (x86_64 glibc) packages, built by GitHub Actions and signed.

Packages: `dwl`, `fetch`, `glance`, `kisslock`, `simple-bar`, `simple-gui-login`, `simple-osd`.
`dwl` and `simple-gui-login` have one user's settings compiled in.

Use it by putting this in `/etc/xbps.d/10-green.conf`:

    repository=https://github.com/Greenstorm5417/void-packages-green/releases/latest/download/

The signing key's public half is in `keys/`; its file name is the fingerprint.

## Updating a package

    ./update.sh kisslock            # newest upstream commit
    ./update.sh kisslock <commit>   # a specific commit

This pins the commit and checksum and bumps `revision`. Review the diff, then
commit and push. Nothing changes until a pin is changed here.
To rebuild against newer Void libraries, bump `revision` and push.
