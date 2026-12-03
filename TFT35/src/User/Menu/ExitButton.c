#include "ExitButton.h"
#include "includes.h"
#include <stdbool.h>
#include <stdint.h>

static uint8_t exitKey = 0xFFU;
static uint16_t exitX = 0U;
static uint16_t exitY = 0U;
static uint16_t exitWidth = 115U;
static uint16_t exitHeight = 59U;
static uint32_t exitNormalAsset = JOG_ADDR_BUTTON_EXIT_BLUE;
static uint32_t exitPressedAsset = JOG_ADDR_BUTTON_EXIT_YELLOW;
static uint16_t exitNormalX = 0U;
static uint16_t exitNormalY = 0U;
static uint16_t exitNormalWidth = 115U;
static uint16_t exitNormalHeight = 59U;
static bool exitPressed = false;
static bool exitPending = false;
static uint32_t exitReleaseAt = 0U;

static void exitButtonConfigure(uint8_t key, uint16_t x, uint16_t y,
                                uint16_t width, uint16_t height,
                                uint32_t normalAsset,
                                uint16_t normalX, uint16_t normalY,
                                uint16_t normalWidth, uint16_t normalHeight,
                                uint32_t pressedAsset)
{
    exitKey = key;
    exitX = x;
    exitY = y;
    exitWidth = width;
    exitHeight = height;
    exitNormalAsset = normalAsset;
    exitNormalX = normalX;
    exitNormalY = normalY;
    exitNormalWidth = normalWidth;
    exitNormalHeight = normalHeight;
    exitPressedAsset = pressedAsset;
    exitPressed = false;
    exitPending = false;
    exitReleaseAt = 0U;

    /* A zero normal asset means the default state is already present in the
     * scene's background bitmap, so do not repaint it. */
    if(exitNormalAsset != 0U)
        CUSTOM_DrawBitmap(exitNormalX, exitNormalY,
                          exitNormalWidth, exitNormalHeight,
                          exitNormalAsset);
}

void K40_ExitButton_Init(uint8_t key, uint16_t x, uint16_t y)
{
    exitButtonConfigure(key, x, y, 115U, 59U,
                        JOG_ADDR_BUTTON_EXIT_BLUE, x, y, 115U, 59U,
                        JOG_ADDR_BUTTON_EXIT_YELLOW);
}

void K40_ExitButton_InitCustom(uint8_t key, uint16_t x, uint16_t y,
                               uint16_t width, uint16_t height,
                               uint32_t pressedAssetAddr)
{
    exitButtonConfigure(key, x, y, width, height, 0U, x, y,
                        width, height, pressedAssetAddr);
}

void K40_ExitButton_InitCustomStates(uint8_t key,
                                     uint16_t pressedX, uint16_t pressedY,
                                     uint16_t pressedWidth, uint16_t pressedHeight,
                                     uint32_t normalAssetAddr,
                                     uint16_t normalX, uint16_t normalY,
                                     uint16_t normalWidth, uint16_t normalHeight,
                                     uint32_t pressedAssetAddr)
{
    exitButtonConfigure(key, pressedX, pressedY,
                        pressedWidth, pressedHeight,
                        normalAssetAddr, normalX, normalY,
                        normalWidth, normalHeight, pressedAssetAddr);
}

void K40_ExitButton_TouchCallback(uint8_t position, uint8_t pressed)
{
    if(position != exitKey || exitPending)
        return;

    if(pressed)
    {
        exitPressed = true;
        if(exitPressedAsset != 0U)
            CUSTOM_DrawBitmap(exitX, exitY, exitWidth, exitHeight,
                              exitPressedAsset);
    }
    else if(exitPressed)
    {
        exitPressed = false;
        exitPending = true;
        exitReleaseAt = OS_GetTime();
        /* Keep the pressed artwork visible during the release delay. */
        if(exitPressedAsset != 0U)
            CUSTOM_DrawBitmap(exitX, exitY, exitWidth, exitHeight,
                              exitPressedAsset);
    }
}

bool K40_ExitButton_ShouldExit(void)
{
    if(!exitPending)
        return false;

    if((uint32_t)(OS_GetTime() - exitReleaseAt) < K40_EXIT_HOLD_TICKS)
        return false;

    exitPending = false;
    return true;
}
