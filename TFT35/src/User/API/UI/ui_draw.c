
#include "ui_draw.h"
#include "parseACK.h"
#include "includes.h"

#if HARDWARE_VERSION == V1_2
  #define IS_16BIT 1
#elif HARDWARE_VERSION == V1_1 || HARDWARE_VERSION == V1_0
  #define IS_16BIT 0
#endif

// SPI2 --> LCD_RAM DMA
// 16-bit, SPI1_RX transfers to LCD_RAM.
void LCD_DMA_Config(void)
{
  RCC->AHBENR |= 1 << 0;
  Delay_ms(5);

  DMA1_Channel2->CPAR = (u32)&SPI1->DR;
  DMA1_Channel2->CMAR = (u32)&LCD->LCD_RAM;
  DMA1_Channel2->CNDTR = 0;
  DMA1_Channel2->CCR = 0X00000000;

  DMA1_Channel2->CCR |= 0 << 4;
  DMA1_Channel2->CCR |= 0 << 5;
  DMA1_Channel2->CCR |= 0 << 6;
  DMA1_Channel2->CCR |= 0 << 7;
  DMA1_Channel2->CCR |= IS_16BIT << 8;
  DMA1_Channel2->CCR |= IS_16BIT << 10;
  DMA1_Channel2->CCR |= 1 << 12;
  DMA1_Channel2->CCR |= 0 << 14;
}

// Maximum DMA transfer size
#define LCD_DMA_MAX_TRANS 65535

void lcd_frame_segment_display(u16 size, u32 addr)
{
  DMA1_Channel2->CNDTR = size;

  W25Qxx_SPI_CS_Set(0);
  W25Qxx_SPI_Read_Write_Byte(CMD_FAST_READ_DATA);
  W25Qxx_SPI_Read_Write_Byte((u8)(addr >> 16));
  W25Qxx_SPI_Read_Write_Byte((u8)(addr >> 8));
  W25Qxx_SPI_Read_Write_Byte((u8)addr);
  W25Qxx_SPI_Read_Write_Byte(0XFF);
  if (!W25Qxx_SPI_TransferOK())
  {
    W25Qxx_SPI_CS_Set(1);
    DMA1_Channel2->CCR &= (u32)(~(1 << 0));
    return;
  }

  SPI1->CR1 &= ~(1 << 6);
  SPI1->CR2 |= 1 << 0;
  SPI1->CR1 |= IS_16BIT << 11;
  SPI1->CR1 |= 1 << 10;

  DMA1_Channel2->CCR |= 1 << 0;
  SPI1->CR1 |= 1 << 6;

  {
    u32 timeout = 5000000U;
    while((DMA1->ISR & (1 << 5)) == 0 && timeout > 0U)
      --timeout;
    if (timeout == 0U)
    {
      DMA1_Channel2->CCR &= (u32)(~(1 << 0));
      DMA1->IFCR |= (u32)(1 << 5);
      W25Qxx_SPI_CS_Set(1);
      RCC->APB2RSTR |= 1 << 12;
      RCC->APB2RSTR &= ~(1 << 12);
      SPI1->CR1 = 0x34C;
      SPI1->I2SCFGR &= ~(1 << 11);
      return;
    }
  }

  DMA1_Channel2->CCR &= (u32)(~(1 << 0));
  DMA1->IFCR |= (u32)(1 << 5);

  W25Qxx_SPI_CS_Set(1);

  RCC->APB2RSTR |= 1 << 12;
  RCC->APB2RSTR &= ~(1 << 12);

  SPI1->CR1 = 0x34C;
  SPI1->I2SCFGR &= ~(1 << 11);
}

void lcd_frame_display(u16 sx, u16 sy, u16 w, u16 h, u32 addr)
{
  u32 cur = 0;
  u32 segmentSize;
  u32 totalSize = w * h * (2 - IS_16BIT);

  LCD_SetWindow(sx, sy, sx + w - 1, sy + h - 1);
  LCD->LCD_REG = 0x2C;

  for(cur = 0; cur < totalSize; cur += LCD_DMA_MAX_TRANS)
  {
    segmentSize = (cur + LCD_DMA_MAX_TRANS <= totalSize)
                    ? LCD_DMA_MAX_TRANS
                    : totalSize - cur;

    lcd_frame_segment_display(
      segmentSize,
      addr + cur * (IS_16BIT + 1)
    );
  }
}

