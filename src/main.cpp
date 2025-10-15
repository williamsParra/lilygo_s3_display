#include <Arduino.h>
#include <TFT_eSPI.h>

TFT_eSPI tft = TFT_eSPI();

#define TFT_BL 38

// Pines de los botones del T-Display-S3
const int BTN_LEFT = 0;   // Botón BOOT (izquierdo)
const int BTN_RIGHT = 14; // Botón derecho

// Variables de estado
int dashboardMode = 0;
const int MAX_DASHBOARDS = 3; // Torta, Barras, Tendencia
unsigned long lastDataUpdate = 0;
const unsigned long UPDATE_INTERVAL = 60000; // 1 minuto
bool needsRedraw = true;
int lastCountdownSeconds = -1; // Para detectar cambios en el countdown

// Datos aleatorios para los gráficos
float pieData[4];
float barData[5];
float trendData[20];

// Colores para gráficos
uint16_t chartColors[] = {
  TFT_RED, TFT_BLUE, TFT_GREEN, TFT_YELLOW,
  TFT_ORANGE, TFT_CYAN, TFT_MAGENTA, TFT_PINK
};

// --- PROTOTIPOS DE FUNCIONES ---
void generateRandomData();
void drawPieChartDashboard();
void drawBarChartDashboard();
void drawTrendChartDashboard();
void handleButtons();
void drawHeader(const char* title);
void updateCountdown();
void drawYAxisLabels(int x, int y, int height, int minVal, int maxVal, int steps);

// --- SETUP ---
void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n\n=============================================");
  Serial.println("  Dashboard Interactivo - T-Display-S3");
  Serial.println("  170x320 IPS LCD");
  Serial.println("=============================================\n");
  
  // Configurar botones
  pinMode(BTN_LEFT, INPUT_PULLUP);
  pinMode(BTN_RIGHT, INPUT_PULLUP);
  
  // Apagar retroiluminación primero
  pinMode(TFT_BL, OUTPUT);
  digitalWrite(TFT_BL, LOW);
  delay(500);
  
  // Inicializar pantalla
  tft.init();
  tft.setRotation(1); // Horizontal (320x170)
  
  // Encender retroiluminación
  digitalWrite(TFT_BL, HIGH);
  delay(500);
  
  // Generar datos iniciales
  randomSeed(analogRead(0));
  generateRandomData();
  
  Serial.println("Sistema iniciado. Use BTN_LEFT para cambiar dashboard.");
  Serial.println("Datos se actualizarán cada 1 minuto.\n");
}

void loop() {
  // Manejar botones
  handleButtons();
  
  // Actualizar datos cada minuto
  if (millis() - lastDataUpdate >= UPDATE_INTERVAL) {
    lastDataUpdate = millis();
    generateRandomData();
    needsRedraw = true;
    lastCountdownSeconds = -1; // Resetear para redibujar countdown
    Serial.println("Datos actualizados!");
  }
  
  // Redibujar si es necesario
  if (needsRedraw) {
    needsRedraw = false;
    tft.fillScreen(TFT_BLACK);
    
    switch (dashboardMode) {
      case 0:
        drawPieChartDashboard();
        Serial.println("Dashboard: Gráfico de Torta");
        break;
      case 1:
        drawBarChartDashboard();
        Serial.println("Dashboard: Gráfico de Barras");
        break;
      case 2:
        drawTrendChartDashboard();
        Serial.println("Dashboard: Gráfico de Tendencia");
        break;
    }
  }
  
  // Actualizar el contador regresivo en tiempo real
  updateCountdown();
  
  delay(100); // Actualizar cada 100ms para suavidad
}

// --- ACTUALIZAR CONTADOR REGRESIVO ---
void updateCountdown() {
  unsigned long elapsed = millis() - lastDataUpdate;
  unsigned long remaining = UPDATE_INTERVAL - elapsed;
  int remainingSeconds = remaining / 1000;
  
  // Solo actualizar si el segundo cambió
  if (remainingSeconds != lastCountdownSeconds) {
    lastCountdownSeconds = remainingSeconds;
    
    // Limpiar área del contador (rectángulo negro) - área más amplia
    tft.fillRect(5, 150, 140, 15, TFT_BLACK);
    
    // Dibujar nuevo contador
    tft.setTextColor(TFT_CYAN);
    tft.setTextSize(1);
    tft.setCursor(10, 152);
    tft.print("Actualiz. en: ");
    tft.setTextColor(TFT_YELLOW);
    tft.print(remainingSeconds);
    tft.print("s");
  }
}

