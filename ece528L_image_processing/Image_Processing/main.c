/**
 * @file ST7735_main.c
 *
 * @brief Main source code for the ST7735 LCD program.
 *
 * This file contains the main entry point for the ST7735 LCD program,
 * which is used to demonstrate the ST7735 driver on the MSP432P401R LaunchPad.
 * The ST7735 driver is ported from Jonathan Valvano's TM4C123 driver (ST7735_4C123),
 * and the demos below are taken from ST7735TestMain.c.
 *
 * The demo performs the following steps:
 *  1. Character test (main2 in ST7735TestMain.c): characters in different sizes and colors
 *  2. Graphics test (main8 in ST7735TestMain.c): plots a cubic and a linear function
 *  3. Shapes test: rectangles, lines, and circles
 *  4. Main test: displays cat.jpg (converted to src/cat.c with tools/image_to_st7735.py)
 *     and its Sobel edge-detected version (see Edge_Detection.c):
 *      - Press S1 (P1.1) to display the original image (LED1 off)
 *      - Press S2 (P1.4) to display the edge-detected image (LED1 on)
 *
 * The ST7735 uses the following SPI configuration:
 *  - SPI Mode 0
 *  - Chip Select Active Low
 *  - SCLK Frequency: 4 MHz
 *  - MSB First
 *
 * The following connections must be made:
 *  - ST7735 Backlight  (pin 10)  <-->  MSP432 LaunchPad VCC (3.3V)
 *  - ST7735 MISO       (pin 9)   <-->  Not connected
 *  - ST7735 SCK        (pin 8)   <-->  MSP432 LaunchPad Pin P9.5 (SCLK)
 *  - ST7735 MOSI       (pin 7)   <-->  MSP432 LaunchPad Pin P9.7 (MOSI)
 *  - ST7735 TFT_CS     (pin 6)   <-->  MSP432 LaunchPad Pin P9.4 (CS)
 *  - ST7735 CARD_CS    (pin 5)   <-->  Not connected
 *  - ST7735 D/C        (pin 4)   <-->  MSP432 LaunchPad Pin P9.6 (D/C)
 *  - ST7735 RESET      (pin 3)   <-->  MSP432 LaunchPad Pin P9.3 (RESET)
 *  - ST7735 VCC        (pin 2)   <-->  MSP432 LaunchPad VCC (3.3V)
 *  - ST7735 GND        (pin 1)   <-->  MSP432 LaunchPad GND
 *
 */

#include <stdint.h>
#include <stdio.h>
#include "msp.h"
#include "inc/Clock.h"
#include "inc/CortexM.h"
#include "inc/GPIO.h"
#include "inc/EUSCI_A0_UART.h"
#include "inc/ST7735.h"
#include "inc/cat.h"
#include "inc/Edge_Detection.h"
#include "inc/pikachu.h"

// Values returned by Get_Buttons_Status() (the buttons are active low)
#define S1_PRESSED          0x10    // P1.1 pressed, P1.4 not pressed
#define S2_PRESSED          0x02    // P1.1 not pressed, P1.4 pressed


// Image currently shown on the LCD
#define SHOWING_ORIGINAL    0
#define SHOWING_EDGES       1

// Edge-detected version of the cat image (128 x 142 x 2 bytes = 36 KB of RAM)
//static uint16_t cat_edges[CAT_WIDTH * CAT_HEIGHT];

// Number of images that S1 cycles through
#define NUMBER_OF_IMAGES    2

// Images that can be displayed (all of them are CAT_WIDTH x CAT_HEIGHT pixels)
static const uint16_t *images[NUMBER_OF_IMAGES] = {cat, pikachu};

// Edge-detected version of the selected image (128 x 142 x 2 bytes = 36 KB of RAM)
// There is only enough RAM for one, so it is computed again each time S2 is pressed
static uint16_t edge_image[CAT_WIDTH * CAT_HEIGHT];

