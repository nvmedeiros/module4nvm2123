# Interactive Dog Wag Photo Game 

This is an interactive randomized game that introduces you to a new dog every time you press a button. An ESP32 pulls a random dog photo from the Dog CEO API, displays it, wags a 3D printed dog tail attached to the servo horn attached to an SG90 micro servo motor, and announces any breed it hasn't shown you yet.

![demo](media/demo.gif)

## Parts

- ESP32 LILYGO T-Display board
- USB-C cable
- Jumper wires
- SG90 Micro Servo
- 3D printed servo horn (tail)

### Wiring

| Part | Connection |
|---|---|
| Servo signal | GPIO 27 |
| Servo power | 5V |
| Servo ground | GND |

The buttons are built into the board, and the fetch button is GPIO 35

### 3D-printed parts

The CAD files are linked in the files, labeled `nvm2123ServoTail.stl` and `module-4-stand.stl`. I custom made the servo horn that functions as a wagging dog tail. My professor, Dr. Tiffany Tseng, provided the .STL file of the stand that holds the ESP32 and servo motor. I did not edit this file. 

![servo tail movement](media/tailwag.gif)

## How it works

Upon starting up, a dog is displayed and the servo tail wags. A press on the fetch button (GPIO 35) asks dog.ceo for a random image URL. The URL is sent through the image service `images.weserv.nl`, which resizes the photo to fit the 240 x 135 display and re-encodes it as a JPEG. This is needed because the JPEG decoder library can't read every JPEG the Dog CEO API returns. The image is downloaded into memory and drawn with TJpg_Decoder.

- `wagTail()` moves the servo from 90 to 65, to 115, to 65, and back to 90 degrees.
- `extractBreed()` reads the breed from the original image URL. Dog CEO writes two-part breeds backwards in its URLs (ridgeback-rhodesian), so the function swaps the parts to display RHODESIAN RIDGEBACK. If that breed isn't in the `seenBreeds` list, it is added and the message is shown.

## Adjustments for running it

Ensure that `TFT_eSPI`, `ESP32Servo`, `TJpg_Decoder`, `Arduino_JSON` are installed in your Arduino library, and set your WiFi network in lines 14-15. I left the password string empty, as I worked under open networks. Then you can upload the sketch to the board. 

`MAX_IMG_BYTES` can be adjusted on line 18 to account for the size of the image. I currently have it set at `300000`, representing 300k mb. 

Note that the button to fetch a new dog is GPIO 35, and not GPIO 0.

I had to work on this project in the Barnard libraries so that I could more easily align with the Barnard Guest wifi I would be demoing under — just a fair warning that the rapid tail wag movement is pretty loud! I thought it sounded like the death beetle from Practical Magic…

## Credits & AI Usage

1. ESP32 stand 3D file provided by my professor, Dr. Tiffany Tseng
2. I used ChatGPT-6 to work out an issue displaying the JPEG images. I got sent error 8 from the decoder library, reading `Not supported JPEG standard`. After making changes such as accommodating for byte sizes, and still encountering errors, I prompted the model to help me find a solution. It suggested I integrate wsrv.nl, an image cache & resize service. This worked and the images finally displayed!

![display frame](media/dogDisplay.png)
















