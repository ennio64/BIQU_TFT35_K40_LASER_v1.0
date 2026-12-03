#include "w25qxx.h"
#include <stddef.h>

#define W25Qxx_SPI                 _SPI1
#define W25Qxx_SPEED               1
#define W25QXX_SPI_TIMEOUT          100000U
#define W25QXX_STATUS_POLL_LIMIT   5000000UL
#define W25QXX_BULK_POLL_LIMIT     250000000UL
#define W25QXX_SECTOR_SIZE          4096UL
#define W25QXX_BLOCK_SIZE           65536UL

static bool w25qSpiError;

void W25Qxx_SPI_CS_Set(u8 level)
{
    if (level == 0U)
        w25qSpiError = false;
    SPI_CS_Set(W25Qxx_SPI, level);
}

uint8_t W25Qxx_SPI_Read_Write_Byte(uint8_t data)
{
    uint16_t value = SPI_Read_Write_Timeout(W25Qxx_SPI, data,
                                            W25QXX_SPI_TIMEOUT);
    if (value == 0xFFFFU)
    {
        w25qSpiError = true;
        return 0xFFU;
    }
    return (uint8_t)value;
}

bool W25Qxx_SPI_TransferOK(void)
{
    return !w25qSpiError;
}

static bool w25qAddressValid(uint32_t address, uint32_t length)
{
    return address < W25QXX_CAPACITY_BYTES
        && length <= W25QXX_CAPACITY_BYTES - address;
}

static bool w25qWriteEnable(void)
{
    uint8_t status;
    w25qSpiError = false;
    W25Qxx_SPI_CS_Set(0);
    W25Qxx_SPI_Read_Write_Byte(CMD_WRITE_ENABLE);
    W25Qxx_SPI_CS_Set(1);
    if (w25qSpiError)
        return false;

    W25Qxx_SPI_CS_Set(0);
    W25Qxx_SPI_Read_Write_Byte(CMD_READ_REGISTER1);
    status = W25Qxx_SPI_Read_Write_Byte(W25QXX_DUMMY_BYTE);
    W25Qxx_SPI_CS_Set(1);
    return !w25qSpiError && ((status & 0x02U) != 0U);
}

void W25Qxx_Init(void)
{
    w25qSpiError = false;
    SPI_Config(W25Qxx_SPI);
    SPI_Protocol_Init(W25Qxx_SPI, W25Qxx_SPEED);
    W25Qxx_SPI_CS_Set(1);
}

static bool w25qWaitForWriteEndLimit(uint32_t pollLimit)
{
    uint32_t polls;
    uint8_t status = 0xFFU;

    for (polls = 0; polls < pollLimit; ++polls)
    {
        w25qSpiError = false;
        W25Qxx_SPI_CS_Set(0);
        W25Qxx_SPI_Read_Write_Byte(CMD_READ_REGISTER1);
        status = W25Qxx_SPI_Read_Write_Byte(W25QXX_DUMMY_BYTE);
        W25Qxx_SPI_CS_Set(1);

        if (w25qSpiError)
            return false;
        if ((status & 0x01U) == 0U)
            return true;
    }
    return false;
}

bool W25Qxx_WaitForWriteEnd(void)
{
    return w25qWaitForWriteEndLimit(W25QXX_STATUS_POLL_LIMIT);
}

bool W25Qxx_WritePage(uint8_t *pBuffer, uint32_t address, uint16_t length)
{
    uint16_t i;
    if (length == 0U)
        return true;
    if (pBuffer == NULL || length > W25QXX_SPI_PAGESIZE
        || (address % W25QXX_SPI_PAGESIZE) + length > W25QXX_SPI_PAGESIZE
        || !w25qAddressValid(address, length) || !w25qWriteEnable())
        return false;

    w25qSpiError = false;
    W25Qxx_SPI_CS_Set(0);
    W25Qxx_SPI_Read_Write_Byte(CMD_PAGE_PROGRAM);
    W25Qxx_SPI_Read_Write_Byte((uint8_t)(address >> 16));
    W25Qxx_SPI_Read_Write_Byte((uint8_t)(address >> 8));
    W25Qxx_SPI_Read_Write_Byte((uint8_t)address);
    for (i = 0; i < length && !w25qSpiError; ++i)
        W25Qxx_SPI_Read_Write_Byte(pBuffer[i]);
    W25Qxx_SPI_CS_Set(1);

    {
        bool transferOk = !w25qSpiError;
        bool ready = W25Qxx_WaitForWriteEnd();
        return transferOk && ready;
    }
}

