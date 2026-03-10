#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <unordered_map>
#include <chrono>
#include "./SegmentSketch/SegmentSketch.h"
#include "inputadaptor.h"

#pragma GCC optimize(3)

using namespace std;
using namespace std::chrono;

const int WARM_UP_TIME = 20;
const int RUN_TIME = 20;

#define key_len 4

#define MEM 600 * 1024

vector<uint32_t> packets;
unordered_map<uint32_t, int> perflowsize;
unordered_map<uint32_t, int> segmentFlowsize;
unordered_map<uint32_t, uint8_t> segmentLength;

void fileReaderDat(const char *filename)
{
	packets.clear();
	segmentFlowsize.clear();
	ifstream fin(filename, ios::binary);
	ios::sync_with_stdio(false);
    int i = 0;
	char key[13];
	while (1)
	{
		fin.read(key, 13);
		if (fin.gcount() < 13)
			break;
        uint32_t dst;
		memcpy(&dst, key + 4, 4);
		packets.push_back(dst);
        perflowsize[dst]++;
        uint32_t dst_segment = GetN(dst);
        segmentFlowsize[dst_segment]++;
	}
	fin.close();
    for (auto pr : perflowsize)
    {
        uint32_t dst_segment = GetN(pr.first);
        segmentLength[dst_segment]++;
    }
	cout << "Memory: " << MEM/1024 << "KB. " << perflowsize.size() << " flows, " << packets.size() << " packets read " <<
     segmentFlowsize.size() << " CIDR read." << endl;
}

void fileReaderPcap(const char *filename)
{
	packets.clear();
	perflowsize.clear();
	uint64_t buf_size = 1000000000;
    InputAdaptor* adaptor = new InputAdaptor(filename, buf_size);
    edge_t_s t;
    adaptor->Reset();
    while(adaptor->GetNext(&t) == 1)
    {
		uint32_t dst = t.dst_ip;
		packets.push_back(dst);
		perflowsize[dst]++;
		uint32_t dst_segment = GetN(dst);
        segmentFlowsize[dst_segment]++;
    }
	cout << "Memory: " << MEM/1024 << "KB. " << perflowsize.size() << " flows, " << packets.size() << " packets read " <<
     segmentFlowsize.size() << " CIDR read." << endl;
}

void fileReaderCsv(const char *filename)
{
	packets.clear();
	segmentFlowsize.clear();
	ifstream fin(filename);
    string line;
    while (getline(fin, line))
	{
		istringstream iss(line);
        string token;
        vector<std::string> tokens;

        while (std::getline(iss, token, ',')) {
            tokens.push_back(token);
        }

        if (tokens.size() < 6) continue;
		uint32_t dst = ipToInt(tokens[1]);
		uint32_t dst_segment = GetN(dst);
		packets.push_back(dst);
		perflowsize[dst]++;
		segmentFlowsize[dst_segment]++;
	}
	fin.close();
	cout << "Memory: " << MEM/1024 << "KB. " << perflowsize.size() << " flows, " << packets.size() << " packets read " <<
     segmentFlowsize.size() << " CIDR read." << endl;
}

void test_Mysketch(int memory, double &insert_time)
{
    SegmentSketch mysketch(memory);
    uint64_t counter = 0;
	steady_clock::time_point t1 = steady_clock::now();
    for (auto key : packets)
        mysketch.Insert(key, key_len, counter);
		steady_clock::time_point t2 = steady_clock::now();
	duration<double> time_span1 = duration_cast<duration<double>>(t2 - t1);
	insert_time = time_span1.count();
}

void test_throughput(int memory)
{
	double ave_insert_time = 0;
	for (int i = 0; i < WARM_UP_TIME + RUN_TIME; ++i)
	{
		double insert_time, query_time;
		test_Mysketch(memory, insert_time);
		if (i >= WARM_UP_TIME)
			ave_insert_time += insert_time;
	}
	ave_insert_time /= RUN_TIME;
	double insert_throughput = packets.size() / ave_insert_time / 1e6;
	cout << "SS\t" << insert_throughput << "\t" << endl;
}

int main()
{
	ios::sync_with_stdio(0);
	cin.tie(0);
	cout.tie(0);
	string filename = "./traces/Synthesis.csv";
	std::cout << "\ndatset\t" << filename << " throughput test: " << endl;
	fileReaderCsv(filename.c_str());
	std::cout << "sketch\tinsert" << endl;
	test_throughput(MEM);
	std::cout << "\nSuccessfully exit!" << endl;
	return 0;
}
