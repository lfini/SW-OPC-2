#ifndef switches_h
#define switches_h

class LimitSwitch {   // Stato limit switch (con debounce)
  private:
    int mypin;
    int p_value;
    unsigned long next_update;

  public:
    LimitSwitch();
    LimitSwitch(int pin);
    int value;
    void reset();
    void update();
};

#endif switches_h
