#include <Adafruit_GFX.h>      // Librería gráfica básica para dibujar texto y figuras
#include <Adafruit_PCD8544.h>  // Librería específica para la pantalla Nokia 5110


// Definición de pines en ESP32
#define RST 15   // Pin Reset de la pantalla
#define CE 2     // Chip Enable o selección de la pantalla
#define DC 4     // Data/Command: indica si se envía un dato o un comando
#define DIN 16   // Entrada de datos de la pantalla (equivale a RX2 en ESP32)
#define CLK 17   // Reloj de comunicación (equivale a TX2 en ESP32)


// Se crea el objeto "display" indicando el orden de los pines:
// CLK, DIN, DC, CE, RST
Adafruit_PCD8544 display = Adafruit_PCD8544(CLK, DIN, DC, CE, RST);



void setup() {
  // Inicia la comunicación con la pantalla
  display.begin();

  // Ajusta el contraste de la pantalla
  // Se puede cambiar si se ve muy tenue o muy oscuro
  display.setContrast(50);


  // Limpia la pantalla antes de escribir
  display.clearDisplay();
  

  // Define el tamaño del texto
  // 1 = normal, 2 = más grande
  display.setTextSize(2);


  // Define el color del texto:
  // BLACK = escribe píxeles negros
  // WHITE = borra o escribe en blanco
  display.setTextColor(BLACK);


  // Coloca el cursor en la posición X=0, Y=0
  // Aquí empieza a escribir "HOLA"
  display.setCursor(0, 0);
  display.println("HOLA");

  // Mueve el cursor a otra posición de la pantalla
  // X=24, Y=24 para escribir "MUNDO" más abajo
  display.setCursor(24, 24);
  display.println("MUNDO");

  // Envía todo lo escrito a la pantalla para que se muestre
  display.display();
}

void loop() {
  
}