CXX      := g++
CXXFLAGS := -std=c++17 -O2 -Wall -Wextra
TARGET   := de

.PHONY: all clean install

all: $(TARGET)

$(TARGET): de.cpp
	$(CXX) $(CXXFLAGS) -o $(TARGET) de.cpp

install: $(TARGET)
	install -Dm755 $(TARGET) $(DESTDIR)/usr/bin/$(TARGET)

clean:
	rm -f $(TARGET)
