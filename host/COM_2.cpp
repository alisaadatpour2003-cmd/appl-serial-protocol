// ConsoleApplication2.cpp : This file contains the 'main' function. Program execution begins and ends there.
//

#include "iostream"
#include "stdio.h"
#include "stdlib.h"
#include "windows.h"
#include "stdint.h"

#define sample_piont 1000
#define exe_point 10000
#define LOOP_FREQUENCY 2

bool succuss;
DWORD64 dwProcessAffinity, dwSystemAffinity, dwThreadAffinity;
uint64_t PRC_AFNT, CPU_CNT;
HANDLE process;

int64_t cnt, FRQ_S = LOOP_FREQUENCY;
LARGE_INTEGER tick, li;
int64_t tim[100];
int64_t QP_FRQ, QP_CNT, QP_PRD, QP_CNT_PRE, QP_CNT_DIF;
int64_t QP_CNT_START, QP_CNT_NEXT;
int64_t LOOP_PRD;
int32_t RUN = 1;
int32_t k, m, n;
int32_t Recieved_Packet_Size[1000000];
int64_t delta_time[1000000];
int64_t Delay_Log[sample_piont], delay, delay_max;
int64_t Jitter_Log[sample_piont], jitter, jitter_max;
int64_t Max_Jitter = 0;
int64_t tim1, tim2, dtim;
int64_t dt_cnt, dt[10000];


///usb

BYTE test[] = "Hello Microcontroller!!!";

DWORD bytesRead;
DWORD bytesWritten;
DWORD errors;
COMSTAT status;
HANDLE hCom;

int32_t data_cnt, data_error;
char data[10] = "Hello";

uint8_t rxbuffer[20];
uint8_t txbuffer[20];
uint8_t Bytes_Received;
uint8_t USB_RX;
uint8_t adress;

///

////APPL

#define APPL_RX_BUFFER_SIZE 4096
#define APPL_TX_BUFFER_SIZE 4096
#define APPL_CRC_ERROR 0xFF
#define APPL_FLAG_ERROR 0xFE
#define APPL_OK 0
#define APPL_BUFFER_FULL 1
#define APPL_PACKET_SIZE 9
#define APPL_DATA_SIZE 6
#define APPL_ADRESS_SIZE 128

uint8_t APPL_TX_BUFFER[APPL_TX_BUFFER_SIZE];
int32_t APPL_TX_SIZE;
uint8_t APPL_RX_BUFFER[APPL_RX_BUFFER_SIZE];
int32_t APPL_RX_IN_POINTER;
int32_t APPL_RX_OUT_POINTER;
uint8_t APPL_RX_BUF_ERROR;


uint8_t CRC8(uint8_t* data, uint8_t crc, uint8_t len);
void APPL_PACK(uint8_t adress, uint8_t* DATA, uint8_t* PACK_OUT);
uint8_t APPL_UNPACK(uint8_t* PACK_IN, uint8_t* PACK_OUT);
void APPL_SCAN(void);
uint8_t APPL_MEM_CPY(uint8_t* INPUT_BUFFER, uint32_t RCEIVED_BYTES);
uint8_t APPL_ADD_PACKET(uint8_t adress, uint8_t* DATA);
void APPL_RECEIVE_CALLBACK(uint8_t rx_adress, uint8_t rx_data[6]);
void APPL_TRANSMIT(void);


const uint8_t crc8_table[256] = {
        0,155,173,54,193,90,108,247,25,130,180,47,216,67,117,238,
        50,169,159,4,243,104,94,197,43,176,134,29,234,113,71,220,
        100,255,201,82,165,62,8,147,125,230,208,75,188,39,17,138,
        86,205,251,96,151,12,58,161,79,212,226,121,142,21,35,184,
        200,83,101,254,9,146,164,63,209,74,124,231,16,139,189,38,
        250,97,87,204,59,160,150,13,227,120,78,213,34,185,143,20,
        172,55,1,154,109,246,192,91,181,46,24,131,116,239,217,66,
        158,5,51,168,95,196,242,105,135,28,42,177,70,221,235,112,
        11,144,166,61,202,81,103,252,18,137,191,36,211,72,126,229,
        57,162,148,15,248,99,85,206,32,187,141,22,225,122,76,215,
        111,244,194,89,174,53,3,152,118,237,219,64,183,44,26,129,
        93,198,240,107,156,7,49,170,68,223,233,114,133,30,40,179,
        195,88,110,245,2,153,175,52,218,65,119,236,27,128,182,45,
        241,106,92,199,48,171,157,6,232,115,69,222,41,178,132,31,
        167,60,10,145,102,253,203,80,190,37,19,136,127,228,210,73,
        149,14,56,163,84,207,249,98,140,23,33,186,77,214,224,123 };

