#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>

// ======= CONFIG RÁPIDA =======
#define LED_PIN     2
#define ENCODER_A  25
#define ENCODER_B  33
#define OUTPUT_MODE 1        // 0 = CSV, 1 = BINARIO

static constexpr float    PULSOS_POR_VUELTA = 2352.0f; // ajusta si aplica
static constexpr uint32_t IMU_US = 2000;               // 500 Hz (2000 us)
static constexpr uint32_t BAUD  = 230400;

// ======= GLOBALES =======
Adafruit_MPU6050 mpu;
volatile long contadorPulsos = 0;
hw_timer_t* timer = nullptr;
volatile SemaphoreHandle_t timerSemaphore = nullptr;
static uint32_t last_t_us = 0;

// ======= ISRs =======
void IRAM_ATTR isrA_bajada(){ int b=digitalRead(ENCODER_B); if(b) contadorPulsos++; else contadorPulsos--; }
void IRAM_ATTR isrB_bajada(){ int a=digitalRead(ENCODER_A); if(!a) contadorPulsos++; else contadorPulsos--; }
void IRAM_ATTR onTimer(){
  BaseType_t hp=pdFALSE;
  xSemaphoreGiveFromISR(timerSemaphore,&hp);
  if(hp) portYIELD_FROM_ISR();
  digitalWrite(LED_PIN,!digitalRead(LED_PIN));
}

// ======= SETUP =======
void setup(){
  pinMode(LED_PIN,OUTPUT); digitalWrite(LED_PIN,LOW);
  Serial.begin(BAUD); while(!Serial){}

  Wire.begin();
  if(!mpu.begin()){ while(1){ delay(1000); } }
  mpu.setSampleRateDivisor(0x07);
  mpu.setAccelerometerRange(MPU6050_RANGE_2_G);
  mpu.setGyroRange(MPU6050_RANGE_250_DEG);

  pinMode(ENCODER_A,INPUT_PULLUP);
  pinMode(ENCODER_B,INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(ENCODER_A),isrA_bajada,FALLING);
  attachInterrupt(digitalPinToInterrupt(ENCODER_B),isrB_bajada,FALLING);

  timerSemaphore = xSemaphoreCreateBinary();
  timer = timerBegin(0,80,true);                 // 80MHz/80 = 1 MHz
  timerAttachInterrupt(timer,&onTimer,true);
  timerAlarmWrite(timer,IMU_US,true);
  timerAlarmEnable(timer);

  last_t_us = micros();
  if(OUTPUT_MODE==0) Serial.println(F("t_us,ax,ay,az,gx,gy,gz,tempC,rad_s,enc_d"));
}

// ======= LOOP =======
void loop(){
  if(xSemaphoreTake(timerSemaphore,0)==pdTRUE){
    sensors_event_t a,g,temp; mpu.getEvent(&a,&g,&temp);

    uint32_t t_us_now = (uint32_t)micros();
    uint32_t dt_us    = t_us_now - last_t_us;
    last_t_us = t_us_now;

    long enc_d; noInterrupts(); enc_d = contadorPulsos; contadorPulsos = 0; interrupts();

    float dt_s  = dt_us ? dt_us*1e-6f : IMU_US*1e-6f;
    float rev   = PULSOS_POR_VUELTA ? (enc_d / PULSOS_POR_VUELTA) : 0.0f;
    float rad_s = dt_s ? (rev * 2.0f * PI / dt_s) : 0.0f;

    float ax=a.acceleration.x, ay=a.acceleration.y, az=a.acceleration.z;
    float gx=g.gyro.x,        gy=g.gyro.y,        gz=g.gyro.z;
    float tempC=temp.temperature;

    if(OUTPUT_MODE==0){
      Serial.print(t_us_now);Serial.print(',');
      Serial.print(ax,6);Serial.print(',');Serial.print(ay,6);Serial.print(',');Serial.print(az,6);Serial.print(',');
      Serial.print(gx,6);Serial.print(',');Serial.print(gy,6);Serial.print(',');Serial.print(gz,6);Serial.print(',');
      Serial.print(tempC,2);Serial.print(',');Serial.print(rad_s,6);Serial.print(',');
      Serial.println((int32_t)enc_d);
    }else{
      uint8_t sync[2]={0x55,0xAA}; Serial.write(sync,2);
      Serial.write((uint8_t*)&t_us_now,4);
      Serial.write((uint8_t*)&ax,4);  Serial.write((uint8_t*)&ay,4);  Serial.write((uint8_t*)&az,4);
      Serial.write((uint8_t*)&gx,4);  Serial.write((uint8_t*)&gy,4);  Serial.write((uint8_t*)&gz,4);
      Serial.write((uint8_t*)&tempC,4); Serial.write((uint8_t*)&rad_s,4);
      int32_t enc_i32=(int32_t)enc_d; Serial.write((uint8_t*)&enc_i32,4);
    }
  }
}