/* Paint the common scene chrome directly on the LCD. The large, uniform
 * background is intentionally not stored as a BMP in external SPI Flash. */
static void drawSceneBase(void)
{
  GUI_Clear(UI_BACKGROUND_COLOR);
  CUSTOM_DrawBitmap(3U, 0U, C_TOP_BAR_WIDTH, C_TOP_BAR_HEIGHT,
                    C_TOP_BAR_ADDR);
  CUSTOM_DrawBitmap(3U, 293U, C_BOTTOM_BAR_WIDTH, C_BOTTOM_BAR_HEIGHT,
                    C_BOTTOM_BAR_ADDR);
}

static void drawCoordinatePanel(void)
{
  CUSTOM_DrawBitmap(3U, 49U,
                    C_COORDINATES_BOX_WIDTH, C_COORDINATES_BOX_HEIGHT,
                    C_COORDINATES_BOX_ADDR);
}

static void drawFooter(void)
{
  CUSTOM_DrawBitmap(3U, 293U, C_BOTTOM_BAR_WIDTH, C_BOTTOM_BAR_HEIGHT,
                    C_BOTTOM_BAR_ADDR);
}

void LOGO_ReadDisplay(void)
{
  lcd_frame_display(0, 0, LCD_WIDTH, LCD_HEIGHT, LOGO_ADDR);
}

void MAINPAGE_ReadDisplay(void)
{
  drawSceneBase();
  drawCoordinatePanel();
  CUSTOM_DrawBitmap(202U, 49U,
                    C_MAIN_LOGO_BOX_WIDTH, C_MAIN_LOGO_BOX_HEIGHT,
                    C_MAIN_LOGO_BOX_ADDR);

  /* MAIN 1: HOME / JOG / ORIGIN / CABIN LIGHT, then FOCUS / TEST LASER / wide STOP. */
  CUSTOM_DrawBitmap(6U, 160U, M_BTN_HOME_WIDTH, M_BTN_HOME_HEIGHT,
                    M_BTN_HOME_ADDR);
  CUSTOM_DrawBitmap(124U, 160U, M_BTN_JOG_WIDTH, M_BTN_JOG_HEIGHT,
                    M_BTN_JOG_ADDR);
  CUSTOM_DrawBitmap(242U, 160U, M_BTN_ORIGIN_WIDTH, M_BTN_ORIGIN_HEIGHT,
                    M_BTN_ORIGIN_ADDR);
  CUSTOM_DrawBitmap(360U, 160U, MAIN2_BUTTON_WIDTH, MAIN2_BUTTON_HEIGHT,
                    MAIN2_BTN_CABIN_LIGHT_OFF_ADDR);
  CUSTOM_DrawBitmap(6U, 225U, M_BTN_FOCUS_WIDTH, M_BTN_FOCUS_HEIGHT,
                    M_BTN_FOCUS_ADDR);
  CUSTOM_DrawBitmap(124U, 225U, M_BTN_TEST_LASER_WIDTH,
                    M_BTN_TEST_LASER_HEIGHT, M_BTN_TEST_LASER_ADDR);
  CUSTOM_DrawBitmap(242U, 225U, M_BTN_STOP_WIDTH, M_BTN_STOP_HEIGHT,
                    M_BTN_STOP_ADDR);
}