/**
 * @brief Displays a cat-sized image centered on a black screen, with a label at the top.
 *
 * The image arrays use the same format as Valvano's BmpConvert16.exe (16-bit BGR565,
 * rows stored bottom to top). ST7735_DrawBitmap() takes the BOTTOM-left corner of the image.
 *
 * @param image - Pointer to a CAT_WIDTH x CAT_HEIGHT image (cat or cat_edges)
 * @param label - Text shown above the image (at most 21 characters)
 *
 * @return None
 */
void Display_Cat_Image(const uint16_t *image, char *label)
{
    // Center the image: leave (screen height - image height) / 2 rows above it
    int16_t x = (ST7735_TFTWIDTH - CAT_WIDTH) / 2;
    int16_t top = (ST7735_TFTHEIGHT - CAT_HEIGHT) / 2;
    int16_t bottom = top + CAT_HEIGHT - 1;

    ST7735_FillScreen(ST7735_BLACK);
    ST7735_DrawBitmap(x, bottom, image, CAT_WIDTH, CAT_HEIGHT);

    // The label fits in the 9 rows above the image (characters are 8 pixels tall)
    ST7735_DrawString(0, 0, label, ST7735_YELLOW);
}

/**
 * @brief Character test (from main2 in ST7735TestMain.c).
 *
 * Draws "charTEST" in sizes 1 to 4 using ST7735_DrawCharS() (transparent background)
 * and "Adv charTest" in sizes 1 and 2 using ST7735_DrawChar() (solid background).
 *
 * @param None
 *
 * @return None
 */
void Character_Test()
{
    const char text[] = "charTEST";
    const uint16_t colors[] =
    {
        ST7735_Color565(255, 0, 0),   ST7735_Color565(255, 128, 0), ST7735_Color565(255, 255, 0), ST7735_Color565(128, 255, 0),
        ST7735_Color565(0, 255, 0),   ST7735_Color565(0, 255, 255), ST7735_Color565(0, 0, 255),   ST7735_Color565(128, 0, 255)
    };

    ST7735_FillScreen(ST7735_BLACK);

    // Sizes 1 to 4, using the same positions as main2 in ST7735TestMain.c
    // ("char" and "TEST" are separated by two character widths)
    const int16_t row_y[] = {0, 8, 24, 48};

    for (uint8_t size = 1; size <= 4; size++)
    {
        for (int i = 0; i < 8; i++)
        {
            int16_t x = (i < 4) ? (i * 6 * size) : ((i + 1) * 6 * size);
            ST7735_DrawCharS(x, row_y[size - 1], text[i], colors[i], 0, size);
        }
    }

    // Solid background characters: size 2 using pixel coordinates (ST7735_DrawChar),
    // then size 1 using character coordinates (ST7735_DrawString: column 0 to 20, row 0 to 15)
    ST7735_DrawChar(0, 100, 'A', ST7735_Color565(255, 128, 128), 0, 2);
    ST7735_DrawChar(12, 100, 'd', ST7735_Color565(255, 0, 0), 0, 2);
    ST7735_DrawChar(24, 100, 'v', ST7735_Color565(255, 128, 0), 0, 2);
    ST7735_DrawString(0, 15, "Adv charTest", ST7735_Color565(255, 128, 128));

    Clock_Delay1ms(3000);
}

/**
 * @brief Graphics test (from main8 in ST7735TestMain.c).
 *
 * Plots a cubic function and a linear function using the ST7735 plot functions.
 *
 * @param None
 *
 * @return None
 */
void Graphics_Test()
{
    ST7735_FillScreen(ST7735_BLACK);
    ST7735_SetCursor(0, 0);
    ST7735_SetTextColor(ST7735_YELLOW);

    ST7735_OutString("Graphics test\n");
    ST7735_OutString("cubic function\n");
    ST7735_PlotClear(0, 4095);  // range from 0 to 4095

    for (uint32_t j = 0; j < 128; j++)
    {
        ST7735_PlotPoints(j*j/2 + 900 - (j*j/256)*j, 32*j);  // cubic, linear
        ST7735_PlotNext();
    }   // called 128 times

    Clock_Delay1ms(3000);
}

