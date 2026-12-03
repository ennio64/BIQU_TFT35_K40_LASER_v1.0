
#include "touch_process.h"
#include "includes.h"

#define XL1 LCD_X[0]
#define XL2 LCD_X[1]
#define XL3 LCD_X[2]

#define YL1 LCD_Y[0]
#define YL2 LCD_Y[1]
#define YL3 LCD_Y[2]

#define X1  TP_X[0]
#define X2  TP_X[1]
#define X3  TP_X[2]

#define Y1  TP_Y[0]
#define Y2  TP_Y[1]
#define Y3  TP_Y[2]

#define A TSC_Para[0]
#define B TSC_Para[1]
#define C TSC_Para[2]
#define D TSC_Para[3]
#define E TSC_Para[4]
#define F TSC_Para[5]
#define K TSC_Para[6]

int32_t TSC_Para[7];

static volatile bool touchScreenIsPress = false;

static uint64_t touchGcd64(uint64_t a, uint64_t b)
{
    while(b != 0U)
    {
        uint64_t remainder = a % b;
        a = b;
        b = remainder;
    }
    return a;
}

/* Apply the signed affine calibration using 64-bit intermediates. */
static bool touchTransform(u16 tp_x, u16 tp_y, int32_t *lcd_x, int32_t *lcd_y)
{
    int64_t xNumerator;
    int64_t yNumerator;
    int64_t xResult;
    int64_t yResult;

    if(K == 0 || lcd_x == NULL || lcd_y == NULL)
        return false;

    xNumerator = (int64_t)A * tp_x
               + (int64_t)B * tp_y
               + (int64_t)C;
    yNumerator = (int64_t)D * tp_x
               + (int64_t)E * tp_y
               + (int64_t)F;

    xResult = xNumerator / K;
    yResult = yNumerator / K;

    if(xResult < INT32_MIN || xResult > INT32_MAX
       || yResult < INT32_MIN || yResult > INT32_MAX)
        return false;

    *lcd_x = (int32_t)xResult;
    *lcd_y = (int32_t)yResult;
    return true;
}

void TS_Get_Coordinates(u16 *x, u16 *y)
{
    u16 tp_x;
    u16 tp_y;
    int32_t lcd_x;
    int32_t lcd_y;

    if(x == NULL || y == NULL)
        return;

    tp_x = XPT2046_Repeated_Compare_AD(CMD_RDX);
    tp_y = XPT2046_Repeated_Compare_AD(CMD_RDY);

    if(!touchTransform(tp_x, tp_y, &lcd_x, &lcd_y)
       || lcd_x < 0 || lcd_x >= LCD_WIDTH
       || lcd_y < 0 || lcd_y >= LCD_HEIGHT)
    {
        /* Invalid calibration or out-of-screen touch: never hit a key. */
        *x = 0xFFFFU;
        *y = 0xFFFFU;
        return;
    }

    *x = (u16)lcd_x;
    *y = (u16)lcd_y;
}

#define TS_ERR_RANGE 10

