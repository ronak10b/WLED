
## Chamsys
1. Patch the FixturesPress PATCH -> View Heads -> Choose Head.
2. Search for and select "Generic" then "RGBW".
3. Patch and select HTP(4), since it is 4 channel fixture.
4. To patch the 5 meter long strip with 6 LED per IC and 10 IC per meter it will be 300 LEDs. 
5. Patch them as follows:
    - heads@uni-channel = 50@0-4
    - Universe A: 128 Pixels \(\times \) 4 channels = 512 channels. Set Universe to A, Address to 1, Quantity: 1, Mode: RGBW
    - Universe B: 128 Pixels \(\times \) 4 channels = 512 channels. Set Universe to B, Address to 1, Quantity: 1, Mode: RGBW
    - Universe C: 44 Pixels \(\times \) 4 channels = 176 channels. Set Universe to C, Address to 1, Quantity: 1, Mode: RGBW.