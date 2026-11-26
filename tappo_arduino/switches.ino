#include "switches.h"

/*
   supporto per il controllo dei microswitch di fine-corsa

   Nota: il debouncing richiede che il metodo update() della classe
         venga chiamato ad ogni giro del loop, la temporizzazione
         è implementata all'interno della classe
*/

// class LimitSwitch:  stato di un microswitch di fine-corsa con "debouncing"
LimitSwitch::LimitSwitch() {
  mypin = 0;
  p_value = 0;
  value = 0;
  next_update = 0;
};

LimitSwitch::LimitSwitch(int pin) {
  mypin = pin;
  reset();
};

void LimitSwitch::reset() {
  p_value = 0;
  value = 0;
  next_update = 0;
};

void LimitSwitch::update() {
  unsigned long now = millis();
  if(now >= next_update) {
    next_update = now+DEBOUNCE_TIME;
    int val = digitalRead(mypin);
    if(val == p_value)
      value = val;
    else
      p_value = val;
  };
}

