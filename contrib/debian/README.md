
Debian
====================
This directory contains files used to package digibyte-iid/digibyte-iiqt
for Debian-based Linux systems. If you compile digibyte-iid/digibyte-iiqt yourself, there are some useful files here.

## digibyte: URI support ##


digibyte-iiqt.desktop  (Gnome / Open Desktop)
To install:

	sudo desktop-file-install digibyte-iiqt.desktop
	sudo update-desktop-database

If you build yourself, you will either need to modify the paths in
the .desktop file or copy or symlink your digibyte-iiqt binary to `/usr/bin`
and the `../../share/pixmaps/digibyte128.png` to `/usr/share/pixmaps`

digibyte-iiqt.protocol (KDE)

