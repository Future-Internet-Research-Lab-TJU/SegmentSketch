#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <unordered_map>
#include "function.h"
#include "./SegmentSketch/SegmentSketch.h"
#include "inputadaptor.h"

using namespace std;

#define key_len 4 //DIP

//total memory size
#define memTot 250 * 1024 //KB

#define mem_in_byte memTot

vector<uint32_t> packets;
unordered_map<uint32_t, int> flowPacketCount;

// Reading method of the dataset in .dat files
void fileReaderDat(const char *filename)
{
	packets.clear();
	flowPacketCount.clear();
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
        flowPacketCount[dst]++;
	}
	fin.close();
	cout << flowPacketCount.size() << " flows, " 
		<< packets.size() << " packets read " << endl;
}

// Reading method of the dataset in .csv or .txt files
void fileReaderCsv(const char *filename)
{
	packets.clear();
	flowPacketCount.clear();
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
		uint32_t DIP = ipToInt(tokens[1]);
		uint32_t NetworkAddress = GetN(DIP);
		packets.push_back(DIP);
		flowPacketCount[DIP]++;
	}
	fin.close();
	cout << "Memory: " << mem_in_byte/1024 << "KB. " << flowPacketCount.size() << " flows, " 
		<< packets.size() << " packets." << endl;
}

// Reading method of the dataset in .pcap files
void fileReaderPcap(const char *filename)
{
	packets.clear();
	flowPacketCount.clear();
	uint64_t buf_size = 1000000000;
    InputAdaptor* adaptor = new InputAdaptor(filename, buf_size);
    edge_t_s t;
    adaptor->Reset();
    while(adaptor->GetNext(&t) == 1)
    {
		uint32_t dst = t.dst_ip;
		packets.push_back(dst);
		flowPacketCount[dst]++;
    }
	cout << flowPacketCount.size() << " flows, " 
		<< packets.size() << " packets read " << endl;
}

void test_Mysketch(int memory)
{
    SegmentSketch mysketch(memory);
    uint64_t counter = 0;
    int k = 0;
    for(size_t i = 0; i < packets.size(); i++)
    {
        mysketch.Insert(packets[i], key_len, counter);
    }
    double ARE = 0, AAE = 0;
	for (auto pr : flowPacketCount)
	{
		string DIP = ipToString(pr.first);
		int est_val = mysketch.QueryPerFlowsize(pr.first, key_len);
		int real_val = pr.second;
		int dist = abs(est_val - real_val);
		ARE += (double)dist / real_val, AAE += dist;
	}
	ARE /= flowPacketCount.size(), AAE /= flowPacketCount.size();
	cout << "Mine\t"
		 << ARE << "\t"
		 << AAE << endl;
} 


int main()
{
	string filename = "Synthesis.csv";
	cout << "\ndataset: " << filename << "\tper-flow flowsize estimation: " << endl;
	fileReaderCsv(filename.c_str());;
	test_Mysketch(mem_in_byte);
	cout << "\nSuccessfully exit!" << endl;
	return 0;
}