uint8_t CRC8(uint8_t* data, uint8_t crc, uint8_t len) 
{
    for (uint8_t i = 0; i < len; i++) {
        crc = crc8_table[data[i] ^ crc];
    }
    return crc;
}

void APPL_PACK(uint8_t adress, uint8_t* DATA_IN, uint8_t* PACK_OUT)
{
    PACK_OUT[7] = 0;
    PACK_OUT[0] = adress | 0x80;
    for (uint8_t i = 0; i < APPL_DATA_SIZE; i++) {
        PACK_OUT[i + 1] = DATA_IN[i] & 0x7F;
        PACK_OUT[7] |= (DATA_IN[i] & 0x80) >> (7 - i);
    }
    PACK_OUT[8] = CRC8(PACK_OUT, 0, 8);
    PACK_OUT[7] |= (PACK_OUT[8] & 0x80) >> 1;
    PACK_OUT[8] &= 0x7F;
}

uint8_t APPL_UNPACK(uint8_t* PACK_IN, uint8_t* DATA_OUT)
{
    if (!(PACK_IN[0] & 0x80)) return APPL_FLAG_ERROR;
    uint8_t adress = (PACK_IN[0] & 0x7F);
    uint8_t crc = CRC8(PACK_IN, 0, 7);
    uint8_t temp_data = PACK_IN[7] & 0xBF;
    crc = CRC8(&temp_data, crc,1);
    temp_data = PACK_IN[8] | ((PACK_IN[7] & 0x40) << 1);
    crc = CRC8(&temp_data, crc, 1);
    if (crc) return APPL_CRC_ERROR;
    for (uint8_t i = 0; i < APPL_DATA_SIZE; i++) {
        temp_data = PACK_IN[i + 1];
        if (PACK_IN[7] & (1 << i))
        {
            temp_data |= 0x80;
        }
        DATA_OUT[i] = temp_data;
    }
    return adress;
}

void APPL_SCAN(void) 
{
    uint8_t APPL_RX_PACKET[APPL_PACKET_SIZE];
    uint8_t APPL_RX_DATA[APPL_DATA_SIZE];
    uint8_t APPL_ADRESS;
    uint32_t APPL_RX_IN_POINTER_ = APPL_RX_IN_POINTER;
    if (APPL_RX_BUF_ERROR == APPL_BUFFER_FULL) {
        APPL_RX_OUT_POINTER = APPL_RX_IN_POINTER_ + 1;
        if (APPL_RX_OUT_POINTER >= APPL_RX_BUFFER_SIZE) {
            APPL_RX_OUT_POINTER = 0;
        }
    }
    uint32_t APPL_RX_UNREAD = APPL_RX_IN_POINTER_ - APPL_RX_OUT_POINTER;
    if (APPL_RX_UNREAD < 0) APPL_RX_UNREAD += APPL_RX_BUFFER_SIZE;
    while (APPL_RX_UNREAD >= APPL_PACKET_SIZE) {
        if (APPL_RX_BUFFER[APPL_RX_OUT_POINTER] & 0x80) {
            for (uint32_t i = 0; i < 9; i++) {
                APPL_RX_PACKET[i] = APPL_RX_BUFFER[APPL_RX_OUT_POINTER];
                APPL_RX_OUT_POINTER++;
                if (APPL_RX_OUT_POINTER >= APPL_RX_BUFFER_SIZE) {
                    APPL_RX_OUT_POINTER = 0;
                }
            }
            APPL_ADRESS = APPL_UNPACK(APPL_RX_PACKET, APPL_RX_DATA);
            APPL_RECEIVE_CALLBACK(APPL_ADRESS, APPL_RX_DATA);
        }
        else {
            APPL_RX_OUT_POINTER++;
            if (APPL_RX_OUT_POINTER >= APPL_RX_BUFFER_SIZE) {
                APPL_RX_OUT_POINTER = 0;
            }
        }
        APPL_RX_UNREAD = APPL_RX_IN_POINTER_ - APPL_RX_OUT_POINTER;
        if (APPL_RX_UNREAD < 0)APPL_RX_UNREAD += APPL_RX_BUFFER_SIZE;
    }
    APPL_RX_BUF_ERROR = APPL_OK;
}