void HOMEPAGE_ReadDisplay(void)
{
  drawSceneBase();
  drawCoordinatePanel();
  K40_DrawPositionLabel(false);

  CUSTOM_DrawBitmap(214U, 49U, S_HOME_X_WIDTH, S_HOME_X_HEIGHT,
                    S_HOME_X_ADDR);
  CUSTOM_DrawBitmap(347U, 49U, S_HOME_Y_WIDTH, S_HOME_Y_HEIGHT,
                    S_HOME_Y_ADDR);
  {
    bool showHomeXY = true;
    if(strcmp(parseAckControllerName(), "grblHAL") == 0)
    {
      int homingEnable = 0;
      int firstHomingPass = 0;
      showHomeXY = parseAckGetGrblHalHomingSetting(22U, &homingEnable)
                && homingEnable == 3
                && parseAckGetGrblHalHomingSetting(44U, &firstHomingPass)
                && firstHomingPass == 3;
    }
    if(showHomeXY)
      CUSTOM_DrawBitmap(214U, 136U, S_HOME_XY_WIDTH, S_HOME_XY_HEIGHT,
                        S_HOME_XY_ADDR);
  }
  CUSTOM_DrawBitmap(347U, 136U, S_HOME_Z_WIDTH, S_HOME_Z_HEIGHT,
                    S_HOME_Z_ADDR);
  CUSTOM_DrawBitmap(41U, 199U, S_HOME_TITLE_WIDTH, S_HOME_TITLE_HEIGHT,
                    S_HOME_TITLE_ADDR);
}

void ORIGINPAGE_ReadDisplay(void)
{
  drawSceneBase();
  drawCoordinatePanel();
  K40_DrawPositionLabel(false);
  /* Reuse the exact shared MPos panel artwork for WPos; only the label changes. */
  CUSTOM_DrawBitmap(3U, 158U,
                    C_COORDINATES_BOX_WIDTH, C_COORDINATES_BOX_HEIGHT,
                    C_COORDINATES_BOX_ADDR);
  CUSTOM_DrawBitmap(50U, 159U, 50U, 21U, K40_LABEL_WPOS_ADDR);

  CUSTOM_DrawBitmap(214U, 49U,
                    S_ORIGIN_ZERO_X_WIDTH, S_ORIGIN_ZERO_X_HEIGHT,
                    S_ORIGIN_ZERO_X_ADDR);
  CUSTOM_DrawBitmap(347U, 49U,
                    S_ORIGIN_ZERO_Y_WIDTH, S_ORIGIN_ZERO_Y_HEIGHT,
                    S_ORIGIN_ZERO_Y_ADDR);
  CUSTOM_DrawBitmap(214U, 136U,
                    S_ORIGIN_ZERO_XY_WIDTH, S_ORIGIN_ZERO_XY_HEIGHT,
                    S_ORIGIN_ZERO_XY_ADDR);
  CUSTOM_DrawBitmap(347U, 136U,
                    S_ORIGIN_ZERO_Z_WIDTH, S_ORIGIN_ZERO_Z_HEIGHT,
                    S_ORIGIN_ZERO_Z_ADDR);
  CUSTOM_DrawBitmap(213U, 234U,
                    S_ORIGIN_TITLE_WIDTH, S_ORIGIN_TITLE_HEIGHT,
                    S_ORIGIN_TITLE_ADDR);
}

void AIRPAGE_ReadDisplay(void)
{
  drawSceneBase();
  CUSTOM_DrawBitmap(54U, 234U, S_AIR_TITLE_WIDTH, S_AIR_TITLE_HEIGHT,
                    S_AIR_TITLE_ADDR);
}

void AIRPAGE_RestoreRect(u16 sx, u16 sy, u16 width, u16 height)
{
  (void)sx; (void)sy; (void)width; (void)height;
  drawFooter();
}

void TESTLASERPAGE_ReadDisplay(void)
{
  drawSceneBase();
  CUSTOM_DrawBitmap(82U, 65U,
                    S_TESTLASER_POTENZA_WIDTH, S_TESTLASER_POTENZA_HEIGHT,
                    S_TESTLASER_POTENZA_ADDR);
  CUSTOM_DrawBitmap(323U, 65U,
                    S_TESTLASER_DURATA_WIDTH, S_TESTLASER_DURATA_HEIGHT,
                    S_TESTLASER_DURATA_ADDR);
  CUSTOM_DrawBitmap(14U, 255U,
                    S_TESTLASER_TITLE_WIDTH, S_TESTLASER_TITLE_HEIGHT,
                    S_TESTLASER_TITLE_ADDR);
}

void TESTLASERPAGE_RestoreRect(u16 sx, u16 sy, u16 width, u16 height)
{
  (void)sx; (void)sy; (void)width; (void)height;
  drawFooter();
}

