GCC = g++
CFLAGS = -std=c++11 -O2
FILES = frequency persistence segment throughput

all: $(FILES)

frequency: frequency.cpp
	$(GCC) $(CFLAGS) frequency.cpp -o frequency.exe -lpcap

persistence: persistence.cpp
	$(GCC) $(CFLAGS) persistence.cpp -o persistence.exe -lpcap

segment: segment.cpp
	$(GCC) $(CFLAGS) segment.cpp -o segment.exe -lpcap

throughput: throughput.cpp
	$(GCC) $(CFLAGS) throughput.cpp -o throughput.exe -lpcap

clean:
	rm $(all) -f *~ *.o $.out