uint8_t APPL_MEM_CPY(uint8_t* INPUT_BUFFER, uint32_t RCEIVED_BYTES) {
    uint32_t APPL_RX_UNREAD = APPL_RX_IN_POINTER - APPL_RX_OUT_POINTER;
    if (APPL_RX_UNREAD < 0) APPL_RX_UNREAD += APPL_RX_BUFFER_SIZE;
    for (uint32_t i = 0; i < RCEIVED_BYTES; i++) {
        APPL_RX_BUFFER[APPL_RX_IN_POINTER] = INPUT_BUFFER[i];
        APPL_RX_IN_POINTER++;
        if (APPL_RX_IN_POINTER >= APPL_RX_BUFFER_SIZE) {
            APPL_RX_IN_POINTER = 0;
        }
    }
    if (APPL_RX_UNREAD + RCEIVED_BYTES >= APPL_RX_BUFFER_SIZE)
    {
        APPL_RX_BUF_ERROR = APPL_BUFFER_FULL;
    }
    return APPL_RX_BUF_ERROR;
}

uint8_t APPL_ADD_PACKET(uint8_t adress, uint8_t* DATA) {
    if (APPL_TX_SIZE + APPL_PACKET_SIZE < APPL_TX_BUFFER_SIZE) 
    {
        APPL_PACK(adress, DATA, &APPL_TX_BUFFER[APPL_TX_SIZE]);
        APPL_TX_SIZE += APPL_PACKET_SIZE;   
        return APPL_OK;
    }
    else {
        return APPL_BUFFER_FULL;
    }
}

void APPL_RECEIVE_CALLBACK(uint8_t rx_adress, uint8_t rx_data[6])
{
    if (rx_adress < APPL_ADRESS_SIZE)
    {//Data Received
        data_cnt++;
        memcpy(rx_data, rxbuffer, 6);
        adress = rx_adress;

    }
    else {//Packet Error
        data_error++;
    }
}

void APPL_TRANSMIT(void)
{
    if (!WriteFile(hCom, APPL_TX_BUFFER, APPL_TX_SIZE, &bytesWritten, NULL)) {
        // Handle error
    }
    APPL_TX_SIZE = 0;
}

////


void init(void)
{
    succuss = GetProcessAffinityMask(GetCurrentProcess(), &dwProcessAffinity, &dwSystemAffinity);
    if (succuss) {
        std::cout << "GetProcessAffinityMask succussful\r\n";
        std::cout << "dwSystemAffinity: " << std::hex << dwSystemAffinity << "\r\n";
        std::cout << "dwProcessAffinity: " << std::hex << dwProcessAffinity << "\r\n";
    }
    else {
        std::cout << "GetProcessAffinityMask failure\r\n";
    }
    PRC_AFNT = dwSystemAffinity;
    CPU_CNT = 0;
    while ((PRC_AFNT > 1) || (CPU_CNT >= 64)) {
        PRC_AFNT = PRC_AFNT >> 1;
        CPU_CNT++;
    }
    dwProcessAffinity = 1ull << CPU_CNT;
    succuss = SetProcessAffinityMask(GetCurrentProcess(), dwProcessAffinity);
    if (succuss) {
        std::cout << "SetProcessAffinityMask succussful\r\n";
        std::cout << "dwProcessAffinity: " << std::hex << dwProcessAffinity << "\r\n";
    }
    else {
        std::cout << "SetProcessAffinityMask failure\r\n";
    }
    dwThreadAffinity = dwProcessAffinity;
    succuss = SetThreadAffinityMask(GetCurrentThread(), dwThreadAffinity);
    if (succuss) {
        std::cout << "SetThreadAffinityMask succussful\r\n";
        std::cout << "dwThreadAffinity: " << std::hex << dwProcessAffinity << "\r\n";
    }
    else {
        std::cout << "SetProcessAffinityMask failure\r\n";
    }
    succuss = SetPriorityClass(GetCurrentProcess(), REALTIME_PRIORITY_CLASS);
    if (succuss) {
        std::cout << "SetPriorityClass succussful\r\n";
        std::cout << "CurrentProcess: REALTIME_PRIORITY_CLASS\r\n";
    }
    else {
        std::cout << "SetPriorityClass failure\r\n";
    }
    QueryPerformanceFrequency((LARGE_INTEGER*)&QP_FRQ);
    LOOP_PRD = QP_FRQ / FRQ_S;
    QueryPerformanceCounter((LARGE_INTEGER*)&QP_CNT_START);
    QP_CNT_NEXT = QP_CNT_START + LOOP_PRD;
    QP_CNT_PRE = QP_CNT_START;
    std::cout << std::dec;
}

