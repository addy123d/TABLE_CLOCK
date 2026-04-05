first question, what does my device do?
first draft: device is basically a clock, which consists of four 4 inch 7-segment display. Device right now displays hour(in 24hr format) and minutes

algorithm analysis:
STEP1: INTIALISE PERIPHERALS (UART, I2C, SPI)
STEP2: ADD SETTLING DELAY OF 2S
STEP2: EXECUTE INITIAL SEQUENCE ON DISPLAY   <!--this will check whether all segments of all displays work or not-->
STEP3: SET TIME_NUMBER = 0
STEP4: LOOP: 
         STEP1: IF 1000MS ELAPSED
           THEN
           STEP2: READ STEP2 TO STEP9 EVERY 1000MS
           STEP3: READ HOUR DATA FROM DS3231 IN BCD FORMAT
           STEP4: CONVERT BCD HOUR DATA INTO DECIMAL
           STEP5: READ MINUTES DATA FROM DS3231 IN BCD FORMAT
           STEP6: CONVERT BCD MINUTES DATA INTO DECIMAL
           STEP7: COMBINE HOUR AND MINUTES INTO TIME_NUMBER, example time is 18 hour and 30 minutes, make it 1830.
           STEP8: RETURN TIME_NUMBER
           STEP9: RESET TIMER
         STEP10: DISPLAY_HANDLER(TIME_NUMBER)
         GOTO LOOP  
