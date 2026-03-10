# SegmentSketch: A High-Performance Sketch for Network Segment Range Measurement

---
### Paper

__Zhuo Li, Kai Gou, Liu jindian, Yu Zhang, Kang Zhao, Jian Shi.__ 
SegmentSketch: A High-Performance Sketch for Network Segment Range Measurement.

---
### Files
- HeavyPart.h: the heavy part of SegmentSketch
- LightPart.h: the light part of SegmentSketch
- SegmentPart.h：the segment part of SegmentSketch
- SegmentSketch.h：the implementation of SegmentSketch
- param.h: the parameters of SegmentSketch
- BOBHash32.h: the hash functions
- function.h: the function of ip address processing
- frequency.cpp：flow size estiamtion
- persistence.cpp: flow persistence estimation
- segment.cpp: segment average flow size estimation
- throughput.cpp: throughput
---

### Compile and Run the examples
SegmentSketch is implemented with C++. We show how to compile the examples on
Ubuntu with g++ and make.

#### Requirements
- Ensure __g++__, __make__ and _lpcap_ packet are installed.  Our experimental platform is
  equipped with Ubuntu 20.04

  - Prepare the test files.
   - You can use Real-life Transactional, CAIDA, MAWI, DataCenter and so on to test its performance. The code can support  multiple file formats, including .pcap, .dat and .csv.
   - You can use the dataset _1.pcap_ to test.


   #### Compile
- Compile examples with make

```
    $ make frequency
    $ make persistence
    $ make segment
    $ make throughput
```

- The g++ compiler should be suitable 


#### Run
- Run the examples, and the program will output some statistics. 

```
    $ ./frequency.exe
    $ ./persistence.exe
    $ ./segment.exe
    $ ./throughput.exe
```