bool W25Qxx_WriteBuffer(uint8_t *pBuffer, uint32_t address, uint16_t length)
{
    uint16_t chunk;
    if (length == 0U)
        return true;
    if (pBuffer == NULL || !w25qAddressValid(address, length))
        return false;

    while (length > 0U)
    {
        uint16_t room = (uint16_t)(W25QXX_SPI_PAGESIZE
                                  - (address % W25QXX_SPI_PAGESIZE));
        chunk = length < room ? length : room;
        if (!W25Qxx_WritePage(pBuffer, address, chunk))
            return false;
        address += chunk;
        pBuffer += chunk;
        length = (uint16_t)(length - chunk);
    }
    return true;
}

bool W25Qxx_ReadBuffer(uint8_t *pBuffer, uint32_t address, uint16_t length)
{
    uint16_t i;
    if (length == 0U)
        return true;
    if (pBuffer == NULL || !w25qAddressValid(address, length))
        return false;

    w25qSpiError = false;
    W25Qxx_SPI_CS_Set(0);
    W25Qxx_SPI_Read_Write_Byte(CMD_READ_DATA);
    W25Qxx_SPI_Read_Write_Byte((uint8_t)(address >> 16));
    W25Qxx_SPI_Read_Write_Byte((uint8_t)(address >> 8));
    W25Qxx_SPI_Read_Write_Byte((uint8_t)address);
    for (i = 0; i < length && !w25qSpiError; ++i)
        pBuffer[i] = W25Qxx_SPI_Read_Write_Byte(W25QXX_DUMMY_BYTE);
    W25Qxx_SPI_CS_Set(1);
    return !w25qSpiError;
}

static bool w25qErase(uint8_t command, uint32_t address, uint32_t alignment)
{
    if ((address % alignment) != 0U
        || !w25qAddressValid(address, alignment)
        || !w25qWriteEnable())
        return false;

    w25qSpiError = false;
    W25Qxx_SPI_CS_Set(0);
    W25Qxx_SPI_Read_Write_Byte(command);
    W25Qxx_SPI_Read_Write_Byte((uint8_t)(address >> 16));
    W25Qxx_SPI_Read_Write_Byte((uint8_t)(address >> 8));
    W25Qxx_SPI_Read_Write_Byte((uint8_t)address);
    W25Qxx_SPI_CS_Set(1);
    {
        bool transferOk = !w25qSpiError;
        bool ready = W25Qxx_WaitForWriteEnd();
        return transferOk && ready;
    }
}

bool W25Qxx_EraseSector(uint32_t address)
{
    return w25qErase(CMD_SECTOR_ERASE, address, W25QXX_SECTOR_SIZE);
}

bool W25Qxx_EraseBlock(uint32_t address)
{
    return w25qErase(CMD_BLOCK_ERASE, address, W25QXX_BLOCK_SIZE);
}

bool W25Qxx_EraseBulk(void)
{
    if (!w25qWriteEnable())
        return false;
    w25qSpiError = false;
    W25Qxx_SPI_CS_Set(0);
    W25Qxx_SPI_Read_Write_Byte(CMD_FLASH__BE);
    W25Qxx_SPI_CS_Set(1);
    {
        bool transferOk = !w25qSpiError;
        bool ready = w25qWaitForWriteEndLimit(W25QXX_BULK_POLL_LIMIT);
        return transferOk && ready;
    }
}

uint32_t W25Qxx_ReadID(void)
{
    uint32_t id;
    w25qSpiError = false;
    W25Qxx_SPI_CS_Set(0);
    W25Qxx_SPI_Read_Write_Byte(CMD_READ_ID);
    id = (uint32_t)W25Qxx_SPI_Read_Write_Byte(W25QXX_DUMMY_BYTE);
    id = (id << 8) | W25Qxx_SPI_Read_Write_Byte(W25QXX_DUMMY_BYTE);
    id = (id << 8) | W25Qxx_SPI_Read_Write_Byte(W25QXX_DUMMY_BYTE);
    W25Qxx_SPI_CS_Set(1);
    return w25qSpiError ? 0xFFFFFFFFUL : id;
}
