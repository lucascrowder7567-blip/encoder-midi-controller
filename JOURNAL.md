---
title: "encoder-midi-controller"
author: "Lucas Crowder"
description: "a midi controller with 4 encoders on it for sound and lighting tech"
created_at: "2026-24-09"
---

# September 24  Beginnings/ layout 
![layout](assets/Screenshot(1).png)
I spent today setting up the project and designing some options for the layout of the components.



# September 26 Research 
I started today out with doing some research on the parts and components I would need.  
  
I needed a controller and at first i was looking at the teency 4.0/4.1 but with its much higher cost and the fact that it is overkill for this situation I ended up going with the raspberry pi pico. 

for the encoders I am going with a bourns 64ppr optical encoder [EM14R0A-M25-L064S](https://www.mouser.com/en/ProductDetail/Bourns/EM14R0A-M25-L064S?qs=1lgFYnuX1%252BwmsRG7w4OCUg%3D%3D) it is on the pricey side but this is a project for my brother and he wanted high quality encoders and he is paying for a lot of it. 
![encoder choice](assets/Screenshot(2).png)

there is an issue that the encoder runs at 5v and the pico can only handle signals at 3.3v so I found an IC [74LVC245 - Breadboard Friendly 8-bit Logic Level Shifter](https://www.adafruit.com/product/735#description) that coverts the voltage and it doesn't degrade signal edges like Resistor Voltage Dividers and MOSFET-based Modules.

# September 30  making the schematic
Today I got done with the schematic portion of the PCB
![schematic of PCB](assets/Screenshot(3).png)

I was luckily able to find a symbol for the encoders on the vendors website. I wasn't as lucky with the logic level shifter IC and as I am not the most experienced with that part of ECAD it took a while but I got it done.
![picture of IC symbol](assets/Screenshot(10).png)

# October 3 PCB layout
Today I started on the layout and routing for the PCB
![layout at end of October 3rd](assets/Screenshot(8).png)

I was struggling to find a location to place the pico where I would be out of the way and I would still be able to access all the needed pins easily so I ended up figuring out that I could surface mount the board so that I could use the back copper under the pads to rout traces.
![picture of SMD pico](assets/Screenshot(7).png)



# October 5 cleaning up and finishing PCB
Today I finished up the PCB routing

![layout at end of October 5th](assets/Screenshot(9).png)

there was not much I did but clean things up. I had to move a number of the traces on the back copper to the front copper so the ground plane was less broken up

# October 13 3D MODELS
Today I made progress on the 3d models for the PCB and case
![3D models at end of October 13th](assets/Screenshot(6).png)

I assigned all the 3d models for the components in Kicad than exported it to Onshape. It took two tries as I right away realized I forgot to add mounting holes to the PCB.

i designed the bottom plate and was working on the top cover when I realized that the encoders stuck out quite a bit from the keys so I replaced them with a slightly shorter version [EM14R0D-M20-L064S](https://www.mouser.com/en/ProductDetail/Bourns/EM14R0D-M20-L064S?qs=CrTVAl0CcnLShMqPEt46xw%3D%3D)

![3D models at end of October 13th](assets/Screenshot(11).png)

# October 16 continuing on case model
Today I continued work on modeling the case.
![3D models at end of October 16th](assets/Screenshot(12).png)

I added [rubber pads](https://us.rs-online.com/product/3m/sj5008/71084044/?srsltid=AU7gw4V0mWjLraRceBR4rFQhyrX0cXkZM5Yg3UQO1DZGuiu9x-XZ9TS8AXo) for the feet and raised the top half of the case so the knobs wouldn't be so tall 

there where some issues. 
- the holes to screw everything together are to close to the edges and look weird
- I wanted the knobs to be a bit wider
- the transition between the lower section and the higher section looks weird with it being sandwiched closely between the knobs and keys
- the bar between some of the keys is rather thin and could be fragile
- there is an uneven spacing on ether side of the board

![3D models at end of October 13th](assets/Screenshot(13).png)![3D models at end of October 13th](assets/Screenshot(14).png)

I plan on doing some finale edits on the PCB to fix these issues next

# October 17 fixing issues

from yesterday i had these problems \-

- the holes to screw everything together are to  close to the edges and look weird  
- I wanted the knobs to be a bit wider  
- the transition between the lower section and the higher section looks weird with it being sandwiched closely between the knobs and keys  
- the bar between some of the keys is rather thin and could be fragile  
- there is an uneven spacing on ether side of the board

I went back to the PCB cad and spaced everything out a bit better
![PCB before](assets/Screenshot(15).png) ![PCB after](assets/Screenshot(16).png)

I afterword had to redo most of the cad for the case but things went fairly smoothly

# October 19-31 studying code

throughout this time I was to busy to work much on the project much other than of and on studying the piko sdk and refreshing myself on the c coding language. 
![pico sdk](assets/Screenshot(17).png) ![c logo](assets/Screenshot(18).png)

I found that in order to send midi packages I needed to use the midi USB library

I ended up setting up the pico extension in vs code so I could push the code when I ended up writing it

# November 6 starting programing

today I started the code for the midi device ![cmake code](assets/Screenshot(19).png)

I spent the day mostly on the configuration header files for tiny USB and figuring out the cmake. I got the USB\_descriptors and tusb\_config files from the tiny USB git-hub and updated them to fit my needs

# November 7 continuing code

today I worked on the main file and figured out reading the encoders
![pio](assets/Screenshot(20).png)

I wanted the ability to read the encoders using quadrature so they would be more acurate and I fond that on the pico you can use pio state machines to calculate thing like this so I used the premade one they they have on there git hub with minor ajustments.

I then made a function to take the value and return the displacement from the previous value formatting it to be sent as a midi signal

# November 9 the bulk of it
today I worked on setting u both the switch board and the majority of the midi task
![main loop](assets/Screenshot(21).png)

the code that I found for inspiration for how to work the switch board was just outputting it to the console and I needed a way to get the value out of the function.
I felt that it would be tedious and messy to return each value separately like I was doing with the encoders so I used the following code to update an aray whenever one of the values change.

      for (int r = 0; r < NUM_ROWS; r++) {
        // Drive current row low
        gpio_put(ROW_PINS[r], 0);
        
        // Small delay for signal stabilization
        sleep_us(10);

        for (int c = 0; c < NUM_COLS; c++) {
            //turn the row and colom into the sitch number (r1 c1 = sw1)  (r1 c2 =sw2)  (r2 c1 = sw3) ext
            sw_num = 2*(r-1)+c;
            // Check if column is pulled low by the active row
            if (gpio_get(COL_PINS[c]) == 0) {
                sw[sw_num]=127;
            }else{ 
                sw[sw_num]=0;
            }

        }  
this worked fairly well so I decided to do the same with the encoders 

# November 11 sending midi signals
all that was left to do before getting the parts was to put in the code to actually send the signals. which was simple enough
![midi task code](assets/Screenshot(22).png)

# November 14 encoder issues

I realized that there was en error in my code. the value for the encoder is found more often than the signal is sent and the value sent is based on the difference from the previous value collected so if it is collected twice before the value is sent than the first value is deleted

    void encoder_task(PIO pio, uint sm, uint8_t NUM_SM, uint *en){
    
        for (int i =0; i < NUM_SM; i++){
    
            int32_t old_value = en[i];
            int32_t new_value = quadrature_encoder_get_count(pio, sm);
            int32_t delta = new_value - old_value;
            en[i] = 64 + delta;
    
        }
      
    }

I added the following lines to make it only poll once per time the midi signal is sent
        
        static uint32_t start_ms = 0;
    
        if (board_millis() - start_ms < poll_rate - 15 ) return; // not enough time
        start_ms += poll_rate;

there is an extra - 15 to offset it am make sure it always havens before the midi task 

![encoder code](assets/Screenshot(23).png)

as I was writing this I realized another problem
if a switch is pressed between polls it will not register
instead of passing it into an array i changed it to call a function

          for (int c = 0; c < NUM_COLS; c++) {
            //turn the row and colom into the sitch number (r1 c1 = sw1)  (r1 c2 =sw2)  (r2 c1 = sw3) ext
            sw_num = 2*(r-1)+c;
            // Check if column is pulled low by the active row
            if (gpio_get(COL_PINS[c]) == 0) {
                sw[sw_num]=127;
                sw_midi_task(sw_num, 127);
            }else{ 
                sw[sw_num]=0;
                sw_midi_task(sw_num, 0);
            }

        } 
    


