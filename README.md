# de — the Undo's Hat Linux With Gentoo & Flatpak Package Alternative PAckage Manager 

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

## Try it

```sh
1: git clone https://github.com/undoaundo-ctrl/undos-hat-linux
also "cd pkgmgr after that run "make""
2: run export DE_REPO=~/undos-hat-linux/my-local-repo
3: sudo ./de-flatpak-sync and sudo ./de-gentoo-sync-all
4: ./de update
5: ./de search "the packages you want to installed in flatpak and gentoo portage repo" or just flatpak-org-gimp-gimp
6: DE_REPO=~/undos-hat-linux/my-local-repo DE_ROOT=$HOME ./de install flatpak-org-gimp-gimp
7: sudo ~/usr/bin/flatpak-org-gimp-gimp (change the GIMP to your packages name also dont with the version) 
8: it will install! in you system. but you need to be careful ! dont install two time of a packages!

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
