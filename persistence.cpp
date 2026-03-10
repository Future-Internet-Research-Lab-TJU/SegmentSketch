#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <map>
#include "function.h"
#include "./SegmentSketch/SegmentSketch.h"
#include "inputadaptor.h"
#include <iostream>
#include <string>
#include <vector>


using namespace std;

#define MEM 250 * 1024
#define key_len 4
#define window 5000


struct persistenceCounter
{
    uint32_t counter;
    bool flag;
};

vector<uint32_t> packets;
map<uint32_t, persistenceCounter> flowPersistent;

void fileReaderDat(const char *filename)
{
	packets.clear();
	flowPersistent.clear();
	ifstream fin(filename, ios::binary);
	ios::sync_with_stdio(false);
    uint64_t i = 0;
	char key[13];
	while (1)
	{
        
		fin.read(key, 13);
		if (fin.gcount() < 13)
			break;
        uint32_t dst;
		memcpy(&dst, key + 4, 4);
		packets.push_back(dst);
		if(i % window == 0 && i != 0)
        {
            for(const auto& entry : flowPersistent)
            {
				uint32_t DIP = entry.first;
                if(flowPersistent[DIP].flag == off)
                {
                    flowPersistent[DIP].flag = on;
                }
            }
        }
        i++;
        if(flowPersistent[dst].flag == on)
        {
            flowPersistent[dst].counter++;
            flowPersistent[dst].flag = off;
        }
        
	}
	fin.close();
	std::cout << "Memory: " << MEM/1024 << "KB. " << flowPersistent.size() << " flows, " << packets.size() << " packets read. " << std::endl;
}

void fileReaderCsv(const char *filename)
{
	packets.clear();
	flowPersistent.clear();
	ifstream fin(filename);
    string line;
	uint64_t i = 0;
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
		packets.push_back(DIP);
		if(i % WINDOW_PACKETS_SIZE == 0 && i != 0)
        {
            for(const auto& entry : flowPersistent)
            {
				uint32_t DIP = entry.first;
                if(flowPersistent[DIP].flag == off)
                {
                    flowPersistent[DIP].flag = on;
                }
            }
        }
		i++;
        if(flowPersistent[DIP].flag == on)
        {
            flowPersistent[DIP].counter++;
            flowPersistent[DIP].flag = off;
        }

	}
	fin.close();
	cout << "Memory: " << MEM/1024 << "KB. " << flowPersistent.size() << " flows, " << packets.size() << " packets read. " << std::endl;
}

void fileReaderPcap(const char *filename)
{
	packets.clear();
	flowPersistent.clear();
	uint64_t buf_size = 1000000000;
    InputAdaptor* adaptor = new InputAdaptor(filename, buf_size);
    edge_t_s t;
    adaptor->Reset();
	int i = 0;
	while(adaptor->GetNext(&t) == 1)
    {
		uint32_t dst = t.dst_ip;
		packets.push_back(dst);
		if(i % window == 0 && i != 0)
        {
            for(const auto& entry : flowPersistent)
            {
				uint32_t DIP = entry.first;
                if(flowPersistent[DIP].flag == off)
                {
                    flowPersistent[DIP].flag = on;
                }
            }
        }
        i++;
        if(flowPersistent[dst].flag == on)
        {
            flowPersistent[dst].counter++;
            flowPersistent[dst].flag = off;
        }
    }
	std::cout << "Memory: " << MEM/1024 << "KB. " << flowPersistent.size() << " flows, " << packets.size() << " packets read. " << std::endl;
}

void test_mysketch(int memory)
{
    SegmentSketch mysketch(memory);
    uint64_t counter = 0;
    for(size_t i = 0; i < packets.size(); i++)
    {
        mysketch.Insert(packets[i], key_len, counter);
    }
    double ARE = 0, AAE = 0;
	for (auto pr : flowPersistent)
	{
		int est_val = mysketch.QueryPerFlowPersistence(pr.first, key_len);
		int real_val = pr.second.counter;
		int dist = abs(est_val - real_val);
		ARE += (double)dist / real_val, AAE += dist;
	}
	ARE /= flowPersistent.size(), AAE /= flowPersistent.size();
	cout << "Mine\t"
		 << ARE << "\t"
		 << AAE << endl;
}

int main()
{
    string filename = "Synthesis.csv";
	cout << "\ndataset: " << filename << "\tper-flow persistence estimation: " << endl;
	fileReaderCsv(filename.c_str());
    test_mysketch(MEM);
	return 0;
}
