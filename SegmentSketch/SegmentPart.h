#ifndef Sub
#define Sub

#include <cstring>
#include <algorithm>
#include "BOBHash32.h"
#include <iostream>
#include "../function.h"
#include "param.h"

// Each bucket has three fields: flow size counter, persistence counter, and persistence flag; totaling 17 bits.
struct SegmentBucket
{
    uint8_t flowsize_counter;
    uint8_t persistent_counter;
    //bool flag; FlagArray(instead of))
};

struct SBucketArray
{
    SegmentBucket bucket[SEGMENT_LENGTH];
};

struct FlagArray
{
	bool flag[SEGMENT_LENGTH];
};

class SegmentPart
{
protected:
	FlagArray *fArray[HASH_NUM];
    SBucketArray *fpArray[HASH_NUM]; //m substructures, each containing an array of w_m buckets.
	BOBHash32 *bobhash[HASH_NUM];
	int index[HASH_NUM];
	uint32_t length = 0;

public:
	SegmentPart() {}
	SegmentPart(uint64_t Memory) { Init(Memory); }
	~SegmentPart() {Clear();}

	void Init(uint64_t Memory) //KB * 1024 * 8 bit
	{
		length = Memory * 8 / (17 * SEGMENT_LENGTH) / HASH_NUM; //bit
        for(int i = 0; i < HASH_NUM; ++i)
        {
			fArray[i] = new FlagArray[length];
			fpArray[i] = new SBucketArray[length];
			memset(fArray[i], 0, sizeof(FlagArray) * length);
			memset(fpArray[i], 0, sizeof(SBucketArray) * length);
			bobhash[i] = new BOBHash32(750 + i);
        }
	}

	void Clear()
	{
		for (int i = 0; i < HASH_NUM; ++i)
		{
			delete[] fArray[i];
			delete[] fpArray[i];
			delete bobhash[i];
		}
	}

	void NewWindow()
	{
		for(int i = 0; i < HASH_NUM; ++i)
        {
			memset(fArray[i], 0, sizeof(FlagArray) * length);
		}
	}

	// 0 indicates that at least one of flowsize or persistence has overflowed.
	// 1 indicates successful insertion.
	// 2 indicates that the CU part needs to be checked.
	// cu_insert being true indicates that CU has been executed, and false indicates that CU has not yet been executed.
	// persistFlag and flowsizeFlag being false indicates an overflow.
	uint8_t Insert(uint32_t key, uint32_t len, uint32_t *hashvalue, bool LInsert, bool &pFlag, bool &fFlag)
	{
		uint8_t hAddr = GetH(key); //Obtain the host address of the destination IP
		uint8_t pMinval = UINT8_MAX;
		uint8_t fMinval = UINT8_MAX;
		bool onFlag = false;
		for (int i = 0; i < HASH_NUM; ++i)
		{
			index[i] = hashvalue[i] % length;
			if(fArray[i][index[i]].flag[hAddr] == on)
			{
				onFlag = true; //flag is on of existence
				pMinval = MIN(fpArray[i][index[i]].bucket[hAddr].persistent_counter, pMinval);
			}
			fMinval = MIN(fpArray[i][index[i]].bucket[hAddr].flowsize_counter, fMinval);
		}

		if(pMinval == tau_p && onFlag == true)// A persistence counter with its flag set to on has overflowed
		{
			pFlag = false;
			for (int i = 0; i < HASH_NUM; ++i)
			{
				fArray[i][index[i]].flag[hAddr] = off;
			}
		}
			
		else
		{
			for (int i = 0; i < HASH_NUM; ++i)
			{
				//No overflow occurs; the counter with a value equal to the minimum is incremented by 1, and the flag is set to off.
				if(fArray[i][index[i]].flag[hAddr] == on && fpArray[i][index[i]].bucket[hAddr].persistent_counter == pMinval)
				{
					++fpArray[i][index[i]].bucket[hAddr].persistent_counter;
					fArray[i][index[i]].flag[hAddr] = off;
				}
			}
			pFlag = true;
		}

		// All flow size counter values are 0 and CU has not been entered yet; return and insert into CU.
		if(fMinval == 0 && LInsert == false)
		{
			return 2;
		}

		// All flow size counters are 0 and have been inserted into the CU; update the flow size counters directly.
		else if((fMinval == 0 && LInsert == true) || (fMinval != 0 && fMinval != tau_2))
		{
			for (int i = 0; i < HASH_NUM; ++i)
			{
				if(fpArray[i][index[i]].bucket[hAddr].flowsize_counter == fMinval)
				{
					++fpArray[i][index[i]].bucket[hAddr].flowsize_counter;
					fFlag = true;
				}
			}
		}
		else if(fMinval == tau_2)
			fFlag == false;
		if(fFlag && pFlag)
			return 1;
		else
			return 0;
	}

