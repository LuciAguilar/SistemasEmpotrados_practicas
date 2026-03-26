// Pin del LED (conecta el ánodo del LED + resistencia al pin, cátodo a GND):
const int ledPin = 5;

// Parámetros PWM (LEDC)
const int freq = 5000;       // Frecuencia PWM en Hz (5-5000Hz)
const int resolution = 8;    // Resolución en bits (8 bits -> 0..255 , 9 bits -> 0..511)

void setup() { 
  // Inicia la comunicación serial para poder enviar valores desde el monitor serial:
  Serial.begin(115200);

  // Asocia el pin al PWM configurando automáticamente frecuencia y resolución
  ledcAttach(ledPin, freq, resolution);
}

void loop() {
  // Si hay una línea completa disponible:
  if (Serial.available()) { 
    
    String input = Serial.readStringUntil('\n'); // Leer toda la línea enviada
    input.trim(); // Elimina espacios y saltos de línea
    int brillo = input.toInt(); // Convertir a entero
    
    if(brillo >= 0 && brillo <= 255){ // Verifica que el valor esté dentro del rango válido
      ledcWrite(5, brillo); // Cambia el duty cycle del PWM (brillo del LED)
    
      Serial.print("Brillo ajustado a: ");
      Serial.println(brillo);
      
    } else {
      Serial.println("Valores fuera de rango. Usa un numero entre 0 y 255.");
    }
  }
}