// --- MANEJO DE BOTONES ---
void handleButtons() {
  static unsigned long lastButtonPress = 0;
  const unsigned long DEBOUNCE_DELAY = 300;
  
  if (digitalRead(BTN_LEFT) == LOW && (millis() - lastButtonPress > DEBOUNCE_DELAY)) {
    lastButtonPress = millis();
    dashboardMode = (dashboardMode + 1) % MAX_DASHBOARDS;
    needsRedraw = true;
    lastCountdownSeconds = -1; // Forzar redibujado del countdown
    Serial.print("Cambiando a dashboard: ");
    Serial.println(dashboardMode);
  }
}

// --- GENERACIÓN DE DATOS ALEATORIOS ---
void generateRandomData() {
  // Datos para gráfico de torta (4 segmentos)
  float total = 0;
  for (int i = 0; i < 4; i++) {
    pieData[i] = random(10, 100);
    total += pieData[i];
  }
  // Normalizar a porcentajes
  for (int i = 0; i < 4; i++) {
    pieData[i] = (pieData[i] / total) * 100.0;
  }
  
  // Datos para gráfico de barras (5 valores)
  for (int i = 0; i < 5; i++) {
    barData[i] = random(20, 100);
  }
  
  // Datos para gráfico de tendencia (20 puntos)
  for (int i = 0; i < 20; i++) {
    trendData[i] = random(30, 90);
  }
}

// --- ENCABEZADO ---
void drawHeader(const char* title) {
  tft.fillRect(0, 0, 320, 20, TFT_DARKGREY);
  tft.setTextColor(TFT_WHITE);
  tft.setTextSize(1);
  tft.setTextDatum(MC_DATUM);
  tft.drawString(title, 160, 10);
  tft.setTextDatum(TL_DATUM);
}

// --- FUNCIÓN PARA DIBUJAR ETIQUETAS DEL EJE Y ---
void drawYAxisLabels(int x, int y, int height, int minVal, int maxVal, int steps) {
  tft.setTextColor(TFT_WHITE);
  tft.setTextSize(1);
  tft.setTextDatum(MR_DATUM); // Alinear a la derecha
  
  for (int i = 0; i <= steps; i++) {
    int value = minVal + (maxVal - minVal) * i / steps;
    int yPos = y + height - (height * i / steps);
    tft.drawString(String(value), x - 3, yPos);
  }
  
  tft.setTextDatum(TL_DATUM); // Restaurar alineación por defecto
}

// --- DASHBOARD 1: GRÁFICO DE TORTA ---
void drawPieChartDashboard() {
  drawHeader("DASHBOARD - GRAFICO DE TORTA");
  
  int centerX = 100;
  int centerY = 85; // Subido de 95 a 85 para dar más espacio abajo
  int radius = 55;  // Reducido ligeramente de 60 a 55
  
  float startAngle = 0;
  
  // Dibujar segmentos de torta
  for (int i = 0; i < 4; i++) {
    float sweepAngle = (pieData[i] / 100.0) * 360.0;
    
    // Dibujar segmento
    int numTriangles = (int)(sweepAngle / 3) + 1;
    for (int j = 0; j < numTriangles; j++) {
      float angle1 = (startAngle + j * 3) * PI / 180.0;
      float angle2 = (startAngle + (j + 1) * 3) * PI / 180.0;
      
      int x1 = centerX + radius * cos(angle1);
      int y1 = centerY + radius * sin(angle1);
      int x2 = centerX + radius * cos(angle2);
      int y2 = centerY + radius * sin(angle2);
      
      tft.fillTriangle(centerX, centerY, x1, y1, x2, y2, chartColors[i]);
    }
    
    startAngle += sweepAngle;
  }
  
  // Círculo central blanco para efecto "dona"
  tft.fillCircle(centerX, centerY, 20, TFT_BLACK);
  tft.drawCircle(centerX, centerY, 20, TFT_WHITE);
  
  // Leyenda en el lado derecho
  int legendX = 200;
  int legendY = 35;
  const char* labels[] = {"Ventas", "Marketing", "Desarrollo", "Soporte"};
  
  for (int i = 0; i < 4; i++) {
    // Cuadrado de color
    tft.fillRect(legendX, legendY + i * 25, 15, 15, chartColors[i]);
    tft.drawRect(legendX, legendY + i * 25, 15, 15, TFT_WHITE);
    
    // Texto
    tft.setTextColor(TFT_WHITE);
    tft.setTextSize(1);
    tft.setCursor(legendX + 20, legendY + i * 25 + 3);
    tft.print(labels[i]);
    tft.setCursor(legendX + 20, legendY + i * 25 + 12);
    tft.print(pieData[i], 1);
    tft.print("%");
  }
  
  // Botón de ayuda (derecha) - con más espacio del borde inferior
  tft.setCursor(200, 152);
  tft.setTextColor(TFT_GREEN);
  tft.print("BTN_LEFT: Cambiar");
}