	//Insert that only updates flowsize after L overflows.
	bool InsertFlowsize(uint32_t key, uint32_t len, uint32_t *hashvalue, bool &fFlag)
	{
		uint8_t hAddr = GetH(key);
		uint8_t fMinval = tau_2;
		for (int i = 0; i < HASH_NUM; ++i)
		{
			index[i] = hashvalue[i] % length; 
			fMinval = MIN(fpArray[i][index[i]].bucket[hAddr].flowsize_counter, fMinval);
		}

		if(fMinval < tau_2)
		{
			for (int i = 0; i < HASH_NUM; ++i)
			{
				if(fpArray[i][index[i]].bucket[hAddr].flowsize_counter == fMinval)
				{
					++fpArray[i][index[i]].bucket[hAddr].flowsize_counter;
					fFlag = true;
				}
			}
			return true;
		}
		
		else if(fMinval == tau_2)
		{
			fFlag = false;
			return false;
		}
		return false;
	}

	// Query
	uint8_t QueryFlowsize(uint32_t key, uint32_t len)
	{
		uint64_t hashvalue[HASH_NUM];
        uint32_t nAddr = GetN(key);
        uint8_t hAddr = GetH(key); 
		uint8_t fMinval = UINT8_MAX;
		for (int i = 0; i < HASH_NUM; ++i)
		{
			
			hashvalue[i] = bobhash[i]->run(reinterpret_cast<char*>(&nAddr), len);
			
			index[i] = hashvalue[i] % length;
			if(fpArray[i][index[i]].bucket[hAddr].flowsize_counter < fMinval)
				fMinval = fpArray[i][index[i]].bucket[hAddr].flowsize_counter;
		}
		return fMinval;
	}

	uint8_t QueryFlowsize(uint32_t key, uint32_t len, uint32_t *hashvalue)
	{
        uint32_t nAddr = GetN(key);
        uint8_t hAddr = GetH(key);
		uint8_t fMinval = UINT8_MAX;
		for (int i = 0; i < HASH_NUM; ++i)
		{
			index[i] = hashvalue[i] % length;
			if(fpArray[i][index[i]].bucket[hAddr].flowsize_counter < fMinval)
				fMinval = fpArray[i][index[i]].bucket[hAddr].flowsize_counter;
		}
		return fMinval;
	}

	uint8_t QueryPersistence(uint32_t key, uint32_t len)
	{
		uint64_t hashvalue[HASH_NUM];
        uint32_t nAddr = GetN(key);
        uint8_t hAddr = GetH(key);

		uint8_t pMinval = UINT8_MAX;
		for (int i = 0; i < HASH_NUM; ++i)
		{
			hashvalue[i] = bobhash[i]->run(reinterpret_cast<char*>(&nAddr), len);
			index[i] = hashvalue[i] % length;
			if(fpArray[i][index[i]].bucket[hAddr].persistent_counter < pMinval)
				pMinval = fpArray[i][index[i]].bucket[hAddr].persistent_counter;
		}
		return pMinval;
	}

	uint8_t QueryPersistence(uint32_t key, uint32_t len, uint32_t *hashvalue)
	{
        uint32_t nAddr = GetN(key);
        uint8_t hAddr = GetH(key);

		uint8_t pMinval = UINT8_MAX;
		for (int i = 0; i < HASH_NUM; ++i)
		{
			index[i] = hashvalue[i] % length;
			if(fpArray[i][index[i]].bucket[hAddr].persistent_counter < pMinval)
				pMinval = fpArray[i][index[i]].bucket[hAddr].persistent_counter;
		}
		return pMinval;
	}
};
#endif