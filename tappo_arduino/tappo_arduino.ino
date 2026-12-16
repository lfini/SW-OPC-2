// Firmware per il controllo dei quattro motori del tappo del telescopio OPC

//******************************************************************
// Comandi definiti per il sistema di controllo (inviati sulla linea seriale)

// Ogni comando è costituito da una stringa compresa fra un carattere '#' (inizio)
// e un carattere ':' (fine comando)

// Ogni comando riceve una risposta costituita da una stringa terminata da '\r\n'
//
// Comandi di interrogazione (NOTA: i valori nelle risposte sono in ordine
//                                  dell'indice di petalo)
//
// Cod. Risposta  Descrizione
// a    a,a,a,a   Accelerazione per i quattro petali (step/s^2)
// b    A/D       Stato aBilitazione motori (A: abilitati, D: disabilitati)
// i    .......   Identificazione (numero di versione del firmware)
// l    s,s,s,s   Stato limit switch (1: chiuso, 0: aperto)
// m    x,x,x,x   Posizione massima per i quattro petali (num. step)
// p    p,p,p,p   Posizione corrente dei 4 petali (num. step)
// r    A/D/T     Modello di driver selezionato. A: A4988, D: DRV8825, T: TMC2130
// s    v,v,v,v   Velocità massima per i quattro petali (step/s)
// v    v,v,v,v   Velocità corrente per i quattro petali (step/s)


// Comandi di impostazione valori (N: numero petalo [1...4]
//
// Cod.  Risposta  Descrizione
// 0n     errcod   Imposta posizione corrente come 0 per petalo n
// Anxxx  errcod   Imposta valore accelerazione per petalo n (step/sec^2)
// Dx     errcod   Imposta tipo driver (x= A: A4988, D: DRV8825, T: TMC2130)
// Mnxxx  errcod   Imposta massima posizione raggiungibile per petalo n (step)
// Snxxx  errcod   Imposta valore velocità massima per petalo n

// Comandi di azione (N: numero petalo [1...4]
//
// Cod.  Risposta  Descrizione
// d      errcod   Disabilita alimentazione motori
// e      errcod   Abilita alimentazione motori
// onxxx  errcod   Muove petalo di xxx passi in direzione "apertura"
// cnxxx  errcod   Muove petalo di xxx passi in direzione "chiusura"
// gnxxx  errcod   Muove petalo a posizione assoluta
// tn     errcod   Rilascia magnete attuatore
// Tn     errcod   Attiva magnete attuatore
// xn     errcod   Stop (interrompe movimento del..) petalo
// X      errcod   Stop tutti i petali

// Codici di risposta:

// 0  Comando eseguito correttamente
//
// 1  Errore numero petalo
// 2  Comando non eseguibile con motore in movimento
// 3  Comando non eseguibile (posiz. < 0 o posiz. > posiz. max)
// 4  Comando non riconosciuto
// 5  Comando non eseguibile in modo manuale
// 6  Driver motori non attivo

#include <AccelStepper.h>
#include "config.h"
#include "switches.h"

#define BUF_LEN 22
#define REPLY_BUF_LEN 100

#define MOTOR_IF_TYPE AccelStepper::DRIVER

#ifdef DEBUG
char *ident = "Tappo OPC v. 3.10 - DEBUG.";
#else
char *ident = "Tappo OPC v. 3.10";
#endif

static char reply_buffer[REPLY_BUF_LEN+1];
static char command_buffer[BUF_LEN+1];

static char driver_model = 'T';     // modello driver di default

bool using_tmc = (driver_model == 'T');

int char_ix = 0;
bool command_ready = false;
bool command_empty = true;

AccelStepper motors[] = {AccelStepper(MOTOR_IF_TYPE, P1_PULSE_PIN, P1_DIRECTION_PIN),
                         AccelStepper(MOTOR_IF_TYPE, P2_PULSE_PIN, P2_DIRECTION_PIN),
                         AccelStepper(MOTOR_IF_TYPE, P3_PULSE_PIN, P3_DIRECTION_PIN),
                         AccelStepper(MOTOR_IF_TYPE, P4_PULSE_PIN, P4_DIRECTION_PIN)};


