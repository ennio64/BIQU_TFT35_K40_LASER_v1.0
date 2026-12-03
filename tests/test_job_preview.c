#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../TFT35/src/User/Menu/Job.c"

static const char *fakeData =
    "\xEF\xBB\xBF; test file\r\n"
    "G21\n"
    "G90\n"
    "G91.1\n"
    "G0 X10 Y10\n"
    "G1 X20 Y10 F500 S200000\n"
    "G91\n"
    "G1 X0 Y5\n"
    "G92 X0 Y0\n"
    "G20\n"
    "G90\n"
    "G1 X1 Y1\n"
    "M5\n";

FRESULT f_open(FIL *fp, const TCHAR *path, BYTE mode)
{
    (void)path; (void)mode;
    fp->fptr = 0;
    return FR_OK;
}
FRESULT f_read(FIL *fp, void *buff, UINT requested, UINT *readCount)
{
    size_t len = strlen(fakeData);
    size_t remain = (fp->fptr < len) ? len - (size_t)fp->fptr : 0U;
    size_t n = remain < requested ? remain : requested;
    memcpy(buff, fakeData + fp->fptr, n);
    fp->fptr += (FSIZE_t)n;
    *readCount = (UINT)n;
    return FR_OK;
}
FRESULT f_close(FIL *fp) { (void)fp; return FR_OK; }

int main(void)
{
    (void)snprintf(jobSelectedPath, sizeof(jobSelectedPath), "SD:/test.nc");
    assert(jobAnalyzeFile());
    assert(jobTotalLines == 12U);
    assert(jobMotionCount == 4U);
    assert(jobMinX == 0.0f);
    assert(jobMinY == 0.0f);
    assert(jobMaxX > 25.39f && jobMaxX < 25.41f);
    assert(jobMaxY > 25.39f && jobMaxY < 25.41f);
    assert(jobPreviewSegmentCount >= 1U);
    printf("preview parser OK: lines=%lu moves=%lu segments=%u X=[%.1f,%.1f] Y=[%.1f,%.1f]\n",
           (unsigned long)jobTotalLines, (unsigned long)jobMotionCount,
           (unsigned)jobPreviewSegmentCount, jobMinX, jobMaxX, jobMinY, jobMaxY);
    return 0;
}
