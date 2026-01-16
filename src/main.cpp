#include <Arduino.h> // Biblioteca nativa
#include<SPIFFS.h>
#include"display.h"
#include"functions.h" // minha biblioteca
#include<variables.h> // minha biblioteca
#include <Wire.h> // Biblioteca nativa
#include <Adafruit_GFX.h> // Biblioteca Externa
#include <Adafruit_SSD1306.h> // Biblioteca Externa

#define FRAME_SIZE 1024
#define FRAME_DELAY 100



File animationFile; // menção para acessar os arquivos do Esp32

uint8_t frameBuffer[FRAME_SIZE]; // variavel com o tamanho do frame(1024)

uint16_t totalFrames = 0;
uint16_t currentFrame = 0;
unsigned long lastFrameTime = 0;
bool start = true;

void setup() {
  Serial.begin(115200); // Serial begin para aparecer o feedback no terminal

  initSPIFFS();
  startAP();
  setupServer();

  displayInit();

  animationFile = SPIFFS.open("/anim/frames.bin", FILE_READ);
  if(!animationFile){
    Serial.println("Arquivo de animação não encontrado, resete o dispositivo");
    while(1);    
  }

  totalFrames = animationFile.size() /  FRAME_SIZE;

  Serial.print("frames detectados: ");
  Serial.println(totalFrames);
}

void reloadAnimation(){
  if(animationFile){
    animationFile.close();
  }

  animationFile = SPIFFS.open("/anim/frames.bin", FILE_READ);

  if(!animationFile){
    Serial.println("Erro ao abrir animação");
    return;
  }

  totalFrames = animationFile.size() / FRAME_SIZE;
  currentFrame = 0;
  Serial.println("Animacao recarregada");

  Serial.print("Frames recarregados: ");
  Serial.println(totalFrames);
}

void loop() {

  static unsigned long uploadTimestamp = 0;

  if(newAnimationUploaded){
    uploadTimestamp = millis();
    newAnimationUploaded = false;
  }

  if(uploadTimestamp > 0 && millis() - uploadTimestamp > 200){
    reloadAnimation();
    uploadTimestamp = 0;
  }

  // Serial.println(animationFile.size());
  if(start){
    displayDrawLogo();
    start = false;
  }
  
  unsigned int now = millis();
  
  if(now - lastFrameTime >= 100){
    lastFrameTime = now;

    animationFile.seek(currentFrame * FRAME_SIZE);
    animationFile.read(frameBuffer, FRAME_SIZE);
      
    displayDrawFrame(frameBuffer);

    currentFrame++;
    if(currentFrame >= totalFrames){
      currentFrame = 0;
    }
  }
}
