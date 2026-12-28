# void-packages-green

Personal signed Void Linux packages (x86_64, glibc), built by GitHub Actions.

**The C packages are compiled for Zen 4 (`-march=znver4`) and will crash on older CPUs.**
`dwl` and `simple-gui-login` also contain one user's personal configuration.

## How it works

Every six hours, and on each push, the workflow:

1. checks upstream (`scripts/plan.py`): `mangowc`, `kisslock`, `simple-*` and `glance`
   follow the newest commit, `fetch`, `dwl` and `hp-mute-leds` the newest release;
2. builds only packages whose exact `version_revision` is not published yet, or that
   need a rebuild because a Void library changed;
3. adds them to the unchanged packages from the last release, signs, publishes, and
   commits the new versions.

If a build fails, for example because a patch no longer applies, the old package stays.

To rebuild after editing a template or patch, raise `revision` in that template.

## Use

    # /etc/xbps.d/00-green.conf (sorts before Void's own repo)
    repository=https://github.com/Greenstorm5417/void-packages-green/releases/latest/download

Copy the file in `keys/` to `/var/db/xbps/keys/`.

`mangowc` has the same name as Void's package. Run `xbps-pkgdb -m repolock mangowc` so
it always comes from here.
