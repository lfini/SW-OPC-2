#ifndef config_h
#define config_h

//#define DEBUG       // commentare per disabilitare modo debug


#define P1_DIRECTION_PIN 6    // asse Y
#define P1_PULSE_PIN 3        // asse Y

#define P2_DIRECTION_PIN 7    // asse Z
#define P2_PULSE_PIN 4        // asse Z

#define P3_DIRECTION_PIN 5    // asse X
#define P3_PULSE_PIN 2        // asse X

#define P4_DIRECTION_PIN 13   // asse A
#define P4_PULSE_PIN 12       // asse A


#define P1_LIMIT_SWITCH_PIN 14
#define P2_LIMIT_SWITCH_PIN 15
#define P3_LIMIT_SWITCH_PIN 16
#define P4_LIMIT_SWITCH_PIN 17

//                            // Pin per relé
#define ATTUATORE_1_PIN     40   //  Attiva magnete 1
#define ATTUATORE_2_PIN     42   //  Attiva magnete 2
#define ATTUATORE_3_PIN     44   //  Attiva magnete 3
#define ATTUATORE_4_PIN     46   //  Attiva magnete 4

#define ENABLE_PIN  8         // Pin abilitazione motori

//  Valori default per microstepping 1/4
#define DEFAULT_MAX_POSITION 54000  // Angolo massimo (step: corrisponde a 270°)
#define DEFAULT_MAX_SPEED     1400  // Velocità max (step/sec: corrisponde a 9°/sec)
#define DEFAULT_ACCELERATION   300  // Accelerazione (step/sec^2)

/*  Valori di default per NO microstepping
#define DEFAULT_MAX_POSITION 13500  // Angolo massimo (step: corrisponde a 270°)
#define DEFAULT_MAX_SPEED      450  // Velocità max (step/sec: corrisponde a 9°/sec)
#define DEFAULT_ACCELERATION    60  // Accelerazione (sep/sec^2)
*/

//                  codici di errore
#define SUCCESS  '0'    // successo     
#define WRONG_ID '1'    // Errore numero petalo
#define NO_EXE   '2'    // Comando non eseguibile (motore in moto)
#define LIMIT    '3'    // Comando "g" non eseguibile (intervento limite)
#define ILL_CMD  '4'    // Comando non riconosciuto
#define MANUAL   '5'    // Comando illegale in modo manuale
#define DISABLED '6'    // Driver motori disabilitato
#define UNEXP    '7'    // Risposta inattesa.

#define DEBOUNCE_TIME   200   // in millisec
#endif
