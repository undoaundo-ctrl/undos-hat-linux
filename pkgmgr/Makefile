CXX = g++
CXXFLAGS = -std=c++17 -O2 -Wall

# Add de-flatpak-sync right along your existing targets
all: de de-flatpak-sync

# Keep your existing 'de:' rule here exactly as it is in your current Makefile.
# For example, if it compiles from de.cpp or multiple files, do not touch it!

de-flatpak-sync: flatpak_sync.cpp
	$(CXX) $(CXXFLAGS) flatpak_sync.cpp -o de-flatpak-sync

clean:
	rm -f de-flatpak-sync

all: de de-flatpak-sync de-gentoo-sync-all

de-gentoo-sync-all: gentoo_sync_all.cpp
	$(CXX) $(CXXFLAGS) gentoo_sync_all.cpp -o de-gentoo-sync-all
