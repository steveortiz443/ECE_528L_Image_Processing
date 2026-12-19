# ECE 528/L - Robotics and Embedded Systems with Lab
**CSU Northridge**

**Department of Electrical and Computer Engineering**

## Image Processing Lab
The Image Processing lab interfaces with the following:

* User LEDs and push buttons of the TI MSP432 LaunchPad
* Adafruit 1.8" Color TFT LCD Display with microSD Card Breakout - ST7735R - [Product Link](https://www.adafruit.com/product/358)

The `img` folder contains the source images (`cat.jpg` and `pikachu.png`). They were converted to the
`cat` and `pikachu` arrays in the CCS project using `tools/image_to_st7735.py`.

## 1. Overview
 
This lab introduced students to the SPI communication protocol by interfacing with a 1.8" color TFT LCD. The EUSCI_A3 module is used in SPI mode to send commands and pixel data to the display. The lab also covers basic image processing, by applying the Sobel edge detection algorithm to images stored in flash memory. Students then modified the program to cycle through multiple images, and to display their name and favorite color.
 
## 2. Components Used
 
- 1 MSP432 LaunchPad
- 1 USB-A to Micro-USB Cable
- 1 Breadboard
- 1 1.8" Color TFT LCD Display (ST7735R)
- 8 Jumper Wires
 
### Pin Connections
 
| LCD Pin | MSP432 LaunchPad Pin |
| --- | --- |
| LITE | 3.3V |
| MISO | Not Connected |
| SCK | P9.5 (UCA3CLK) |
| MOSI | P9.7 (UCA3SIMO) |
| TFT_CS | P9.4 |
| CARD_CS | Not Connected |
| D/C | P9.6 |
| RESET | P9.3 |
| VCC | 3.3V |
| GND | GND |
 
## 3. Analysis and Results
 
The program begins with three LCD tests, the Character Test, Graphics Test, and Shapes Test, which are shown for about 3 seconds each. The cat image is then displayed, and the user buttons are checked every 10 ms.
 
### Sobel Edge Detection
 
Each pixel is first converted to grayscale. The algorithm then compares the pixels surrounding it to find how quickly the brightness changes in the horizontal and vertical directions. Large changes appear white, which forms the outline of the image, while flat regions appear dark.
 
### Task 6.1: Cycling Through Multiple Images
 
The S1 button cycles between the cat and Pikachu images, while the S2 button displays the edge-detected version of the current image. The images are stored in an array of pointers, with an index to keep track of which is selected.
 
Each edge-detected image takes up about 36 KB of the 64 KB of SRAM, so there is not enough room to store one for both images. The edge detection is instead computed each time it is needed, which results in a short delay before it is drawn.
 
The current button status is compared to the previous one, so that the program only responds when a button is first pressed. Otherwise, holding S1 would cycle through the images continuously.
 
### Task 6.2: Displaying a Name and Favorite Color
 
The Display_Name_And_Color function writes the name in black on a white background in the upper half of the LCD, and fills the lower half with red. A second press of S2 displays this screen, and pressing it again returns to the edge-detected image. Pressing S1 resets the order, so that the next S2 press always displays the edges first.
 
| Button | Action | LCD Label | LED1 |
| --- | --- | --- | --- |
| S1 (P1.1) | Display the next original image | Current: Original | OFF |
| S2 (P1.4) | Display the edge-detected image | Current: Edges | ON |
| S2 (P1.4, second press) | Display name and favorite color | None | ON |
 
## 4. Demonstration
 
- [Image Processing Demo](https://youtu.be/6NOAGLi_BCI?is=q1HkMyxK9_nSpIqG) - Shows S1 cycling between the cat and Pikachu images, and S2 alternating between the edge-detected image and the name and favorite color screen.
 
## 5. Known Issues or Limitations
 
The main issue encountered was a build error caused by a missing opening brace in the S2 section of the while loop. The brace had been commented out along with the older code, which led to errors at the very end of the file, rather than where the mistake had been made. The lesson learned from this had been to check that each brace has a match after commenting out code.
 
## 6. References
 
1. ece528L_fall26_lab6_image_processing.pdf
2. MSP432P4xx SimpleLink Microcontrollers Technical Reference Manual
3. ST7735R Datasheet - https://cdn-shop.adafruit.com/datasheets/ST7735R_V0.2.pdf
4. Adafruit 1.8" TFT Display Guide - https://learn.adafruit.com/1-8-tft-display
 
