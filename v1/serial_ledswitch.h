#ifndef _serial_ledswitch_h_
#define _serial_ledswitch_h_

struct ledsw {
  int pin_ser;
  int pin_srclk;
  int pin_rclk;
  volatile unsigned int data;

  private:
  
  public:
    
};

#endif

