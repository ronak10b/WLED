# ESP32 - Flash
1. Download the *WLED_17.0.0-dev_ESP32.bin* file located under /build_output/release/ folder.
2. Connect your ESP32 board to the computer.
3. Use ESP flasher tool or online https://esptool.spacehuhn.com tool.
4. Select the board COM port and upload the .bin downloaded in Step 1.
5. Once the flasher finishes successfully, restart the ESP board.

## WLED Configuration
1. You should see WLED-AP in your phone or computer Wi-Fi.
2. Connect to WLED-AP with default password wled1234.
3. Once connected, it will open the WLED default page to allow you to update settings.
4. Update below settings,
    - Host name by default will be wled-xxx.local change it to wled-<your initial> or some other name so you can navigate to it easily.
    - Change Network settings to allow WLED board to connect you to your home Wi-Fi.
5. Once update Wi-Fi info, it will automatically connected. Since we changed host name, it is recommonded to retstart the ESP board.
6. Now you should be able to navigate to the WLED config page using,http://wled-YourInitial.local
7. Depends on which LED you have connect but if you are using WS2814 RGB / RGBW then go to Config -> LED Hardware settings and set as below,
    - TBD
8. Save the changes.
9. Now update the **Sync Interface** as follow
    - Scroll to Type field and select ArtNet from the list.
    - Set the DMX universe to 0 since Chamsys start from 0.
    - Set the first fixture address, default is 1.
10. Save and return.
11. The WLED config is now completed and you can switch to Chamsys to setup for further control.

**Note:** In Chamsys, when you select the control Type ArtNet it will skip the commansds sent from WLED app or control page. It will only listen to Chamsys commands. The default behaviour of WLED is it will throw a confirmation message to override or override until reboot. If you select either, it will no longer be controlled from Chamsys. To gain the control back into Chamsys, you need to update the dropdown to set as Custom Port (leave the default port) and Save. Then change it back to ArtNet and Chamsys will back again get the full control on the LED.

## Chamsys MagicQ
1. Open Chamsys to setup and start relaying commands to WLED over artnet.
2. Go to Setup -> Network -> double click IP to make sure it is using machine's allocated IP.
3. Setup -> View DMX I/O -> select first Unniverse and make sure it is Enabled.
4. While in the View DMX I/O make sure the Out Type is set to **ArtNet**. You will noticed that it shows Uni 1 but over ArtNet it shows Out as Art 0.
5. While in the View DMX I/O, scroll right and see first Unicast cell, it would be showing Broadcast. 
6. Double click Broadcast and set the IP address of your WLED / ESP board.
7. Now go to Setup -> Net Manager -> View Art-Net and you should be able to see the ESP board discovered in there.

#### LED Patching
8. Patch the FixturesPress PATCH -> View Heads -> Choose Head.
9. Search for and select "Generic" then "RGBW".
10. Patch and select HTP(4), since it is 4 channel fixture.
11. To patch the 5 meter long strip with 6 LED per IC and 10 IC per meter it will be 300 LEDs. 
12. Patch them as follows:
    - heads@uni-channel = 50@0-4