u8 calibrationEnsure(u16 x, u16 y)
{
    u32 i;
    u16 tp_x, tp_y, x_offset;
    int32_t lcd_x, lcd_y;

    GUI_SetColor(BLACK);
    GUI_FillCircle(x, y, 5);

    for(i = 0; i < 10; i++)
    {
        GUI_DrawPoint(x + i, y);
        GUI_DrawPoint(x - i, y);
        GUI_DrawPoint(x, y + i);
        GUI_DrawPoint(x, y - i);
    }

    while(!isPress());

    tp_x = XPT2046_Repeated_Compare_AD(CMD_RDX);
    tp_y = XPT2046_Repeated_Compare_AD(CMD_RDY);

    if(!touchTransform(tp_x, tp_y, &lcd_x, &lcd_y))
        return 0;

    if(lcd_x < (int32_t)x + TS_ERR_RANGE &&
       lcd_x > (int32_t)x - TS_ERR_RANGE &&
       lcd_y > (int32_t)y - TS_ERR_RANGE &&
       lcd_y < (int32_t)y + TS_ERR_RANGE)
    {
        x_offset = (LCD_WIDTH -
            (uiStringLength(uiText(UI_TEXT_ADJUST_OK)) * BYTE_WIDTH)) >> 1;

        GUI_DispString(
            x_offset,
            LCD_HEIGHT - 40,
            uiText(UI_TEXT_ADJUST_OK),
            1
        );

        Delay_ms(1000);
    }
    else
    {
        while(isPress());

        GUI_SetColor(RED);

        x_offset = (LCD_WIDTH -
            (uiStringLength(uiText(UI_TEXT_ADJUST_FAILED)) * BYTE_WIDTH)) >> 1;

        GUI_DispString(
            x_offset,
            LCD_HEIGHT - 40,
            uiText(UI_TEXT_ADJUST_FAILED),
            1
        );

        GUI_DispDec(0, 0, lcd_x, 3, 0, 0);
        GUI_DispDec(0, 20, lcd_y, 3, 0, 0);

        Delay_ms(1000);

        return 0;
    }

    return 1;
}

