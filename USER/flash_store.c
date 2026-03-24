#include "flash_store.h"

#define STM32_FLASH_BASE_ADDR 0x08000000UL
#define STM32_FLASH_SIZE_BYTES (512UL * 1024UL)
#define FLASH_PAGE_SIZE        2048UL
#define FLASH_LOG_PAGES        4UL
#define FLASH_LOG_START_ADDR   (STM32_FLASH_BASE_ADDR + STM32_FLASH_SIZE_BYTES - FLASH_PAGE_SIZE * FLASH_LOG_PAGES)
#define FLASH_LOG_END_ADDR     (STM32_FLASH_BASE_ADDR + STM32_FLASH_SIZE_BYTES)

static u16 g_log_count = 0;

static u32 FlashStore_RecordAddress(u16 index)
{
    return FLASH_LOG_START_ADDR + ((u32)index * sizeof(FlashLogRecord));
}

static u16 FlashStore_MaxCount(void)
{
    return (u16)((FLASH_LOG_END_ADDR - FLASH_LOG_START_ADDR) / sizeof(FlashLogRecord));
}

static void FlashStore_WriteStruct(u32 addr, const FlashLogRecord *rec)
{
    const u16 *p = (const u16 *)rec;
    u16 i;
    for(i = 0; i < (sizeof(FlashLogRecord) / 2); i++)
    {
        FLASH_ProgramHalfWord(addr + i * 2, p[i]);
    }
}

static void FlashStore_Recount(void)
{
    u16 i;
    FlashLogRecord *rec;
    g_log_count = 0;
    for(i = 0; i < FlashStore_MaxCount(); i++)
    {
        rec = (FlashLogRecord *)FlashStore_RecordAddress(i);
        if(rec->magic == FLASH_LOG_MAGIC) g_log_count++;
        else break;
    }
}

void FlashStore_Init(void)
{
    FlashStore_Recount();
}

u16 FlashStore_GetCount(void)
{
    return g_log_count;
}

u8 FlashStore_Read(u16 index, FlashLogRecord *rec)
{
    u16 i;
    const u16 *src;
    u16 *dst;

    if(rec == 0) return 1;
    if(index >= g_log_count) return 2;

    src = (const u16 *)FlashStore_RecordAddress(index);
    dst = (u16 *)rec;
    for(i = 0; i < (sizeof(FlashLogRecord) / 2); i++)
    {
        dst[i] = src[i];
    }
    return 0;
}

void FlashStore_EraseAll(void)
{
    u32 addr;

    FLASH_Unlock();
    for(addr = FLASH_LOG_START_ADDR; addr < FLASH_LOG_END_ADDR; addr += FLASH_PAGE_SIZE)
    {
        FLASH_ErasePage(addr);
    }
    FLASH_Lock();
    g_log_count = 0;
}

u8 FlashStore_Append(const FlashLogRecord *rec)
{
    u32 addr;
    FlashLogRecord tmp;

    if(rec == 0) return 1;

    if(g_log_count >= FlashStore_MaxCount())
    {
        FlashStore_EraseAll();
    }

    tmp = *rec;
    tmp.magic = FLASH_LOG_MAGIC;

    addr = FlashStore_RecordAddress(g_log_count);
    FLASH_Unlock();
    FlashStore_WriteStruct(addr, &tmp);
    FLASH_Lock();
    g_log_count++;
    return 0;
}
