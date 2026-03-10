#ifndef _PARAM_H
#define _PARAM_H

#include <iostream>
using namespace std;


#define L_MEM_RATIO 0.4
#define S_MEM_RATIO 0.5
#define H_MEM_RATIO 0.1

#define HASH_NUM 3
#define SEGMENT_LENGTH 256

#define on 0
#define off 1
#define tau_1 15
#define tau_p UINT32_MAX
#define tau_2 UINT8_MAX
#define tau_3 UINT32_MAX


#define WINDOW_PACKETS_SIZE 5000

#define GetFourBit(x, pos) ((x >> (4*((pos+1)%2))) & 0xF)

#define MAX(a, b) (a > b? a:b)
#define MIN(a, b) (a < b? a:b)
#endif