void time_init(void)
{
    QueryPerformanceCounter((LARGE_INTEGER*)&QP_CNT_START);
    QP_CNT_NEXT = QP_CNT_START + LOOP_PRD;
    QP_CNT_PRE = QP_CNT_START;
}

int main()
{
    init();
    k = 0;
    m = 0;
    int tmp_pointer = 0;
    

    // Open the COM port
    hCom = CreateFileA("\\\\.\\COM7",
        GENERIC_READ | GENERIC_WRITE,
        0,
        NULL,
        OPEN_EXISTING,
        0,
        NULL);

    if (hCom == INVALID_HANDLE_VALUE)
    {
        printf("Failed to open COM port\n");
        return 1;
    }

    // Configure the COM port for overlapped I/O
    COMMTIMEOUTS timeouts = { 0 };
    timeouts.ReadIntervalTimeout = 0;
    timeouts.ReadTotalTimeoutConstant = 0;
    timeouts.ReadTotalTimeoutMultiplier = 0;
    timeouts.WriteTotalTimeoutConstant = 0;
    timeouts.WriteTotalTimeoutMultiplier = 0;

    if (!SetCommTimeouts(hCom, &timeouts))
    {
        printf("Failed to set COM port timeouts\n");
        CloseHandle(hCom);
        return 1;
    }

    while (1)
    {
        // Get the number of bytes in the input buffer

        std::cout << "Bytes_Read: " << bytesRead << std::endl;

        
        txbuffer[0]++;
        txbuffer[1] = 0;
        txbuffer[2] = 0;
        txbuffer[3] = 150;
        txbuffer[4] = 200;
        txbuffer[5] = 250;
        txbuffer[6] = 6;
        txbuffer[7] = 7;
        txbuffer[8] = 8;
        txbuffer[9] = 9;

        txbuffer[1] = 1;
        APPL_ADD_PACKET(11, txbuffer);
        txbuffer[1] = 2;
        APPL_ADD_PACKET(22, txbuffer);

        APPL_TRANSMIT();

        if (!ClearCommError(hCom, &errors, &status))
        {
            printf("Failed to get COM port status\n");
            break;
        }
        if (status.cbInQue > 0)
        {
            if (!ReadFile(hCom, rxbuffer, status.cbInQue, &bytesRead, NULL))
            {
                printf("Failed to read from COM port\n");
                break;
            }
        }
        APPL_MEM_CPY(rxbuffer, status.cbInQue);

        APPL_SCAN();

        std::cout << "Bytes_Written: " << bytesRead << std::endl;
        std::cout << "data: " << (int)rxbuffer[0] << std::endl;

        while (QP_CNT < QP_CNT_NEXT) {
            QueryPerformanceCounter((LARGE_INTEGER*)&QP_CNT);
        }
        QP_CNT_NEXT += LOOP_PRD;
        QP_CNT_DIF = QP_CNT - QP_CNT_PRE;
        QP_CNT_PRE = QP_CNT;
    }

    return 0;
}