// --- DASHBOARD 2: GRÁFICO DE BARRAS ---
void drawBarChartDashboard() {
  drawHeader("DASHBOARD - GRAFICO DE BARRAS");
  
  int graphX = 50;  // Espacio para etiquetas del eje Y
  int graphY = 35;
  int graphWidth = 180; // Reducido de 240 a 180 para dar espacio a la leyenda
  int graphHeight = 100;
  
  // Dibujar etiquetas del eje Y (0, 25, 50, 75, 100)
  drawYAxisLabels(graphX - 5, graphY, graphHeight, 0, 100, 4);
  
  // Dibujar marco del gráfico
  tft.drawRect(graphX, graphY, graphWidth, graphHeight, TFT_WHITE);
  
  // Líneas de cuadrícula horizontales
  for (int i = 1; i < 5; i++) {
    int y = graphY + (graphHeight / 5) * i;
    tft.drawLine(graphX, y, graphX + graphWidth, y, TFT_DARKGREY);
  }
  
  // Dibujar barras
  int barWidth = (graphWidth - 30) / 5;
  int spacing = 2;
  
  for (int i = 0; i < 5; i++) {
    int barHeight = (barData[i] / 100.0) * (graphHeight - 15);
    int barX = graphX + 10 + i * barWidth;
    int barY = graphY + graphHeight - 5 - barHeight;
    
    // Dibujar barra
    tft.fillRect(barX + spacing, barY, barWidth - spacing * 2, barHeight, chartColors[i]);
    tft.drawRect(barX + spacing, barY, barWidth - spacing * 2, barHeight, TFT_WHITE);
    
    // Valor encima de la barra
    tft.setTextColor(TFT_WHITE);
    tft.setTextSize(1);
    tft.setTextDatum(TC_DATUM);
    tft.drawString(String((int)barData[i]), barX + barWidth / 2, barY - 12);
    
    // Etiqueta debajo
    tft.setTextColor(TFT_CYAN);
    tft.drawString(String(i + 1), barX + barWidth / 2, graphY + graphHeight + 5);
  }
  
  tft.setTextDatum(TL_DATUM);
  
  // Leyenda a la derecha - movida más a la izquierda
  int legendX = 235; // Cambiado de 245 a 235
  int legendY = 40;
  const char* barLabels[] = {"Producto A", "Producto B", "Producto C", "Producto D", "Producto E"};
  
  tft.setTextColor(TFT_WHITE);
  tft.setTextSize(1);
  tft.setCursor(legendX, legendY - 10);
  tft.print("Productos:");
  
  for (int i = 0; i < 5; i++) {
    // Círculo de color
    tft.fillCircle(legendX + 5, legendY + i * 16 + 5, 4, chartColors[i]);
    tft.drawCircle(legendX + 5, legendY + i * 16 + 5, 4, TFT_WHITE);
    
    // Nombre del item
    tft.setTextColor(TFT_WHITE);
    tft.setTextSize(1);
    tft.setCursor(legendX + 15, legendY + i * 16 + 1);
    tft.print(barLabels[i]);
  }
  
  // Botón de ayuda (derecha)
  tft.setCursor(200, 152);
  tft.setTextColor(TFT_GREEN);
  tft.print("BTN: Cambiar");
}