/**
 * @brief Draws rectangles, lines, and circles.
 *
 * @param None
 *
 * @return None
 */
void Shapes_Test()
{
    ST7735_FillScreen(ST7735_BLACK);

    // Color bars across the top of the screen
    const uint16_t colors[] = {ST7735_RED, ST7735_YELLOW, ST7735_GREEN, ST7735_CYAN, ST7735_BLUE, ST7735_MAGENTA, ST7735_WHITE, ST7735_BLACK};

    for (int i = 0; i < 8; i++)
    {
        ST7735_FillRect(i * 16, 0, 16, 40, colors[i]);
    }

    // Border around the whole screen
    ST7735_DrawFastHLine(0, 0, ST7735_TFTWIDTH, ST7735_WHITE);
    ST7735_DrawFastHLine(0, ST7735_TFTHEIGHT - 1, ST7735_TFTWIDTH, ST7735_WHITE);
    ST7735_DrawFastVLine(0, 0, ST7735_TFTHEIGHT, ST7735_WHITE);
    ST7735_DrawFastVLine(ST7735_TFTWIDTH - 1, 0, ST7735_TFTHEIGHT, ST7735_WHITE);

    // Fan of lines
    for (int16_t x = 0; x < ST7735_TFTWIDTH; x += 16)
    {
        ST7735_Line(ST7735_TFTWIDTH / 2, 100, x, 50, ST7735_GREEN);
    }

    // Circles
    ST7735_DrawCircle(20, 120, ST7735_RED);
    ST7735_DrawSmallCircle(60, 120, ST7735_YELLOW);
    ST7735_FillRect(90, 110, 25, 25, ST7735_BLUE);

    Clock_Delay1ms(3000);
}

/**
 * @brief Displays a first and last name in the upper half of the LCD and a favorite color in the lower half.
 *
 * The name is written in black on a white background using size 2 characters.
 * Each character is 12 pixels wide, so each name can have at most 10 characters.
 *
 * @param None
 *
 * @return None
 */
void Display_Name_And_Color()
{
    char first_name[] = "Steve";
    char last_name[] = "Ortiz";

    // ST7735_Color565(red, green, blue): each value is from 0 to 255
    uint16_t favorite_color = ST7735_Color565(255, 0, 0);

    // Upper half (rows 0 to 79): white background
    ST7735_FillRect(0, 0, ST7735_TFTWIDTH, ST7735_TFTHEIGHT / 2, ST7735_WHITE);

    // Write the first and last name in black, one character at a time
    for (int i = 0; first_name[i] != '\0'; i++)
    {
        ST7735_DrawCharS(4 + (i * 12), 20, first_name[i], ST7735_BLACK, ST7735_WHITE, 2);
    }

    for (int i = 0; last_name[i] != '\0'; i++)
    {
        ST7735_DrawCharS(4 + (i * 12), 44, last_name[i], ST7735_BLACK, ST7735_WHITE, 2);
    }

    // Lower half (rows 80 to 159): favorite color
    ST7735_FillRect(0, ST7735_TFTHEIGHT / 2, ST7735_TFTWIDTH, ST7735_TFTHEIGHT / 2, favorite_color);
}

