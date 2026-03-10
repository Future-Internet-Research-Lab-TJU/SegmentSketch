#include <iostream>
#include <algorithm>
#include <string>
#include "./SegmentSketch/SegmentSketch.h"
#include <fstream>
#include <sstream>
#include <unordered_map>
#include <cstdint>
#include <map>
#include "inputadaptor.h"

#define MEM 250 * 1024 //Bytes
#define key_len 4


vector<uint32_t> packets;
unordered_map<uint32_t, uint32_t> perflowsize;
unordered_map<uint32_t, uint32_t> segmentFlowsize;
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

void fileReaderPcap(const char *filename)
{
	packets.clear();
	segmentFlowsize.clear();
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
	for (auto pr : perflowsize)
    {
        uint32_t dst_segment = GetN(pr.first);
        segmentLength[dst_segment]++;
    }
	cout << "Memory: " << MEM/1024 << "KB. " << perflowsize.size() << " flows, " << packets.size() << " packets read " <<
     segmentFlowsize.size() << " CIDR read." << endl;
}



void segment_flowsize(int memory)
{
    SegmentSketch mysketch(memory);
    uint64_t counter = 0;
    for(size_t i = 0; i < packets.size(); i++)
    {
        mysketch.Insert(packets[i], key_len, counter);
    }
    double ARE = 0, AAE = 0;
	double real_val, est_val;
    uint8_t n = 0;
	for (auto pr : segmentFlowsize)
	{
		est_val = mysketch.QuerySegmentAverageFlowsize(pr.first, key_len) * SEGMENT_LENGTH;
		real_val = pr.second;
		double dist = abs(est_val - real_val);
		ARE += double(dist / real_val) / SEGMENT_LENGTH, AAE += dist / SEGMENT_LENGTH;
	}
	ARE /= segmentFlowsize.size(), AAE /= segmentFlowsize.size();
	cout << "S_avg" << "\t"
		 << ARE << "\t"
		 << AAE << endl;
}

int main()
{
	const char* fileName = "./traces/Synthesis.csv";
	fileReaderCsv(fileName);
	for(int i = 0; i <= 9; i++)
	{
		segment_flowsize(MEM + i * 50 * 1024);
	}
    return 0;
}