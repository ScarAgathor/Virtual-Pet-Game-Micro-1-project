//PIC CODE:
/*
 * File:   Radar controlled Pet Simulator
 * Author: Edidiong Ekong
 * Created on April 22, 2025, 10:09 AM
 * Group 12
 * Edidiong Ekong
 * Melissa Sanchez
 * Christopher James Johnson
 */

#include <xc.h>
#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>

// CONFIG1
#pragma config FOSC = INTOSC	// Internal oscillator
#pragma config WDTE = OFF   	// Watchdog Timer disabled
#pragma config PWRTE = OFF  	// Power-up Timer disabled
#pragma config MCLRE = ON   	// MCLR pin enabled
#pragma config CP = OFF     	// Code protection disabled
#pragma config CPD = OFF    	// Data code protection disabled
#pragma config BOREN = ON   	// Brown-out Reset enabled
#pragma config CLKOUTEN = OFF   // CLKOUT function disabled
#pragma config IESO = OFF   	// Internal/External Switchover disabled
#pragma config FCMEN = OFF  	// Fail-Safe Clock Monitor disabled

// CONFIG2
#pragma config WRT = OFF    	// Flash Memory Self-Write Protection off
#pragma config PLLEN = OFF  	// 4x PLL disabled
#pragma config STVREN = ON  	// Stack Overflow/Underflow Reset enabled
#pragma config BORV = LO    	// Brown-out Reset Voltage = Low
#pragma config LVP = ON     	// ? Low-Voltage Programming enabled

#define _XTAL_FREQ 4000000  // 4MHz internal oscillator
#define BAUD 9600  //Bits per second transfer rate
#define FOSC 4000000L   //Frequency Oscillator
#define DIVIDER ((int)(FOSC/(16UL * BAUD) -1))  //Should be 25 for 9600/4MhZ
#define NINE_BITS 0
#define SPEED 0x4   	//T Speed
#define RX_PIN TRISC5   //Recieve Pin
#define TX_PIN TRISC4  
#define JOYSTICK_Y_CHANNEL 6   // Y-axis on AN6 (RC2)
#define JOYSTICK_BUTTON_PIN PORTBbits.RB4
#define GAME_OVER_TIMEOUT 10000


// --- ENUMS ---
typedef enum {
	SIGNAL_GAME_START,
	SIGNAL_GAME_PLAYING,
	SIGNAL_GAME_OVER_PLAYER_EXIT,
	PET_IDLE,
	PET_HUNGRY,
	PET_HAPPY,
	PET_SLEEP,
	PET_PLAY,
	PET_ALERT,
	SIGNAL_GAME_OVER_PET_DIED      	 
} SignalType;

typedef enum {
	GAME_START_SCREEN, GAME_PLAYING_SCREEN, GAME_OVER_SCREEN
} GameScreen;

// --- STRUCTS ---
typedef struct {
	uint8_t hunger;
	bool isHungry;
	bool IsHappy;
	bool IsSleeping;
	bool IsPlaying;
	bool IsAlert;
	bool hasBeenHungry;
} Pet;

// --- GLOBALS ---
Pet myPet = {100, false, false, false, false, false};
GameScreen currentGameScreen = GAME_START_SCREEN;
volatile uint16_t joystickMsCounter = 0;
volatile uint16_t hungerMsCounter = 0;
volatile uint16_t happyMsCounter = 0;
volatile uint16_t playMsCounter = 0;
volatile uint16_t alertMsCounter = 0;

bool gameRunning = false;

// --- FORWARD DECLARATIONS ---
void initializeSystem(void);
void usartConfig(void);
void setup_comms(void);
void initADC(void);
uint16_t readADC(uint8_t channel);
void initTimer1(void);
void __interrupt() isr(void);

void sendSignal(SignalType signal);
void putch(char data);
void handleStartScreen(void);
void handleGamePlayScreen(void);
void handleGameOverScreen(void);
void updatePetHunger(void);
void checkIfHungry(void);
void setHappy(void);
void handleJoystickInput(void);
void sendSerialIndex(uint8_t index);
void playPet(void);
void feedPet(void);
void sleepPet(void);
void killPet(void);
void managePlayState(void);
void manageAlertState(void);
void quitGame(void);

void main(void) {
	OSCCON = 0x6A; //4Mhz
	initializeSystem();
	sendSignal(SIGNAL_GAME_START);

	while (1) {
    	switch (currentGameScreen) {
        	case GAME_START_SCREEN:
            	handleStartScreen();
            	break;
        	case GAME_PLAYING_SCREEN:
            	handleGamePlayScreen();           	 
            	break;
        	case GAME_OVER_SCREEN:
            	handleGameOverScreen();
            	break;
    	}
	}
}