/* K40 JOG static labels/panels are separate compact scene assets. */
void JOGPAGE_ReadDisplay(void)
{
  drawSceneBase();
  drawCoordinatePanel();
  /* Restored original right-side STEP/Continuous panel; dynamic controls are
   * redrawn by Move.c immediately afterwards. */
  CUSTOM_DrawBitmap(354U, 46U, S_JOG_STEP_PANEL_WIDTH,
                    S_JOG_STEP_PANEL_HEIGHT, S_JOG_STEP_PANEL_ADDR);
  CUSTOM_DrawBitmap(19U, 211U, S_JOG_TITLE_WIDTH, S_JOG_TITLE_HEIGHT,
                    S_JOG_TITLE_ADDR);
}

void JOGPAGE_DrawArrowLabel(uint8_t arrow)
{
  /* Keep the label above the arrow canvas so cropped arrow assets never
   * contain or obscure adjacent axis text during touch feedback redraws. */
  switch(arrow)
  {
    case 0U:
      CUSTOM_DrawBitmap(122U, 181U, S_JOG_X_MINUS_WIDTH,
                        S_JOG_X_MINUS_HEIGHT, S_JOG_X_MINUS_ADDR);
      break;
    case 1U:
      CUSTOM_DrawBitmap(319U, 181U, S_JOG_X_PLUS_WIDTH,
                        S_JOG_X_PLUS_HEIGHT, S_JOG_X_PLUS_ADDR);
      break;
    case 2U:
      CUSTOM_DrawBitmap(252U, 261U, S_JOG_Y_MINUS_WIDTH,
                        S_JOG_Y_MINUS_HEIGHT, S_JOG_Y_MINUS_ADDR);
      break;
    case 3U:
      CUSTOM_DrawBitmap(218U, 84U, S_JOG_Y_PLUS_WIDTH,
                        S_JOG_Y_PLUS_HEIGHT, S_JOG_Y_PLUS_ADDR);
      break;
    case 4U:
      CUSTOM_DrawBitmap(330U, 220U, S_JOG_Z_MINUS_WIDTH,
                        S_JOG_Z_MINUS_HEIGHT, S_JOG_Z_MINUS_ADDR);
      break;
    case 5U:
      CUSTOM_DrawBitmap(306U, 68U, S_JOG_Z_PLUS_WIDTH,
                        S_JOG_Z_PLUS_HEIGHT, S_JOG_Z_PLUS_ADDR);
      break;
    default:
      break;
  }
}


void HOMEPAGE_RestoreRect(u16 sx, u16 sy, u16 width, u16 height)
{
  if(sy >= 290U)
    drawFooter();
  else
    GUI_FillRectColor(sx, sy, (u16)(sx + width), (u16)(sy + height), BLACK);
}

void ORIGINPAGE_RestoreRect(u16 sx, u16 sy, u16 width, u16 height)
{
  if(sy >= 290U)
    drawFooter();
  else
    GUI_FillRectColor(sx, sy, (u16)(sx + width), (u16)(sy + height), BLACK);
}

void MAINPAGE_RestoreRect(u16 sx, u16 sy, u16 width, u16 height)
{
  if(sy >= 290U)
    drawFooter();
  else
    GUI_FillRectColor(sx, sy, (u16)(sx + width), (u16)(sy + height), BLACK);
}

void JOGPAGE_RestoreRect(u16 sx, u16 sy, u16 width, u16 height)
{
  if(sy >= 290U)
    drawFooter();
  else
    GUI_FillRectColor(sx, sy, (u16)(sx + width), (u16)(sy + height), BLACK);
}

void FOCUSPAGE_ReadDisplay(void)
{
  drawSceneBase();
  CUSTOM_DrawBitmap(13U, 133U,
                    S_FOCUS_ZERO_PANEL_WIDTH, S_FOCUS_ZERO_PANEL_HEIGHT,
                    S_FOCUS_ZERO_PANEL_ADDR);
  CUSTOM_DrawBitmap(176U, 133U,
                    S_FOCUS_MATERIAL_PANEL_WIDTH,
                    S_FOCUS_MATERIAL_PANEL_HEIGHT,
                    S_FOCUS_MATERIAL_PANEL_ADDR);
  CUSTOM_DrawBitmap(327U, 133U,
                    S_FOCUS_ZPOS_PANEL_WIDTH, S_FOCUS_ZPOS_PANEL_HEIGHT,
                    S_FOCUS_ZPOS_PANEL_ADDR);
  CUSTOM_DrawBitmap(8U, 249U,
                    S_FOCUS_TITLE_WIDTH, S_FOCUS_TITLE_HEIGHT,
                    S_FOCUS_TITLE_ADDR);
}

