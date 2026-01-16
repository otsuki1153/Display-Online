#include"display.h"
#include"defines.h"

#include<Wire.h>
#include<Adafruit_SSD1306.h>


Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

void displayInit(){ // função para configuração inicial do display
    Wire.begin(); // inicia a comunicação do Esp32 com o display (dispositivo com protocolo I2C)
    if(!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)){ //inicia e configura informações para alocação de ram
        Serial.println("Erro na configuração do display, resete o dispositivo"); // caso dê erro na configuração escreve e entra em um loop infinito
        while(1);
    }


    display.clearDisplay(); // caso de tudo certo limpa o display
    display.display(); // e atualiza o display
}

void displayDrawFrame(const uint8_t* buffer){ // função para desenhar um frame bitmap por meio de um buffer (buffer = uma matriz com valores que representam cada cor de uma tela)
    display.clearDisplay(); //limpa o display
    display.drawBitmap(0,0,buffer,128,64,SSD1306_WHITE);//desenha a imagem do bitmap (bitmap = mapa de bit = matriz com cada elemento contendo um valor de 1 bit "0 e 1")
    display.display(); // atualiza o display
}

void displayDrawLogo(){ // função para desenhar a minha introdução apenas uma vez quando ligada
    // display.display();
    // delay(2000);
    display.clearDisplay(); // limpa o display
    display.setTextColor(WHITE); // coloca a cor do texto como branco
    display.setTextSize(1); // coloca o tamanho do texto como 1
    display.setCursor(16, 32); // coloca o cursor(local inicial do texto) na coordenada 16 no eixo x e 32 no eixo y
    display.drawLine(0, 0, 128, 0, SSD1306_WHITE); // desenha uma linha na coordenada 0 até a 128 no eixo x na altura do eixo y 0
    display.drawLine(0, 63, 128, 63, SSD1306_WHITE); // desenha uma linha na coordenada 0 até a 128 no eixo x na altura do eixo y 63
    display.print("Henryy Apresenta"); // escreve (Henryy Apresenta) no local onde está o cursor
    display.display(); // atualiza o display
    delay(5000); // espera 5 segundos
}