// --- DASHBOARD 3: GRÁFICO DE TENDENCIA ---
void drawTrendChartDashboard() {
  drawHeader("DASHBOARD - TENDENCIA TEMPORAL");
  
  int graphX = 40;  // Aumentado de 20 a 40 para dar espacio a las etiquetas del eje Y
  int graphY = 30;
  int graphWidth = 260; // Reducido de 280 a 260 por el espacio del eje Y
  int graphHeight = 95;  // Reducido de 100 a 95 para dar más espacio abajo
  
  // Dibujar etiquetas del eje Y (0, 25, 50, 75, 100)
  drawYAxisLabels(graphX - 5, graphY, graphHeight, 0, 100, 4);
  
  // Dibujar marco del gráfico
  tft.drawRect(graphX, graphY, graphWidth, graphHeight, TFT_WHITE);
  
  // Líneas de cuadrícula
  for (int i = 1; i < 4; i++) {
    int y = graphY + (graphHeight / 4) * i;
    tft.drawLine(graphX, y, graphX + graphWidth, y, TFT_DARKGREY);
  }
  
  for (int i = 1; i < 10; i++) {
    int x = graphX + (graphWidth / 10) * i;
    tft.drawLine(x, graphY, x, graphY + graphHeight, TFT_DARKGREY);
  }
  
  // Dibujar línea de tendencia
  int pointSpacing = graphWidth / 19;
  
  for (int i = 0; i < 19; i++) {
    int x1 = graphX + i * pointSpacing;
    int y1 = graphY + graphHeight - (trendData[i] / 100.0) * graphHeight;
    int x2 = graphX + (i + 1) * pointSpacing;
    int y2 = graphY + graphHeight - (trendData[i + 1] / 100.0) * graphHeight;
    
    // Línea
    tft.drawLine(x1, y1, x2, y2, TFT_CYAN);
    
    // Punto
    tft.fillCircle(x1, y1, 2, TFT_YELLOW);
  }
  
  // Último punto
  int lastX = graphX + 19 * pointSpacing;
  int lastY = graphY + graphHeight - (trendData[19] / 100.0) * graphHeight;
  tft.fillCircle(lastX, lastY, 2, TFT_YELLOW);
  
  // Área bajo la curva (efecto de relleno sutil)
  for (int i = 0; i < 19; i++) {
    int x1 = graphX + i * pointSpacing;
    int y1 = graphY + graphHeight - (trendData[i] / 100.0) * graphHeight;
    int x2 = graphX + (i + 1) * pointSpacing;
    int y2 = graphY + graphHeight - (trendData[i + 1] / 100.0) * graphHeight;
    
    // Líneas verticales para simular relleno
    for (int x = x1; x < x2; x += 2) {
      float ratio = (float)(x - x1) / (x2 - x1);
      int y = y1 + ratio * (y2 - y1);
      tft.drawFastVLine(x, y, graphY + graphHeight - y, tft.color565(0, 100, 150));
    }
  }
  
  // Estadísticas - centradas y distribuidas
  float avg = 0, minVal = trendData[0], maxVal = trendData[0];
  for (int i = 0; i < 20; i++) {
    avg += trendData[i];
    if (trendData[i] < minVal) minVal = trendData[i];
    if (trendData[i] > maxVal) maxVal = trendData[i];
  }
  avg /= 20;
  
  int statsY = 135;
  
  // IZQUIERDA: Promedio
  tft.setTextColor(TFT_WHITE);
  tft.setTextSize(1);
  tft.setCursor(graphX, statsY);
  tft.print("Prom: ");
  tft.setTextColor(TFT_GREEN);
  tft.print(avg, 1);
  
  // CENTRO: Min (centrado en el gráfico)
  int centerX = graphX + (graphWidth / 2);
  tft.setTextColor(TFT_WHITE);
  tft.setTextDatum(MC_DATUM); // Centrar texto
  String minText = "Min: ";
  tft.drawString(minText, centerX - 15, statsY + 4);
  tft.setTextColor(TFT_RED);
  tft.drawString(String((int)minVal), centerX + 15, statsY + 4);
  tft.setTextDatum(TL_DATUM); // Restaurar alineación
  
  // DERECHA: Max (alineado a la derecha del gráfico)
  int rightX = graphX + graphWidth;
  tft.setTextColor(TFT_WHITE);
  tft.setTextDatum(MR_DATUM); // Alinear a la derecha
  String maxText = "Max: " + String((int)maxVal);
  tft.setTextColor(TFT_WHITE);
  tft.drawString("Max: ", rightX - 15, statsY + 4);
  tft.setTextColor(TFT_CYAN);
  tft.drawString(String((int)maxVal), rightX, statsY + 4);
  tft.setTextDatum(TL_DATUM); // Restaurar alineación
  
  tft.setCursor(200, 152);
  tft.setTextColor(TFT_GREEN);
  tft.print("BTN: Cambiar");
}