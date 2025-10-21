#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include <SPI.h>
#include <SD.h>


#define TFT_CS   10
#define TFT_DC   9
#define TFT_RST  8
#define SD_CS  7


Adafruit_ST7735 tft = Adafruit_ST7735(TFT_CS, TFT_DC, TFT_RST);


String input = "";
int hungerValue = 0;
const uint8_t ICON_WIDTH = 24;
const uint8_t ICON_HEIGHT = 24;
const uint8_t PET_X = 42;
const uint8_t PET_Y = 25;
const uint8_t ICON_X = 10;
const uint8_t ICON_Y_START = 20;
const uint8_t ICON_SPACING = 34; // 24 height + 10 spacing
const uint8_t NUM_OPTIONS = 4;
uint16_t bgColor = tft.color565(151, 134, 108);
int currentSelection = -1; // -1 indicates no selection
bool selectionMade = false;


void setup() {
  Serial.begin(9600);
  while (!Serial);  // Wait for serial


  tft.initR(INITR_GREENTAB);
  tft.fillScreen(ST77XX_BLACK);


  if (!SD.begin(SD_CS)) {
    tft.setCursor(10, 10);
    tft.setTextColor(ST77XX_RED);
    tft.setTextSize(1);
    tft.println("SD init failed!");
    while (1);
  } else {
    tft.println("SD init succesfull");
  }
}




void loop() {
  if (Serial.available()) {
    char incoming = Serial.read();
    if (incoming != '\n' && incoming != '\r') {
      input += incoming;
    }
    if (incoming == '\n') {
      input.trim(); // Clean trailing newline or spaces
      Serial.println(input);
      manageGraphics(input);
      input = "";
    }


    delay(10);
  }
}


void manageGraphics(String input) {
 
  if (input == "GS") {
    displayStartScreen();
  } else if (input == "GP") {
    displayGameScreen();
  } else if (input == "GD" || input == "GE") {


    bmpDraw("/PET/DEAD.bmp", 0, 0); // Both mean game over
  } else if (input == "PD") {
    bmpDraw("/PET/DEAD.bmp", 0, 0);
  } else if (input == "PI") {
    displayPetIdle();
  } else if (input == "PHU") {
    displayPetHungry();
  } else if (input == "PHA") {
    displayPetHappy();
  } else if (input == "PP") {
    bmpDraw("/PET/PLAY.bmp", 50, 37);
  } else if (input == "SP") {
    bmpDraw("/PET/SLEEP.bmp", 50, 37);
  } else if (input == "R") {
    bmpDraw("/PET/ALERT.bmp", 0, 0);  // optional alert display
  } else if (input.startsWith("H")) {
    hungerValue = input.substring(1).toInt();
    displayHunger();
  } else if (input.startsWith("I")) {
    int index = input.substring(1).toInt();
    if (index >= 0 && index < NUM_OPTIONS) {
      currentSelection = index;
      selectionMade = true;
      updateMenuHighlight();
    }
  }
}


void displayStartScreen() {
  bmpDraw("/PET/TITLE.bmp", 0, 0);
}


void displayGameScreen() {
  bmpDraw("/PET/BK_TIT.bmp", 0, 0);
  bmpDraw("/PET/ICON1.bmp", ICON_X, ICON_Y_START);
  bmpDraw("/PET/ICON2.bmp", ICON_X, ICON_Y_START + ICON_SPACING);
  bmpDraw("/PET/ICON3.bmp", ICON_X, ICON_Y_START + 2 * ICON_SPACING);
  bmpDraw("/PET/ICON4.bmp", ICON_X, ICON_Y_START + 3 * ICON_SPACING);
  displayPetIdle();
  drawStaticLabels();
  currentSelection = -1;
  selectionMade = false;
}


void drawStaticLabels() {
  tft.setTextSize(1);
  tft.setTextColor(ST77XX_WHITE);
  tft.setCursor(128 - 40, 5);  // Adjust for label position
  tft.print("H:");
  tft.setCursor(103, 5);
  tft.print(100);
}


void displayPetIdle() {
  bmpDraw("/PET/IDLE.bmp", PET_X, PET_Y);
}


void displayPetHungry() {
  bmpDraw("/PET/HNGRY.bmp", PET_X, PET_Y);
}


void displayPetHappy() {
  bmpDraw("/PET/Happy.bmp", PET_X, PET_Y);
}


void updateMenuHighlight() {
  static int8_t lastSelection = -1; // Keep track of previously drawn selection


  // Only clear the previous selection highlight if it's different from the current one
  if (selectionMade && lastSelection != currentSelection && lastSelection >= 0) {
    uint8_t yPrev = ICON_Y_START + lastSelection * ICON_SPACING;
    tft.drawRect(ICON_X - 2, yPrev - 2, ICON_WIDTH + 4, ICON_HEIGHT + 4, bgColor); // Erase with bg color
  }


  // Draw new highlight if selection is made
  if (selectionMade && currentSelection >= 0) {
    uint8_t y = ICON_Y_START + currentSelection * ICON_SPACING;
    tft.drawRect(ICON_X - 2, y - 2, ICON_WIDTH + 4, ICON_HEIGHT + 4, ST77XX_WHITE);
    lastSelection = currentSelection;
  }
}


void displayHunger() {
  const int valueX = 128 - 25;  // Adjust to match right of "H:"
  const int valueY = 5;


  String hungerValueText = String(hungerValue);
  int16_t x1, y1;
  uint16_t w, h;


  tft.setTextSize(1);
  tft.setTextColor(ST77XX_WHITE);
  tft.getTextBounds(hungerValueText, valueX, valueY, &x1, &y1, &w, &h);


  // Clear previous number area with background color
  tft.fillRect(valueX, valueY, w + 5, h, bgColor);  // +2 to ensure full coverage


  // Redraw only the number
  tft.setCursor(valueX, valueY);
  tft.print(hungerValueText);
}