long max_position[4];

bool manual_on = false;
int cur_selector = 0;

LimitSwitch l_switch[] = {LimitSwitch(P1_LIMIT_SWITCH_PIN),
                          LimitSwitch(P2_LIMIT_SWITCH_PIN),
                          LimitSwitch(P3_LIMIT_SWITCH_PIN),
                          LimitSwitch(P4_LIMIT_SWITCH_PIN)};

int pin_attuatori[4] = {ATTUATORE_1_PIN, ATTUATORE_2_PIN, ATTUATORE_3_PIN, ATTUATORE_4_PIN};

static char* command_list = "XxdeplsvamibcogtrDT0MAS";  // elenco comandi 

void setup() {
  Serial.begin(9600);
  pinMode(P1_LIMIT_SWITCH_PIN, INPUT_PULLUP);
  pinMode(P2_LIMIT_SWITCH_PIN, INPUT_PULLUP);
  pinMode(P3_LIMIT_SWITCH_PIN, INPUT_PULLUP);
  pinMode(P4_LIMIT_SWITCH_PIN, INPUT_PULLUP);
  pinMode(ENABLE_PIN, OUTPUT);

  pinMode(ATTUATORE_1_PIN, OUTPUT);
  pinMode(ATTUATORE_2_PIN, OUTPUT);
  pinMode(ATTUATORE_3_PIN, OUTPUT);
  pinMode(ATTUATORE_4_PIN, OUTPUT);

  digitalWrite(ENABLE_PIN, HIGH);           // disabilita motori
  digitalWrite(ATTUATORE_1_PIN, LOW);
  digitalWrite(ATTUATORE_2_PIN, LOW);
  digitalWrite(ATTUATORE_3_PIN, LOW);
  digitalWrite(ATTUATORE_4_PIN, LOW);

  for(int i=0; i<4; i++) {
    motors[i].setMaxSpeed(DEFAULT_MAX_SPEED);
    motors[i].setAcceleration(DEFAULT_ACCELERATION);
    max_position[i] = DEFAULT_MAX_POSITION;
  };
  ClearCommandBuffer(); 
};

void GetCommand() {               // Chiamata all'interno del loop per ricevere
                                  // caratteri dalla linea seriale e formare il comando

  if(command_ready) return;       // Comando pronto per esecuzione
  while(Serial.available()){
    char next_char = Serial.read();
    if(command_empty) {           // ignora caratteri non compresi fra '!' e ':'
      if(next_char == '!')        // ricevuto carattere inizio comando
        command_empty = false;
    } else {
      if(next_char == ':') {     // ricevuto carattere fine comando
        command_buffer[char_ix] = '\0';   // aggiunge terminatore stringa
        command_ready = true;
      } else {
        command_buffer[char_ix] = next_char;  // accumula caratteri del comando
        if(char_ix < BUF_LEN) char_ix++;
      };
    };
  };
};

void ClearCommandBuffer() {  // prepara la ricezione di un nuovo comando
  char_ix = 0;
  command_ready = false;
  command_empty = true;
};


