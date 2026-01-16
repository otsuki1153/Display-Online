#include<SPIFFS.h>
#include<WiFi.h>
#include"functions.h"
#include"variables.h" // minha biblioteca

AsyncWebServer server(80);

const char* ssid = "DisplayOnline";
const char* password = "12345678";

void startAP(){
  WiFi.mode(WIFI_AP);
  WiFi.softAP(ssid, password);

  Serial.print("AP IP: ");
  Serial.println(WiFi.softAPIP());
}

void initSPIFFS(){
    if(!SPIFFS.begin(true)){
        Serial.println("Erro ao mostrar SPIFFS, resete o dispositivo");
        while(1);
    }
}


void setupServer(){
  server.on( "/", HTTP_GET, [](AsyncWebServerRequest *request) {
    request->send(SPIFFS, "/index.html", "text/html; charset=utf-8");
  });

  server.on("/upload", HTTP_POST, [](AsyncWebServerRequest *request){
    request->send(200, "text/plain", "Upload concluído");
  }, [](AsyncWebServerRequest *request, String filename, size_t index, uint8_t *data, size_t len, bool final){

    static File uploadFile;

    if(!SPIFFS.exists("/anim")){
      SPIFFS.mkdir("/anim");
    }

    if(index == 0){
      SPIFFS.remove("/anim/frames.bin");
      uploadFile = SPIFFS.open("/anim/frames.bin", FILE_WRITE);
    }

    if(uploadFile){
      uploadFile.write(data, len);
    }

    if(final){
      if(uploadFile){
        uploadFile.close();
      }
      newAnimationUploaded = true;
      Serial.println("Upload Finalizado!!");
    }
  });

  server.begin();
}


// void handleUpload(){

//   HTTPUpload& upload = server.upload();

//   static File uploadFile;

//   if (upload.status == UPLOAD_FILE_START) {
//     SPIFFS.remove("/anim/frames.bin");
//     uploadFile = SPIFFS.open("/anim/frames.bin", FILE_WRITE);
//   } 
//   else if (upload.status == UPLOAD_FILE_WRITE) {
//     if (uploadFile) {
//       uploadFile.write(upload.buf, upload.currentSize);
//     }
//   } 
//   else if (upload.status == UPLOAD_FILE_END) {
//     if (uploadFile) {
//       uploadFile.close();
//     }
//     server.send(200, "text/plain", "Animacao salva com sucesso");
//     Serial.println("Upload finalizado");
//   }

// }