void TSC_Calibration(void)
{
    u16 x_offset;

    u32 LCD_X[3] = {80, 400, 400};
    u32 LCD_Y[3] = {80, 80, 240};

    u16 TP_X[3], TP_Y[3];

    u32 tp_num = 0;
    int i;

    do
    {
        GUI_Clear(WHITE);
        GUI_SetColor(BLACK);
        GUI_SetBkColor(WHITE);

        x_offset = (LCD_WIDTH -
            (uiStringLength(uiText(UI_TEXT_ADJUST_TITLE)) * BYTE_WIDTH)) >> 1;

        GUI_DispString(
            x_offset,
            5,
            uiText(UI_TEXT_ADJUST_TITLE),
            0
        );

        x_offset = (LCD_WIDTH -
            (uiStringLength(uiText(UI_TEXT_ADJUST_INFO)) * BYTE_WIDTH)) >> 1;

        GUI_DispString(
            x_offset,
            25,
            uiText(UI_TEXT_ADJUST_INFO),
            0
        );

        GUI_SetColor(RED);

        for(tp_num = 0; tp_num < 3; tp_num++)
        {
            GUI_FillCircle(LCD_X[tp_num], LCD_Y[tp_num], 3);

            for(i = 0; i < 10; i++)
            {
                GUI_DrawPoint(LCD_X[tp_num] + i, LCD_Y[tp_num]);
                GUI_DrawPoint(LCD_X[tp_num] - i, LCD_Y[tp_num]);
                GUI_DrawPoint(LCD_X[tp_num], LCD_Y[tp_num] + i);
                GUI_DrawPoint(LCD_X[tp_num], LCD_Y[tp_num] - i);
            }

            while(isPress() == false);

            TP_X[tp_num] = XPT2046_Repeated_Compare_AD(CMD_RDX);
            TP_Y[tp_num] = XPT2046_Repeated_Compare_AD(CMD_RDY);

            while(isPress() != false);
        }

        {
            int64_t kValue;
            int64_t aValue;
            int64_t bValue;
            int64_t cValue;
            int64_t dValue;
            int64_t eValue;
            int64_t fValue;
            int64_t coefficientValues[7];
            uint64_t commonDivisor = 0U;
            bool coefficientsValid;

            kValue = ((int64_t)X1 - X3) * ((int64_t)Y2 - Y3)
                   - ((int64_t)X2 - X3) * ((int64_t)Y1 - Y3);
            aValue = ((int64_t)XL1 - XL3) * ((int64_t)Y2 - Y3)
                   - ((int64_t)XL2 - XL3) * ((int64_t)Y1 - Y3);
            bValue = ((int64_t)X1 - X3) * ((int64_t)XL2 - XL3)
                   - ((int64_t)XL1 - XL3) * ((int64_t)X2 - X3);
            cValue = (int64_t)Y1 * ((int64_t)X3 * XL2 - (int64_t)X2 * XL3)
                   + (int64_t)Y2 * ((int64_t)X1 * XL3 - (int64_t)X3 * XL1)
                   + (int64_t)Y3 * ((int64_t)X2 * XL1 - (int64_t)X1 * XL2);
            dValue = ((int64_t)YL1 - YL3) * ((int64_t)Y2 - Y3)
                   - ((int64_t)YL2 - YL3) * ((int64_t)Y1 - Y3);
            eValue = ((int64_t)X1 - X3) * ((int64_t)YL2 - YL3)
                   - ((int64_t)YL1 - YL3) * ((int64_t)X2 - X3);
            fValue = (int64_t)Y1 * ((int64_t)X3 * YL2 - (int64_t)X2 * YL3)
                   + (int64_t)Y2 * ((int64_t)X1 * YL3 - (int64_t)X3 * YL1)
                   + (int64_t)Y3 * ((int64_t)X2 * YL1 - (int64_t)X1 * YL2);

            coefficientValues[0] = aValue;
            coefficientValues[1] = bValue;
            coefficientValues[2] = cValue;
            coefficientValues[3] = dValue;
            coefficientValues[4] = eValue;
            coefficientValues[5] = fValue;
            coefficientValues[6] = kValue;

            /*
             * Normalize the affine equation before storing it. The seven
             * coefficients share a common scale, and dividing by their GCD
             * preserves the transform while allowing reversed axes whose
             * unscaled translation term may exceed signed 32-bit range.
             */
            for(u8 coefficient = 0; coefficient < 7U; coefficient++)
            {
                int64_t value = coefficientValues[coefficient];
                uint64_t magnitude = (value < 0)
                    ? (uint64_t)(-value) : (uint64_t)value;

                if(magnitude != 0U)
                    commonDivisor = (commonDivisor == 0U)
                        ? magnitude
                        : touchGcd64(commonDivisor, magnitude);
            }

            if(commonDivisor > 1U)
            {
                for(u8 coefficient = 0; coefficient < 7U; coefficient++)
                    coefficientValues[coefficient] /= (int64_t)commonDivisor;
            }

            kValue = coefficientValues[6];
            aValue = coefficientValues[0];
            bValue = coefficientValues[1];
            cValue = coefficientValues[2];
            dValue = coefficientValues[3];
            eValue = coefficientValues[4];
            fValue = coefficientValues[5];

            coefficientsValid =
                kValue != 0
                && kValue >= INT32_MIN && kValue <= INT32_MAX
                && aValue >= INT32_MIN && aValue <= INT32_MAX
                && bValue >= INT32_MIN && bValue <= INT32_MAX
                && cValue >= INT32_MIN && cValue <= INT32_MAX
                && dValue >= INT32_MIN && dValue <= INT32_MAX
                && eValue >= INT32_MIN && eValue <= INT32_MAX
                && fValue >= INT32_MIN && fValue <= INT32_MAX;

            if(coefficientsValid)
            {
                K = (int32_t)kValue;
                A = (int32_t)aValue;
                B = (int32_t)bValue;
                C = (int32_t)cValue;
                D = (int32_t)dValue;
                E = (int32_t)eValue;
                F = (int32_t)fValue;
            }
            else
            {
                K = 0;
            }

            if(!coefficientsValid)
                continue;
        }

    } while(calibrationEnsure(240, 160) == 0);

    GUI_SetColor(FK_COLOR);
    GUI_SetBkColor(BK_COLOR);
}

u16 Key_value(u8 total_rect, const GUI_RECT *menuRect)
{
    u8 i = 0;
    u16 x, y;

    TS_Get_Coordinates(&x, &y);

    for(i = 0; i < total_rect; i++)
    {
        if((x >= menuRect[i].x0) &&
           (x <= menuRect[i].x1) &&
           (y >= menuRect[i].y0) &&
           (y <= menuRect[i].y1))
        {
            return i;
        }
    }

    return IDLE_TOUCH;
}

