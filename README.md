# de — the Undo's Hat Linux package manager

A small, dependency-free package manager written in C++17. Packages live
in a repo directory as `<name>-<version>.tar.gz` plus a matching
`<name>-<version>.meta` file (simple `key: value` text).

## Build

```sh
cd pkgmgr
make
```

## Commands

```
de install   <pkg>       install a package (extracts into DE_ROOT)
de remove    <pkg>       remove an installed package (best-effort)
de list                  list installed packages
de search    <term>      search the repo index for a package
de info      <pkg>       show metadata for a package
de update                rebuild the local repo index cache
```

## Config (environment variables, all optional)

- `DE_REPO` — path to the package repo (default `/var/lib/de/repo`)
- `DE_ROOT` — install root, i.e. where packages get extracted (default `/`)
- `DE_DB` — installed-package database file (default `/var/lib/de/installed.db`)

## Try it

```sh
export DE_REPO=/path/to/some/repo   # a folder of <name>-<version>.tar.gz + .meta
export DE_ROOT=/tmp/test-root
export DE_DB=/tmp/test-root/installed.db

./pkgmgr/de search mypkg
./pkgmgr/de install mypkg
./pkgmgr/de list
./pkgmgr/de remove mypkg
```

## Known limitations / next steps

- `de remove` currently only drops the entry from the installed database —
  it doesn't yet track which files a package placed on disk, so it can't
  delete them. A file manifest per install is the natural next step.
- `depends:` in `.meta` files is informational only; there's no dependency
  resolution yet.
- No package signing/checksums yet.

## License

MIT — see `LICENSE`.