void LENSETUPPAGE_ReadDisplay(void)
{
  drawSceneBase();
  CUSTOM_DrawBitmap(13U, 133U,
                    S_LENSETUP_STEP_PANEL_WIDTH,
                    S_LENSETUP_STEP_PANEL_HEIGHT,
                    S_LENSETUP_STEP_PANEL_ADDR);
  CUSTOM_DrawBitmap(327U, 133U,
                    S_LENSETUP_ZPOS_PANEL_WIDTH,
                    S_LENSETUP_ZPOS_PANEL_HEIGHT,
                    S_LENSETUP_ZPOS_PANEL_ADDR);
  CUSTOM_DrawBitmap(8U, 249U,
                    S_LENSETUP_TITLE_WIDTH, S_LENSETUP_TITLE_HEIGHT,
                    S_LENSETUP_TITLE_ADDR);
}

void THICKNESSPAGE_ReadDisplay(void)
{
  drawSceneBase();
  CUSTOM_DrawBitmap(140U, 68U,
                    S_THICKNESS_MATERIAL_PANEL_WIDTH,
                    S_THICKNESS_MATERIAL_PANEL_HEIGHT,
                    S_THICKNESS_MATERIAL_PANEL_ADDR);
  CUSTOM_DrawBitmap(7U, 250U,
                    S_THICKNESS_TITLE_WIDTH, S_THICKNESS_TITLE_HEIGHT,
                    S_THICKNESS_TITLE_ADDR);
}

/* Connection images: connected=0, disconnected=1. */
void MAINPAGE_DrawConnectionStatus(uint8_t state)
{
  if(state > 1)
    state = 1;

  lcd_frame_display(206, 8, 162, 34, MAINPAGE_CONN_ADDR(state));
}

/* Controller images:
 * idle=0, run=1, jog=2, hold=3, alarm=4, door=5,
 * homing=6, check=7, sleep=8.
 */
void MAINPAGE_DrawBottomStatus(uint8_t state)
{
  if(state > 8)
    return;

  lcd_frame_display(32, 297, 358, 18, MAINPAGE_BAR_ADDR(state));
}

void CUSTOM_DrawBitmap(u16 sx, u16 sy, u16 width, u16 height, u32 address)
{
  if(width == 0 || height == 0 ||
     sx >= LCD_WIDTH || sy >= LCD_HEIGHT ||
     width > LCD_WIDTH - sx ||
     height > LCD_HEIGHT - sy)
    return;

  lcd_frame_display(sx, sy, width, height, address);
}

/* Restore only a changed field from the original RGB565 artwork. This avoids
 * painting a flat approximation over textured/outlined BMP backgrounds. */
void CUSTOM_RestoreBitmapRect(u16 sx, u16 sy, u16 width, u16 height,
                              u32 address, u16 sourceWidth,
                              u16 sourceX, u16 sourceY)
{
  u16 row;
  if(width == 0U || height == 0U || sourceWidth == 0U ||
     sx >= LCD_WIDTH || sy >= LCD_HEIGHT ||
     width > LCD_WIDTH - sx || height > LCD_HEIGHT - sy ||
     sourceX > sourceWidth || width > sourceWidth - sourceX)
    return;

  for(row = 0U; row < height; ++row)
  {
    u32 sourceOffset;
    if((u32)(sourceY + row) > (0xFFFFFFFFUL / sourceWidth))
      return;
    sourceOffset = ((u32)(sourceY + row) * sourceWidth + sourceX) * 2UL;
    LCD_SetWindow(sx, (u16)(sy + row),
                  (u16)(sx + width - 1U), (u16)(sy + row));
    LCD->LCD_REG = 0x2C;
    lcd_frame_segment_display(width, address + sourceOffset);
  }
}