void loopTouchScreen(void)
{
    static u8 touch;

    if(!XPT2046_Read_Pen())
    {
        if(touch >= 2)
        {
            touchScreenIsPress = true;
        }
        else
        {
            touch++;
        }
    }
    else
    {
        touchScreenIsPress = false;
        touch = 0;
    }
}

u8 isPress(void)
{
    return touchScreenIsPress;
}

void (*TSC_ReDrawTouchItem)(u8 positon, u8 is_press);

/* ---------------------------------------------------------
 * Original touch function
 * --------------------------------------------------------- */

u16 KEY_GetValue(u8 total_rect, const GUI_RECT *menuRect)
{
    static u16 key_num = IDLE_TOUCH;
    static bool firstPress = true;

    u16 key_return = IDLE_TOUCH;

    if(touchScreenIsPress)
    {
        if(firstPress)
        {
            key_num = Key_value(total_rect, menuRect);
            firstPress = false;

            TSC_ReDrawTouchItem(key_num, 1);
        }
    }
    else
    {
        if(firstPress == false)
        {
            TSC_ReDrawTouchItem(key_num, 0);

            key_return = key_num;
            key_num = IDLE_TOUCH;
            firstPress = true;
        }
    }

    return key_return;
}

/* ---------------------------------------------------------
 * Continuous touch state
 *
 * Returns the key while pressed.
 * Returns the last key once on release.
 * --------------------------------------------------------- */

u16 KEY_GetTouchState(
    u8 total_rect,
    const GUI_RECT *menuRect,
    bool *pressed
)
{
    static u16 key_num = IDLE_TOUCH;
    static bool firstPress = true;

    u16 key_return = IDLE_TOUCH;

    if(pressed == NULL)
        return IDLE_TOUCH;

    *pressed = false;

    if(touchScreenIsPress)
    {
        if(firstPress)
        {
            key_num = Key_value(total_rect, menuRect);
            firstPress = false;

            TSC_ReDrawTouchItem(key_num, 1);
        }

        if(key_num != IDLE_TOUCH)
        {
            *pressed = true;
            key_return = key_num;
        }
    }
    else
    {
        if(firstPress == false)
        {
            TSC_ReDrawTouchItem(key_num, 0);

            key_return = key_num;

            key_num = IDLE_TOUCH;
            firstPress = true;
        }
    }

    return key_return;
}

u16 KNOB_GetRV(GUI_RECT *knob)
{
    u16 key_return = IDLE_TOUCH;
    u16 x = 0, y = 0;

    static u16 oldx = 0, oldy = 0;
    static u32 mytime;

    if(touchScreenIsPress &&
       (u32)(OS_GetTime() - mytime) >= 1U)
    {
        mytime = OS_GetTime();

        TS_Get_Coordinates(&x, &y);

        if(x > knob->x0 && x < knob->x1 &&
           y > knob->y0 && y < knob->y1)
        {
            if(x > oldx + 5)
            {
                if(oldy > (knob->y0 + knob->y1) / 2)
                    key_return = KNOB_DEC;
                else
                    key_return = KNOB_INC;
            }
            else if(x < oldx - 5)
            {
                if(oldy > (knob->y0 + knob->y1) / 2)
                    key_return = KNOB_INC;
                else
                    key_return = KNOB_DEC;
            }

            if(y > oldy + 5)
            {
                if(x > (knob->x0 + knob->x1) / 2)
                    key_return = KNOB_INC;
                else
                    key_return = KNOB_DEC;
            }
            else if(y < oldy - 5)
            {
                if(x > (knob->x0 + knob->x1) / 2)
                    key_return = KNOB_DEC;
                else
                    key_return = KNOB_INC;
            }
        }
    }

    if(key_return != IDLE_TOUCH)
    {
        oldx = x;
        oldy = y;
    }

    return key_return;
}