void initializeSystem(void) {
	TRISB = 0b11110000; //RB7, 6, 5
	TRISC = 0b00000100; //RC2/AN6    	 
	ANSELB = 0x00;
	ANSELC = 0b00000100;   	 
	ADCON1 = 0b11000000;// Right justified, VDD as Vref
	INTCON  	=   0;  	// purpose of disabling the interrupts.
	OPTION_REG  =   0XC5;  	// set up timer 0, and then timer 1
	T1CON    	=	0XC1;   //TMR 1 Enable
	T1GCON   	=  	0X81;   //81 is without toggle mode A1 is toggle mode  
	OPTION_REGbits.nWPUEN = 0;// Enable weak pull-ups globally
	WPUB = 0x0F;
	usartConfig();
	setup_comms();
	initADC();
	initTimer1();
}

void usartConfig(void){
	APFCON0 = 0x84; //This sets pins RC5 and RC4 as RX & TX on pic16f1829
	TXCKSEL = 1;   
	RXDTSEL = 1;  //makes RC4 & 5 TX & RX for USART (Allows ICSP)
}

void setup_comms(void){
	RX_PIN = 1;
	TX_PIN = 1;
	SPBRG = DIVIDER;
	RCSTA = (NINE_BITS|0x90);
	TXSTA = (SPEED|NINE_BITS|0x20);
	TXEN=1;
	SYNC=0;
	SPEN=1;
	BRGH=1;
}

void initADC(void) {
	ADCON0 = 0b00000001; // ADC ON, default channel 0
	ADCON1 = 0b11000000;
}

uint16_t readADC(uint8_t channel) {
	ADCON0 = 0b00011001;  // ADC ON, Channel 6 (AN6 / RC2)
	__delay_ms(2);
	GO_nDONE = 1;
	while (GO_nDONE);
	return ((uint16_t)ADRESH << 8) | ADRESL;  // Combine result
}

void initTimer1(void) {
	T1CON = 0b00110001;	// Timer1 ON, internal clock (Fosc/4), prescaler 1:8
	TMR1H = 0xFE;
	TMR1L = 0x83;
	PIR1bits.TMR1IF = 0;
	PIE1bits.TMR1IE = 1;
	INTCONbits.PEIE = 1;
	INTCONbits.GIE = 1;
}

void __interrupt() isr(void) {
	if (PIR1bits.TMR1IF) {
    	PIR1bits.TMR1IF = 0;
    	TMR1H = 0xFE;
    	TMR1L = 0x83;
    	joystickMsCounter++;
    	hungerMsCounter++;
    	playMsCounter++;
    	alertMsCounter++;
	}
}

void putch(char data) {
	while (!TXIF);
	TXREG = data;
}

void sendSignal(SignalType signal) {
	switch(signal) {
    	case SIGNAL_GAME_START: printf("GS\n"); break;
    	case SIGNAL_GAME_PLAYING: printf("GP\n"); break;
    	case SIGNAL_GAME_OVER_PLAYER_EXIT: printf("GE\n"); break;
    	case PET_IDLE: printf("PI\n"); break;
    	case PET_HUNGRY: printf("PHU\n"); break;
    	case PET_HAPPY: printf("PHA\n"); break;
    	case PET_SLEEP: printf("PSL\n"); break;
    	case PET_PLAY: printf("PPL\n"); break;
    	case SIGNAL_GAME_OVER_PET_DIED: printf("GD\n"); break;
    	case PET_ALERT: printf("PAL\n"); break;
    	default:
        	break;
	}
}

void handleStartScreen(void) {
	__delay_ms(200);
	if(PORTBbits.RB7 == 0) {
    	__delay_ms(50); // Simple debounce delay
    	if(PORTBbits.RB7 == 0) { // Check again after delay
        	currentGameScreen = GAME_PLAYING_SCREEN;
        	sendSignal(SIGNAL_GAME_PLAYING); // this changes from start screen
        	gameRunning = true;
        	myPet.hunger = 100;
        	myPet.isHungry = false;
        	myPet.IsHappy = false;
        	myPet.IsSleeping = false;
        	myPet.IsPlaying = false;
        	myPet.IsAlert = false;
        	myPet.hasBeenHungry = false;
    	}
	}
}

void handleGamePlayScreen(void) {
	if (joystickMsCounter >= 100) {
    	handleJoystickInput();
    	joystickMsCounter = 0;
	}
	if (hungerMsCounter >= 500) { //1000 = 3s, 1650 = 5s, 500 = 1s
    	updatePetHunger();
    	hungerMsCounter = 0;
	}
	managePlayState();
	manageAlertState();
}