#define BUFFPIXEL 20
void bmpDraw(char *filename, uint8_t x, uint16_t y) {
 
  File     bmpFile;
  int      bmpWidth, bmpHeight;   // W+H in pixels
  uint8_t  bmpDepth;              // Bit depth (currently must be 24)
  uint32_t bmpImageoffset;        // Start of image data in file
  uint32_t rowSize;               // Not always = bmpWidth; may have padding
  uint8_t  sdbuffer[3*BUFFPIXEL]; // pixel buffer (R+G+B per pixel)
  uint8_t  buffidx = sizeof(sdbuffer); // Current position in sdbuffer
  boolean  goodBmp = false;       // Set to true on valid header parse
  boolean  flip    = true;        // BMP is stored bottom-to-top
  int      w, h, row, col;
  uint8_t  r, g, b;
  uint32_t pos = 0, startTime = millis();
 
  if((x >= tft.width()) || (y >= tft.height())) return;
 
  Serial.println();
  Serial.print(F("Loading image '"));
  Serial.print(filename);
  Serial.println('\'');
 
  // Open requested file on SD card
  if ((bmpFile = SD.open(filename)) == NULL) {
    Serial.print(F("File not found"));
    return;
  }
 
  // Parse BMP header
  if(read16(bmpFile) == 0x4D42) { // BMP signature
    Serial.print(F("File size: ")); Serial.println(read32(bmpFile));
    (void)read32(bmpFile); // Read & ignore creator bytes
    bmpImageoffset = read32(bmpFile); // Start of image data
    Serial.print(F("Image Offset: ")); Serial.println(bmpImageoffset, DEC);
    // Read DIB header
    Serial.print(F("Header size: ")); Serial.println(read32(bmpFile));
    bmpWidth  = read32(bmpFile);
    bmpHeight = read32(bmpFile);
    if(read16(bmpFile) == 1) { // # planes -- must be '1'
      bmpDepth = read16(bmpFile); // bits per pixel
      Serial.print(F("Bit Depth: ")); Serial.println(bmpDepth);
      if((bmpDepth == 24) && (read32(bmpFile) == 0)) { // 0 = uncompressed
 
        goodBmp = true; // Supported BMP format -- proceed!
        Serial.print(F("Image size: "));
        Serial.print(bmpWidth);
        Serial.print('x');
        Serial.println(bmpHeight);
 
        // BMP rows are padded (if needed) to 4-byte boundary
        rowSize = (bmpWidth * 3 + 3) & ~3;
 
        // If bmpHeight is negative, image is in top-down order.
        // This is not canon but has been observed in the wild.
        if(bmpHeight < 0) {
          bmpHeight = -bmpHeight;
          flip      = false;
        }
 
        // Crop area to be loaded
        w = bmpWidth;
        h = bmpHeight;
        if((x+w-1) >= tft.width())  w = tft.width()  - x;
        if((y+h-1) >= tft.height()) h = tft.height() - y;
 
        // Set TFT address window to clipped image bounds
        tft.startWrite();
        tft.setAddrWindow(x, y, w, h);
 
        for (row=0; row<h; row++) { // For each scanline...
 
          // Seek to start of scan line.  It might seem labor-
          // intensive to be doing this on every line, but this
          // method covers a lot of gritty details like cropping
          // and scanline padding.  Also, the seek only takes
          // place if the file position actually needs to change
          // (avoids a lot of cluster math in SD library).
          if(flip) // Bitmap is stored bottom-to-top order (normal BMP)
            pos = bmpImageoffset + (bmpHeight - 1 - row) * rowSize;
          else     // Bitmap is stored top-to-bottom
            pos = bmpImageoffset + row * rowSize;
          if(bmpFile.position() != pos) { // Need seek?
            tft.endWrite();
            bmpFile.seek(pos);
            buffidx = sizeof(sdbuffer); // Force buffer reload
          }
 
          for (col=0; col<w; col++) { // For each pixel...
            // Time to read more pixel data?
            if (buffidx >= sizeof(sdbuffer)) { // Indeed
              bmpFile.read(sdbuffer, sizeof(sdbuffer));
              buffidx = 0; // Set index to beginning
              tft.startWrite();
            }
 
            // Convert pixel from BMP to TFT format, push to display
            b = sdbuffer[buffidx++];
            g = sdbuffer[buffidx++];
            r = sdbuffer[buffidx++];
            tft.pushColor(tft.color565(r,g,b));
          } // end pixel
        } // end scanline
        tft.endWrite();
        Serial.print(F("Loaded in "));
        Serial.print(millis() - startTime);
        Serial.println(" ms");
      } // end goodBmp
    }
  }
 
  bmpFile.close();
  if(!goodBmp) Serial.println(F("BMP format not recognized."));
}


// These read 16- and 32-bit types from the SD card file.
// BMP data is stored little-endian, Arduino is little-endian too.
// May need to reverse subscript order if porting elsewhere.
 
uint16_t read16(File f) {
  uint16_t result;
  ((uint8_t *)&result)[0] = f.read(); // LSB
  ((uint8_t *)&result)[1] = f.read(); // MSB
  return result;
}
 
uint32_t read32(File f) {
  uint32_t result;
  ((uint8_t *)&result)[0] = f.read(); // LSB
  ((uint8_t *)&result)[1] = f.read();
  ((uint8_t *)&result)[2] = f.read();
  ((uint8_t *)&result)[3] = f.read(); // MSB
  return result;
}





