#include "flashStore.h"
#include "MaterialParameters.h"
#include <string.h>

#define PARA_SIGN 0x20190320
#define SIGN_ADDRESS (0x08040000 - 0x800)  //�������һҳ(2KB),���������û�����

extern int32_t TSC_Para[7];        //������У׼ϵ��
#define TSC_ADDRESS (0x08040000 - 0x800 + 4)

extern SETTINGS infoSettings;  //�û�����
#define SETTING_ADDRESS (0x08040000 - 0x800 + 32)
#define MT_DEFAULTS_MAGIC_ADDRESS (SETTING_ADDRESS + 8U)
#define MT_DEFAULTS_DATA_ADDRESS  (SETTING_ADDRESS + 12U)
#define MT_DEFAULTS_MAGIC         0x4D544431UL /* MTD1 */

static bool materialDefaultsAreValid(const MATERIAL_TEST_DEFAULTS *d)
{
  return d->cutSpeedMin >= 1U && d->cutSpeedMin < d->cutSpeedMax
      && d->cutSpeedMax <= 10000U
      && d->cutPowerMin <= d->cutPowerMax && d->cutPowerMax <= 100U
      && d->engraveSpeedMin >= 1U && d->engraveSpeedMin < d->engraveSpeedMax
      && d->engraveSpeedMax <= 10000U
      && d->engravePowerMin <= d->engravePowerMax && d->engravePowerMax <= 100U
      && d->areaHeightMm >= 1U && d->areaHeightMm <= 500U
      && d->areaWidthMm >= 1U && d->areaWidthMm <= 500U
      && d->textSpeed >= 1U && d->textSpeed <= 10000U
      && d->textPower <= 100U
      && d->perimeterSpeed >= 1U && d->perimeterSpeed <= 10000U
      && d->perimeterPower <= 100U;
}

static void readMaterialDefaults(void)
{
  MATERIAL_TEST_DEFAULTS candidate;
  u16 candidateValues[sizeof(candidate) / sizeof(u16)];
  const u32 valueCount = (u32)(sizeof(candidateValues) / sizeof(candidateValues[0]));
  u32 i;

  /* Defaults are stored as fourteen 32-bit words for STM32 Flash programming. */
  if(*((vu32 *)MT_DEFAULTS_MAGIC_ADDRESS) != MT_DEFAULTS_MAGIC)
    return;

  for(i = 0U; i < valueCount; i++)
    candidateValues[i] = (u16)(*((vu32 *)(uintptr_t)(MT_DEFAULTS_DATA_ADDRESS + (i * 4U))));

  memcpy(&candidate, candidateValues, sizeof(candidate));
  if(materialDefaultsAreValid(&candidate))
    memcpy(&materialTestDefaults, &candidate, sizeof(materialTestDefaults));
}

bool readStoredPara(void)
{
  if(*((vu32*)SIGN_ADDRESS) != PARA_SIGN)   return false;

  /* Load Material Test defaults even if touch calibration later proves invalid;
   * the startup recalibration path calls storePara() and must preserve them. */
  readMaterialDefaults();

  for(int i=0; i<sizeof(TSC_Para)/sizeof(TSC_Para[0]); i++)
  {
    u32 rawCoefficient = *((vu32 *)(uintptr_t)(TSC_ADDRESS + i*4));
    /* Preserve the stored 32-bit coefficient bit pattern, including sign. */
    memcpy(&TSC_Para[i], &rawCoefficient, sizeof(rawCoefficient));
  }

  /* A zero affine denominator means the saved calibration is unusable. */
  if(TSC_Para[6] == 0)
    return false;

  infoSettings.baudrate = *((vu32 *)(uintptr_t)SETTING_ADDRESS);

  /* New development settings are versioned in the former language word. */
  {
    const u32 storedOptions = *((vu32 *)(uintptr_t)(SETTING_ADDRESS + 4));
    if((storedOptions & 0xFFFF0000UL) == 0x4A4F0000UL)
    {
      infoSettings.jogXPositive = (storedOptions & (1UL << 0)) ? 1U : 0U;
      infoSettings.jogYPositive = (storedOptions & (1UL << 1)) ? 1U : 0U;
      infoSettings.jogZPositive = (storedOptions & (1UL << 2)) ? 1U : 0U;
      infoSettings.sdSerialLogEnabled = (storedOptions & (1UL << 3)) ? 1U : 0U;
      infoSettings.sdTestMatJobEnabled = (storedOptions & (1UL << 4)) ? 1U : 0U;
    }
    else
    {
      infoSettings.jogXPositive = 1U;
      infoSettings.jogYPositive = 1U;
      infoSettings.jogZPositive = 0U;
      infoSettings.sdSerialLogEnabled = 0U;
      infoSettings.sdTestMatJobEnabled = 0U;
    }
  }

  return true;
}

bool storePara(void)
{
  bool success = true;

  /* Never erase the shared calibration/settings page if the Material Test
   * defaults are inconsistent or outside their supported ranges. */
  if(!materialDefaultsAreValid(&materialTestDefaults))
    return false;

  FLASH_Unlock();

  if(FLASH_ErasePage(SIGN_ADDRESS) != FLASH_COMPLETE)
  {
    success = false;
  }

  if(success)
  {
    for(int i=0; i<sizeof(TSC_Para)/sizeof(TSC_Para[0]); i++)
    {
      if(FLASH_ProgramWord((TSC_ADDRESS + i*4), TSC_Para[i]) != FLASH_COMPLETE)
      {
        success = false;
        break;
      }
    }

    if(success && FLASH_ProgramWord(SETTING_ADDRESS, infoSettings.baudrate) != FLASH_COMPLETE)
      success = false;

    if(success)
    {
      u32 storedOptions = 0x4A4F0000UL;
      if(infoSettings.jogXPositive) storedOptions |= (1UL << 0);
      if(infoSettings.jogYPositive) storedOptions |= (1UL << 1);
      if(infoSettings.jogZPositive) storedOptions |= (1UL << 2);
      if(infoSettings.sdSerialLogEnabled) storedOptions |= (1UL << 3);
      if(infoSettings.sdTestMatJobEnabled) storedOptions |= (1UL << 4);

      if(FLASH_ProgramWord(SETTING_ADDRESS + 4, storedOptions) != FLASH_COMPLETE)
        success = false;
    }

    if(success)
    {
      u16 values[sizeof(materialTestDefaults) / sizeof(u16)];
      u32 i;
      const u32 valueCount = (u32)(sizeof(values) / sizeof(values[0]));
      memcpy(values, &materialTestDefaults, sizeof(materialTestDefaults));
      for(i = 0U; success && i < valueCount; i++)
      {
        if(FLASH_ProgramWord(MT_DEFAULTS_DATA_ADDRESS + (i * 4U), (u32)values[i]) != FLASH_COMPLETE)
          success = false;
      }
      if(success && FLASH_ProgramWord(MT_DEFAULTS_MAGIC_ADDRESS, MT_DEFAULTS_MAGIC) != FLASH_COMPLETE)
        success = false;
    }

    if(success && FLASH_ProgramWord(SIGN_ADDRESS, PARA_SIGN) != FLASH_COMPLETE)
      success = false;
  }

  FLASH_Lock();
  return success;
}