void handleGameOverScreen(void) {
	//restart with RB7
	if (PORTBbits.RB7 == 0) {
    	__delay_ms(50);
    	if (PORTBbits.RB7 == 0) {
        	currentGameScreen = GAME_START_SCREEN;
        	sendSignal(SIGNAL_GAME_START);
        	countdownTimer = 5;
        	gameOverMs = 0;
        	return;
    	}
	}
}

void updatePetHunger(void) {
	if (myPet.hunger > 2) {  // Avoid underflow
    	myPet.hunger -= 3;
	} else {
    	myPet.hunger = 0;  // Clamp to 0
	}    
	checkIfHungry();
	printf("H%d\n", myPet.hunger);
	if(myPet.hunger == 0) {
    	killPet();
    	return;
	}
}

void checkIfHungry(void) {
	if (myPet.hunger < 38) {
    	if (!myPet.isHungry) {
        	myPet.isHungry = true;
        	myPet.hasBeenHungry = true;
        	 
        	myPet.IsHappy = false;
        	sendSignal(PET_HUNGRY);
    	}
	} else if(myPet.hunger >= 38){
    	myPet.isHungry = false;
    	if (myPet.hasBeenHungry && !myPet.IsHappy) {
        	myPet.IsHappy = true;
        	myPet.hasBeenHungry = false;
        	happyMsCounter = 0;
        	sendSignal(PET_HAPPY);
    	}
   	 
    	if (myPet.IsHappy) {
        	setHappy();
    	}   
	}
}

void setHappy(void) {
	happyMsCounter += 3; // Called every second
	if (happyMsCounter >= 5) {
    	myPet.IsHappy = false;
    	sendSignal(PET_IDLE);
	}  	 
}

void handleJoystickInput(void) {
	static char lastDirection = 'C';  // U, D, C
	static bool buttonReleased = true;
	static uint8_t menuIndex = 0;
	const uint8_t MENU_SIZE = 4;  // menu options count
	uint16_t yValue = readADC(JOYSTICK_Y_CHANNEL);

	// Move down
	if (yValue > 800 && lastDirection != 'D') {
    	if (menuIndex < MENU_SIZE - 1) {
        	menuIndex++;
        	sendSerialIndex(menuIndex);  // Send index to Arduino
    	}
    	lastDirection = 'D';
	}

	// Move up
	else if (yValue < 200 && lastDirection != 'U') {
    	if (menuIndex > 0) {
        	menuIndex--;
        	sendSerialIndex(menuIndex);  // Send index to Arduino
    	}
    	lastDirection = 'U';
	}

	// Centered : reset detection
	else if (yValue >= 300 && yValue <= 700) {
    	lastDirection = 'C';
	}
	if (JOYSTICK_BUTTON_PIN == 0 && buttonReleased) {
    	switch(menuIndex) {
        	case 0:
            	playPet();
            	break;
        	case 1:
            	feedPet();
            	break;
        	case 2:
            	sleepPet();
            	break;
        	case 3:
            	quitGame();
            	break;
    	}
    	buttonReleased = false;
	}
    
	if (JOYSTICK_BUTTON_PIN == 1) {
    	buttonReleased = true;
	}
}

void sendSerialIndex(uint8_t index) {
	printf("I%d\n", index);
}

void playPet(void) {
	if(!myPet.IsPlaying) {
    	myPet.IsPlaying = true;
    	sendSignal(PET_PLAY);
    	playMsCounter = 0;
	}
}

void managePlayState(void) {
	if(myPet.IsPlaying) {
    	if(playMsCounter >= 1650) {
        	myPet.IsPlaying = false;
        	sendSignal(PET_IDLE);
    	}
	}
}

void manageAlertState(void) {
	if(myPet.IsAlert) {
    	if(alertMsCounter >= 1650) {
        	myPet.IsAlert = false;
        	sendSignal(PET_IDLE);
    	}
	}
}

void feedPet(void) {
	if (myPet.hunger < 100) {
    	myPet.hunger += 10;
    	if (myPet.hunger > 100) myPet.hunger = 100;
    	printf("H%d\n", myPet.hunger);
	}
}

void sleepPet(void) {
	if(!myPet.IsSleeping) {
    	myPet.IsSleeping = true;
    	sendSignal(PET_SLEEP);
	} else if (myPet.IsSleeping) {
    	myPet.IsSleeping = false;
    	myPet.IsAlert = true;
    	alertMsCounter = 0;
    	sendSignal(PET_ALERT);
	}
}

void quitGame(void) {
	currentGameScreen = GAME_OVER_SCREEN;
	sendSignal(SIGNAL_GAME_OVER_PLAYER_EXIT);
	gameRunning = false;
}

void killPet(void) {
	currentGameScreen = GAME_OVER_SCREEN;
	sendSignal(SIGNAL_GAME_OVER_PET_DIED);
	gameRunning = false;
}