int main(void)
{
    // Ensure that interrupts are disabled during initialization
    DisableInterrupts();

    // Initialize the 48 MHz Clock
    Clock_Init48MHz();

    // Initialize the built-in red LED
    LED1_Init();

    // Initialize the user buttons S1 (P1.1) and S2 (P1.4)
    Buttons_Init();

    // Initialize EUSCI_A0_UART
    EUSCI_A0_UART_Init_Printf();

    // Initialize the ST7735 LCD using EUSCI_A3_SPI.
    // Note: Use INITR_BLACKTAB or INITR_GREENTAB if the colors or edges look wrong
    ST7735_InitR(INITR_REDTAB);

    // Enable the interrupts used by the modules
    EnableInterrupts();

    printf("ST7735 LCD Demo\n");

    printf("Character test\n");
    Character_Test();

    printf("Graphics test\n");
    Graphics_Test();

    printf("Shapes test\n");
    Shapes_Test();

//    // Main test: Compute the edge-detected image once, and then switch between the
//    // original and the edge-detected image with the push buttons
//    printf("Applying Sobel edge detection\n");
//    Edge_Detection_Sobel(cat, cat_edges, CAT_WIDTH, CAT_HEIGHT);
//
//    printf("Displaying original image (S1: original, S2: edges)\n");
//    Display_Cat_Image(cat, "Current: Original");
//    LED1_Output(0);
//
//    uint8_t showing = SHOWING_ORIGINAL;
//
//    while(1)
//    {
//        uint8_t button_status = Get_Buttons_Status();
//
//        // If S1 on the MSP432 LaunchPad is pressed,
//        // display the original image and only redraw if it is not already shown on the LCD
//        if ((button_status == S1_PRESSED) && (showing != SHOWING_ORIGINAL))
//        {
//            printf("Displaying original image\n");
//            Display_Cat_Image(cat, "Current: Original");
//            LED1_Output(0);
//            showing = SHOWING_ORIGINAL;
//        }
//
//        // If S2 on the MSP432 LaunchPad is pressed,
//        // display the filtered image (edge detection)
//        else if ((button_status == S2_PRESSED) && (showing != SHOWING_EDGES))
//        {
//            printf("Displaying edge-detected image\n");
//            Display_Cat_Image(cat_edges, "Current: Edges");
//            LED1_Output(1);
//            showing = SHOWING_EDGES;
//        }
//
//        Clock_Delay1ms(10);
//    }

    // Main test: Cycle through the original images with S1 and
    // display the edge-detected version of the current image with S2
    printf("Displaying original image (S1: next image, S2: edges)\n");

    // Index of the image that is currently selected (0: cat, 1: pikachu)
    uint8_t image_index = 0;

    // Screen displayed the next time S2 is pressed (0: edges, 1: name and favorite color)
    uint8_t next_s2_screen = 0;

    Display_Cat_Image(images[image_index], "Current: Original");
    LED1_Output(0);

    // Store the previous button status to detect when a button is first pressed
    uint8_t previous_button_status = Get_Buttons_Status();

    while(1)
    {
        uint8_t button_status = Get_Buttons_Status();

        // Only respond if the button status has changed since the last check.
        // Otherwise, holding down S1 would cycle through the images continuously
        if (button_status != previous_button_status)
        {
            // If S1 on the MSP432 LaunchPad is pressed, display the next original image
            if (button_status == S1_PRESSED)
            {
                // Select the next image and go back to the first one after the last image
                image_index++;

                if (image_index >= NUMBER_OF_IMAGES)
                {
                    image_index = 0;
                }

                printf("Displaying original image %d\n", image_index);
                Display_Cat_Image(images[image_index], "Current: Original");
                LED1_Output(0);

                // The next S2 press must display the edge-detected image
                next_s2_screen = 0;
            }

            // If S2 on the MSP432 LaunchPad is pressed, apply the Sobel edge detection
            // to the current image and display the result
            else if (button_status == S2_PRESSED)
            {
//            {
//                printf("Applying Sobel edge detection to image %d\n", image_index);
//                Edge_Detection_Sobel(images[image_index], edge_image, CAT_WIDTH, CAT_HEIGHT);
//                Display_Cat_Image(edge_image, "Current: Edges");
//                LED1_Output(1);
//            }
                if (next_s2_screen == 0)
                    {
                        printf("Applying Sobel edge detection to image %d\n", image_index);
                        Edge_Detection_Sobel(images[image_index], edge_image, CAT_WIDTH, CAT_HEIGHT);
                        Display_Cat_Image(edge_image, "Current: Edges");
                        next_s2_screen = 1;
                    }
                    else
                    {
                        printf("Displaying name and favorite color\n");
                        Display_Name_And_Color();
                        next_s2_screen = 0;
                    }

                    LED1_Output(1);
                }
        }

        previous_button_status = button_status;

        Clock_Delay1ms(10);
    }
}
