

#include <stdint.h>

// Våra funktioner från andra program
extern void print(const char*);
extern void print_dec(unsigned int);
extern void display_string(char*);
extern void time2string(char*,int);
extern void tick(int*);
extern int nextprime(int);

// Globala variabler
int mytime = 0x0000;        // första nollan är timmar i tiotal, andra nollan är timmar i ental osv 
int timeoutcount = 0;       // variabel för antal timer-interrupts 
int prime = 1234567;        // starttal för primtalsberäkning
char textstring[32];        // buffert för utskrifter


#define LEDS           ((volatile int*) 0x04000000)
#define DISPLAY_BASE   0x04000050
#define DISPLAY_OFFSET 0x10                         // 0x10 mellan varje display 
#define SWITCH_ADDRESS ((volatile int*) 0x04000010)
#define PUSH_BTN_ADDR  ((volatile int*) 0x040000D0)

// Timer-registers
#define TIMER_CTRL    ((volatile unsigned int*) 0x04000020)  // kontrollregister
#define TIMER_FLAG    ((volatile unsigned int*) 0x04000024)  // flagga 
#define TIMER_PERIOD  ((volatile unsigned int*) 0x04000028)  // periodvärde

/* 0 = LED ON */
static const unsigned char display_values[11] = {
    0b01000000, // 0
    0b01111001, // 1
    0b00100100, // 2
    0b00110000, // 3
    0b00011001, // 4 
    0b00010010, // 5 
    0b00000010, // 6 
    0b01111000, // 7
    0b00000000, // 8
    0b00010000, // 9
    0b01111111  // '.'
};

// Sätt värde på 7-segmentsdisplay
void set_displays(int display_number, int value) { //display number är vilken av platserna där value ska tändas 
    volatile unsigned char* display_address = (volatile unsigned char*)(DISPLAY_BASE + display_number * DISPLAY_OFFSET);
    *display_address = display_values[value]; // till 
}

// Visa tid (mytime) på displayerna
void time_to_displays(int mytime) {   // mytime = 0x125930 → 12:59:30
    int hours   = (mytime >> 16) & 0xFF;    // skiftar till höger 16 bitar och använder de 8(0xFF) lägsta bitarna
    int minutes = (mytime >> 8)  & 0xFF;    // minuter är de 8 mellan bitarna 
    int seconds = mytime & 0xFF;            // sekunder är de 8 lägsta bitarna 

    set_displays(0, seconds & 0xF);         // maskar fram de 4 lägsta av dom 8 bitarna, så de blir entalen av sekundrarna 
    set_displays(1, (seconds >> 4) & 0xF);  // skiftar höger 4 bitar så vi kan använda de till tiotal i sekundrar 

    set_displays(2, minutes & 0xF);
    set_displays(3, (minutes >> 4) & 0xF);

    set_displays(4, hours & 0xF);
    set_displays(5, (hours >> 4) & 0xF);
//Siffrorna 0-5 är displayplatsen  (alltså display_number) när vi anropar set_display
}

void handle_interrupt(unsigned cause) {

    // Nollställ timer-flaggan för att processorn inte ska tro att de fortfarande sker ett interrupt 
    *TIMER_FLAG = 0;            

    // Räkna antal interrupts (varje interrupt = 100ms)
    timeoutcount++;

    if (timeoutcount >= 10) {
        tick(&mytime);             // öka tiden med 1 sek
        time_to_displays(mytime);  //uppdaterar 7-segment display
        timeoutcount = 0;          //återställ räknaren
    }
}

// tillåter interrupt 
void labinit(void) {

    *TIMER_PERIOD = 3000000;  // Ställ in period på 100 ms ( 30 MHz / 10 = 3 000 000 →  100ms)

    *TIMER_CTRL = 0x2;  // reset timer (bit 0010 sätts till1)
    *TIMER_CTRL = 0x5;  // start + enable interrupt 

    // Aktivera interrupts globalt
    extern void enable_interrupt(void);
    enable_interrupt();                    // Aktivera globala interrupts i CPU:n (så att handle_interrupt kan köras)
}

int main(void) {
    labinit();
    while (1) {
        print("Prime: ");
        prime = nextprime(prime);
        print_dec(prime);
        print("\n");
    }
}