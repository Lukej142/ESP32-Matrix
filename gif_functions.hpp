// Code copied from AnimatedGIF examples

#ifndef M5STACK_SD
// for custom ESP32 builds
#define M5STACK_SD SD
#endif


static void *GIFOpenFile(const char *fname, int32_t *pSize) {
  //log_d("GIFOpenFile( %s )\n", fname );
  FSGifFile = M5STACK_SD.open(fname);
  if (FSGifFile) {
    *pSize = FSGifFile.size();
    return (void *)&FSGifFile;
  }
  return NULL;
}


static void GIFCloseFile(void *pHandle) {
  File *f = static_cast<File *>(pHandle);
  if (f != NULL)
    f->close();
}


static int32_t GIFReadFile(GIFFILE *pFile, uint8_t *pBuf, int32_t iLen) {
  int32_t iBytesRead;
  iBytesRead = iLen;
  File *f = static_cast<File *>(pFile->fHandle);
  // Note: If you read a file all the way to the last byte, seek() stops working
  if ((pFile->iSize - pFile->iPos) < iLen)
    iBytesRead = pFile->iSize - pFile->iPos - 1;  // <-- ugly work-around
  if (iBytesRead <= 0)
    return 0;
  iBytesRead = (int32_t)f->read(pBuf, iBytesRead);
  pFile->iPos = f->position();
  return iBytesRead;
}


static int32_t GIFSeekFile(GIFFILE *pFile, int32_t iPosition) {
  int i = micros();
  File *f = static_cast<File *>(pFile->fHandle);
  f->seek(iPosition);
  pFile->iPos = (int32_t)f->position();
  i = micros() - i;
  //log_d("Seek time = %d us\n", i);
  return pFile->iPos;
}


#define BLACK 0x0000
// PANEL_RES_X * PANEL_CHAIN
// Draw a line of image directly on the LCD
void GIFDraw(GIFDRAW *pDraw)
{
  uint8_t  *s;
  uint16_t *usPalette;
  int x, y;

  usPalette = pDraw->pPalette;
  y = pDraw->iY + pDraw->y;

  // Center GIF canvas
  int canvasWidth = pDraw->iCanvasWidth;
  int centerX = (PANEL_RES_X * PANEL_CHAIN - canvasWidth) / 2;
  if (centerX < 0) centerX = 0;

  int frameLeft  = centerX + pDraw->iX;
  int frameRight = frameLeft + pDraw->iWidth;

  // --- 1. Clear areas OUTSIDE the frame ---
  for (x = 0; x < frameLeft && x < PANEL_RES_X * PANEL_CHAIN; x++) {
    dma_display->drawPixel(x, y, BLACK);
  }
  for (x = frameRight; x < PANEL_RES_X * PANEL_CHAIN; x++) {
    dma_display->drawPixel(x, y, BLACK);
  }

  s = pDraw->pPixels;

  // --- 2. Disposal method 2 handling ---
  if (pDraw->ucDisposalMethod == 2) {
    for (x = 0; x < pDraw->iWidth; x++) {
      if (s[x] == pDraw->ucTransparent)
        s[x] = pDraw->ucBackground;
    }
    pDraw->ucHasTransparency = 0;
  }

  // --- 3. Draw frame pixels ---
  if (pDraw->ucHasTransparency) {
    uint8_t ucTransparent = pDraw->ucTransparent;

    for (x = 0; x < pDraw->iWidth; x++) {
      uint8_t c = *s++;
      if (c != ucTransparent) {
        int px = frameLeft + x;
        if (px >= 0 && px < PANEL_RES_X * PANEL_CHAIN) {
          dma_display->drawPixel(px, y, usPalette[c]);
        }
      }
      // IMPORTANT: transparent pixels are intentionally ignored
    }
  } else {
    for (x = 0; x < pDraw->iWidth; x++) {
      int px = frameLeft + x;
      if (px >= 0 && px < PANEL_RES_X * PANEL_CHAIN) {
        dma_display->drawPixel(px, y, usPalette[*s]);
      }
      s++;
    }
  }
}