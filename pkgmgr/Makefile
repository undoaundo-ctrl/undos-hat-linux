CXX = g++
CXXFLAGS = -std=c++17 -O2 -Wall

# Targets to build natively
all: de de-flatpak-sync

de: main.cpp
	$(CXX) $(CXXFLAGS) main.cpp -o de

de-flatpak-sync: flatpak_sync.cpp
	$(CXX) $(CXXFLAGS) flatpak_sync.cpp -o de-flatpak-sync

clean:
	rm -f de de-flatpak-sync