void ExecCommandInternal() {          // Esecuzione dei comandi
  char cmd = command_buffer[0];       // estrae primo carattere

  if(!strchr(command_list, cmd)) {    // controllo validità comando
    Serial.println(ILL_CMD);
    return;
  };

  switch(cmd) {        // Parte 1: comandi operativi che non richiedono indice petalo

    case 'X': {        // Comando: Stop tutti i petali
      if(digitalRead(ENABLE_PIN) == HIGH) {     // Controllo driver abilitato
        Serial.println(DISABLED);
        return;
      }
      for(int n=0; n<4; n++) motors[n].stop();
      Serial.println(SUCCESS);
      return;
    };
    case 'd': {        // Comando: disabilita motori
      digitalWrite(ENABLE_PIN, HIGH);
      Serial.println(SUCCESS);
      return;
    };
    case 'e': {   // Comando: abilita motori
      digitalWrite(ENABLE_PIN, LOW);
      Serial.println(SUCCESS);
      return;
    };
    case 'p': {      // Comando: legge posizione dei quattro motori
      if(using_tmc) {
        Serial.print(-motors[0].currentPosition()); Serial.print(','); 
        Serial.print(-motors[1].currentPosition()); Serial.print(',');
        Serial.print(-motors[2].currentPosition()); Serial.print(',');
        Serial.println(-motors[3].currentPosition());
      } else {
        Serial.print(motors[0].currentPosition()); Serial.print(','); 
        Serial.print(motors[1].currentPosition()); Serial.print(',');
        Serial.print(motors[2].currentPosition()); Serial.print(',');
        Serial.println(motors[3].currentPosition());
      };
      return;
    };
    case 'l': {     // Comando: legge stato dei quattro finecorsa
      Serial.print(l_switch[0].value); Serial.print(',');
      Serial.print(l_switch[1].value); Serial.print(',');
      Serial.print(l_switch[2].value); Serial.print(',');
      Serial.println(l_switch[3].value);
      return;
    };
    case 'v': {    // Comando: legge velocità dei quattro motori
      if(using_tmc) {
        Serial.print(-motors[0].speed()); Serial.print(','); 
        Serial.print(-motors[1].speed()); Serial.print(',');
        Serial.print(-motors[2].speed()); Serial.print(','); 
        Serial.println(-motors[3].speed());
      } else {
        Serial.print(motors[0].speed()); Serial.print(','); 
        Serial.print(motors[1].speed()); Serial.print(',');
        Serial.print(motors[2].speed()); Serial.print(','); 
        Serial.println(motors[3].speed());
      };
      return;
    };
    case 's': {    // Comando: legge velocità massima dei quattro motori
      Serial.print(motors[0].maxSpeed()); Serial.print(','); 
      Serial.print(motors[1].maxSpeed()); Serial.print(',');
      Serial.print(motors[2].maxSpeed()); Serial.print(','); 
      Serial.println(motors[3].maxSpeed());
      return;
    };
    case 'a': {   // Comando: legge accelerazione dei quattro motori
      Serial.print(motors[0].acceleration()); Serial.print(','); 
      Serial.print(motors[1].acceleration()); Serial.print(',');
      Serial.print(motors[2].acceleration()); Serial.print(','); 
      Serial.println(motors[3].acceleration());
      return;
    };
    case 'm': {   // Comando: legge posizione massima dei quattro motori
      Serial.print(max_position[0]); Serial.print(','); 
      Serial.print(max_position[1]); Serial.print(',');
      Serial.print(max_position[2]); Serial.print(','); 
      Serial.println(max_position[3]);
      return;
    };
    case 'i': {   // Comando: legge stringa di identificazione
      Serial.println(ident);
      return;
    };
    case 'b': {   // Comando: interroga stato abilitazione, A: abilitato, D: disabilitato
      if(digitalRead(ENABLE_PIN) == LOW)
        Serial.println('A');
      else
        Serial.println('D');
      return;
    };
    case 'r': {  // Comando: interroga tipo di driver impostato
      Serial.println(driver_model);
      return;
    };
    case 'D': {  // Comando: imposta tipo di driver
      if(!strchr("ADT", command_buffer[1])) {    // controllo validità comando
        Serial.println(ILL_TYPE);
        return;
      };
      driver_model = command_buffer[1];
      using_tmc = (driver_model == 'T');
      Serial.println(SUCCESS);
      return;
    };
  };
                     // parte 2: comandi che richiedono indice di petalo

  int n_petal = command_buffer[1]-'1';    // Converte in intero indice del petalo
  if(n_petal < 0 || n_petal > 3) {        // Controllo indice petalo
    Serial.println(WRONG_ID);
    return;
  };

  switch(cmd) {
    long value;
    int errcod;
    case 'x': {       // Comando: stop motore petalo N
      if(digitalRead(ENABLE_PIN) == HIGH) {     // Controllo driver abilitato
        Serial.println(DISABLED);
        return;
      }
      motors[n_petal].stop();
      Serial.println(SUCCESS);
      return;
    };
    case 'c': {      // Comando: inizia movimento in direzione chiusura
      if(digitalRead(ENABLE_PIN) == HIGH) {     // Controllo driver abilitato
        Serial.println(DISABLED);
        return;
      }
      if(motors[n_petal].isRunning()) {
        Serial.println(NO_EXE);
        return;
      }
      if(using_tmc) 
        value = atol(command_buffer+2);  // converte in intero valore spostamento
      else
        value = -atol(command_buffer+2);  // converte in intero valore spostamento
      motors[n_petal].move(value);
      Serial.println(SUCCESS);
      return;
    };
    case 'o': {       // Comando: inizia movimento in direzione apertura
      if(digitalRead(ENABLE_PIN) == HIGH) {     // Controllo driver abilitato
        Serial.println(DISABLED);
        return;
      }
      if(motors[n_petal].isRunning()) {
        Serial.println(NO_EXE);
        return;
      }
      if(using_tmc) 
        value = -atol(command_buffer+2);  // converte in intero valore spostamento
      else
        value = atol(command_buffer+2);  // converte in intero valore spostamento
      motors[n_petal].move(value);
      Serial.println(SUCCESS);
      return;
    };
    case 'g': {        // Comando: vai a posizione data
      if(digitalRead(ENABLE_PIN) == HIGH) {     // Controllo driver abilitato
        Serial.println(DISABLED);
        return;
      }
      if(motors[n_petal].isRunning()) {
        Serial.println(NO_EXE);
        return;
      }
      value = atol(command_buffer+2);    // converte in intero valore posizione
      if(value < 0 || value > max_position[n_petal]) {
        Serial.println(LIMIT);
        return;
      };
      if(using_tmc)
        value = -value;
      motors[n_petal].moveTo(value);
      Serial.println(SUCCESS);
      return;
    };
    case 't': {        // Comando: Rilascia magnete attuatore
      digitalWrite(pin_attuatori[n_petal], LOW);
      Serial.println(SUCCESS);
      return;
    };
    case 'T': {        // Comando: Attiva magnete attuatore
      digitalWrite(pin_attuatori[n_petal], HIGH);
      Serial.println(SUCCESS);
      return;
    };
    case '0': {    // Comando: imposta posizione zero (chiuso)
      motors[n_petal].setCurrentPosition(0);
      Serial.println(SUCCESS);
      return;
    };
    case 'M': {   // Comando: imposta valore massimo posizione
      value = atol(command_buffer+2);
      max_position[n_petal] = value;
      Serial.println(SUCCESS);
     return;
    };
    case 'A': {   // Comando: imposta valore massimo accelerazione
      float accel = atof(command_buffer+2);
      motors[n_petal].setAcceleration(accel);
      Serial.println(SUCCESS);
      return;
    };
    case 'S': {   // Comando: imposta valore massimo velocità
      float speedmax = atof(command_buffer+2);
      motors[n_petal].setMaxSpeed(speedmax);
      Serial.println(SUCCESS);
      return;
    };
  };
  Serial.println(UNEXP);
};

void ExecCommand() {              // Manda in esecuzione il comando dopo aver
  if(command_ready) {             // verificato  che il commando è pronto
    ExecCommandInternal();
    ClearCommandBuffer();      // predispone accettazione del comando successivo
  };
};

void loop() {
  GetCommand();    // aggiorna stato comandi
  ExecCommand();   // verifica esecuzione comandi

  for(int i=0; i<4; i++) l_switch[i].update(); // aggiorna stato limit switch

  if(digitalRead(ENABLE_PIN) == HIGH) return;  // Controllo motori alimentati
 
  for(int i=0; i<4; i++) motors[i].run();      // aggiorna stato motori

};
