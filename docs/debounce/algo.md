task analysis:
debouncing a button -> problem is when we press a button, we want to detect button press once, but with mechanical button, it will detect multiple button presses
states:
button press(0)
button released(1)

STEP1: INITIALISE CURRENT_STATE = 0, THRESHOLD = 2000, DEBOUNCE_COUNT = 0, BUTTON_PRESS_FLAG = 0
STEP2: INPUT BUTTON_STATE FROM BUTTON GPIO
STEP3: IF BUTTON_STATE == CURRENT_STATE # stable state detected
       THEN
        IF DEBOUNCE_COUNT < THRESHOLD
        THEN
         DEBOUNCE_COUNT = DEBOUNCE_COUNT + 1

        IF DEBOUNCE_COUNT == THRESHOLD
        THEN
         IF BUTTON_STATE == 0 AND BUTTON_PRESS_FLAG == 0
         THEN
          BUTTON_PRESS_FLAG = BUTTON_STATE ? 0 : 1
       ELSE
        DEBOUNCE_COUNT = 0
STEP4: SET CURRENT_STATE = BUTTON_STATE
STEP5: GOTO STEP2
        