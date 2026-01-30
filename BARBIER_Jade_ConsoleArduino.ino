/*-------------------------------------------------------------------------*\
PROJET ARDUINO CONSOLE DE JEU AVEC JEU D'ARCADE INTEGRE

Matériel : 
- Carte Arduino UNO
- Ecran TFT 1,8 pouces
- Joystick
- 2 boutons poussoirs
- un piezo buzzer

Réalisé par MoggleJ le 12 mai 2020
En cours de révision depuis le 13 janvier 2024


Liste pins : 

Ecran : 
LED -> 3,3 V
SCK -> 13
SDA (data)-> 11
AD -> 9
RST -> 8 si pas assez de pin, mettre -1 et brancher sur rst arduino
GND, VCC (5V)

Joystick : 
SW -> 2
URX -> A1
URY -> A0
GND, VCC (5V)

Bouton A :
Pin -> 7
GND (10 KOhm resistance), VCC (5V)

Bouton B :
Pin -> 6
GND (10 KOhm resistance), VCC (5V)

Piezo buzzer :
Pin -> 4
GND

\*------------------------------------------------------------------------*/


//Librairies
#include <Joystick.h>
#include <Adafruit_GFX.h>     // Core graphics
#include <Adafruit_ST7735.h>  // Hardware pour ST7735
#include <SPI.h>
#include <Wire.h>

//Pin importantes
//écran
const int TFT_CS = 10;
const int TFT_RST = 8;
const int TFT_DC = 9;
//Joystick
const int JS_x = A1;
const int JS_y = A0;
const int JS_btn = 2;
//Boutons
const int A_btn = 7;
const int B_btn = 6;
//Piezo buzzer
const int piezo_bzr = 4;

//Création tft, joystick
Adafruit_ST7735 tft = Adafruit_ST7735(TFT_CS, TFT_DC, TFT_RST);
Joystick joystick(JS_x, JS_y, JS_btn);

//Position initiale du Joystick
int JS_value[2] = { 0, 0 };
int xMap;
int yMap;

//Enregistrement des couleurs
#define BLACK 0x0000
#define BLUE 0x001F
#define RED 0xF800
#define GREEN 0x07E0
#define CYAN 0x07FF
#define MAGENTA 0xF81F
#define YELLOW 0xFFA0
#define WHITE 0xFFFF
#define GREY 0x7C92
#define DBLUE 0x008D
int Colors[] = { BLACK, BLUE, RED, GREEN, CYAN, MAGENTA, YELLOW, WHITE, GREY, DBLUE };
//----------------------------------------

//Paramètres du jeu

//Vitesse de la chute d'objet
int vitesse = 3;

//Position d'objets qui tombent
//Les objets 1 à 6 sont des carrés, 7 et 8 sont des cercle et 9 et 10 sont des triangle
long x1, x2, x3, x4, x5, x6, x7, x8, x9, x10;                                                     //abscisses des coins supérieurs gauches des carrés et des milieux supérieurs des autres objets
long y1 = 2, y2 = -5, y3 = 9, y4 = -15, y5 = -3, y6 = 8, y7 = -21, y8 = -26, y9 = -17, y10 = -6;  //ordonnées des coins supérieurs gauches des carrés et des milieux supérieurs des autres objets

long x_objets[10] = { x1, x2, x3, x4, x5, x6, x7, x8, x9, x10 };
long y_objets[10] = { y1, y2, y3, y4, y5, y6, y7, y8, y9, y10 };

//Position du sommet principal du triangle joueur
int x = 63;
int y = 137;


//Compte le nombre d'exécution de la fonction loop
int Compte = 0;
//Compte total du nombre d'exécution de la fonction loop
int CompteTotal = 0;

//Limite de répétition de la fonction loop avant la variation de la position (augmentation de la vitesse). 
//Cette valeur diminue lorsque l'on monte de niveau. Plus elle est faible, plus les objets tombent rapidement
int lim = 10;

//Compte le nombre d'objets détruits
int Score = 0;

//----------------------------------------------

void setup() {

  //pin modes
  pinMode(JS_x, INPUT);
  pinMode(JS_y, INPUT);
  pinMode(JS_btn, INPUT);
  pinMode(A_btn, INPUT);
  pinMode(B_btn, INPUT);
  pinMode(piezo_bzr, OUTPUT);

  //Initialisation de l'écran et du Joystick
  Serial.begin(9600);
  tft.initR(INITR_BLACKTAB);

  //Dessin du fond noir et du contour blanc
  tft.fillScreen(BLACK);
  tft.drawRect(2, 0, 125, 159, WHITE);
  tft.drawRect(3, 1, 125, 159, WHITE);

  //Initialisation du jeu : abscisses des objets
  //Puisqu'il y a une bordure sur les pixels d'abscisses 2 et 3, on les objets ne commencent qu'à 4
  int i;
  for (i = 0; i <= 9; i++) {
    x_objets[i] = random(8, 120);
  }
  Stop();
}

int read_JS() {
  int JS_value[2] = { analogRead(JS_x), analogRead(JS_y) };  //On lit les coordonnées du Joystick
  tft.fillTriangle(x, y, x - 5, y + 9, x + 5, y + 9, BLACK);
  if ((JS_value[0] > 700) && (x <= 118)) {  // droite
    x = x + vitesse;
    delay(10);
  } else if ((JS_value[0] < 400) && (x >= 10)) {  // gauche
    x = x - vitesse;
    delay(10);
  } else if ((JS_value[1] > 700) && (y >= 6)) {  // en haut
    y = y - vitesse;
    delay(10);
  } else if ((JS_value[1] < 400) && (y <= 147)) {  // en bas
    y = y + vitesse;
    delay(10);
  }
}
void Stop() {
  tft.fillScreen(ST77XX_BLACK);
  tft.fillRoundRect(25, 50, 78, 70, 8, ST77XX_WHITE);
  tft.fillTriangle(42, 60, 42, 110, 90, 85, ST77XX_RED);
  while (!(digitalRead(A_btn) == HIGH)) {
    delay(200);
  }
  tft.fillScreen(BLACK);
  tft.drawRect(2, 0, 125, 159, WHITE);
  tft.drawRect(3, 1, 125, 159, WHITE);
}
void GameOver() {
  //Cette fonction définie la condition de fin d'une partie, lorsqu'un objet touche le sol, et affiche "Game over" à l'écran
  int i;
  for (i = 0; i <= 9; i++) {
    if (y_objets[i] == 150) {
      tft.setTextSize(2);
      tft.setTextColor(RED);
      tft.setCursor(10, 50);
      tft.println("Game Over");
      delay(500);
      long y1 = 2, y2 = -5, y3 = 9, y4 = -15, y5 = -3, y6 = 8, y7 = -21, y8 = -26, y9 = -17, y10 = -6;
      long y_objets[10] = { y1, y2, y3, y4, y5, y6, y7, y8, y9, y10 };
      //Réinitiaisation des scores
      Score = 0;
      CompteTotal = 0;
      delay(5000);
      Stop();
      loop();
    }
  }
}

int ColorPicker() {
  //Cette fonction choisi une couleur aléatoire
  int k = rand() % 11;
  return Colors[k];
}
void loop() {
  int ScorePrecedent=Score; //On retient le score précédent. Il est utilisé pour l'actualisation du score
  int position = read_JS();
  if (digitalRead(B_btn) == HIGH) {
    Stop();
  }
  GameOver();

  if (Compte == lim) {  //Si le nombre d'exécution de la boucle est égal au nombre limite, on augmente la position des objets
    //On augmente la position des objets
    int i;
    for (i = 0; i <= 9; i++) {
      //Mise à jour de la position des objets
      y_objets[i] += vitesse; // La limite d'exécution de la fonction loop diminue, la vitesse des objets augmente
    }

    if (CompteTotal >= 1000) {  // Montée au Niveau 
      lim = 5;  
    }
    if (CompteTotal >= 3000) {  // Montée au Niveau 3
      lim = 1;  // La limite de vitesse est atteinte plus rapidement
    }
    Compte = 0;  // Le compte avant un prochain déplacement est remis à zéro
  }

  if (digitalRead(A_btn) == HIGH) {           //Quand le bouton A est préssé
    tft.drawLine(x, y, x, 0, ColorPicker());  //Un rayon multicolore est tiré
    tone(piezo_bzr, 850, 200);
    int i;
    delay(50);
    for (i = 0; i <= 5; i++) {
      if (((x >= x_objets[i]) && (x <= x_objets[i] + 8)) && (y >= y_objets[i])) {  //Si le carré 1 est détruit
        tone(piezo_bzr, 220, 200);
        tft.fillRect(x_objets[i], y_objets[i], 8, 5, BLACK);
        delay(20);
        y_objets[i] = -6;  //
        x_objets[i] = random(8, 120);
        Score++;
      }
    }
    for (i = 5; i <= 7; i++) {
      if (((x >= x_objets[i] - 4) && (x <= x_objets[i] + 4)) && (y >= y_objets[i])) {  // Si le cercle est détruit
        tone(piezo_bzr, 220, 200);
        tft.fillCircle(x_objets[i], y_objets[i], 4, BLACK);
        delay(20);
        y_objets[i] = -6;
        x_objets[i] = random(8, 120);
        Score++;
      }
    }
    for (i = 7; i <= 9; i++) {
      if (((x >= x_objets[i] - 3) && (x <= x_objets[i] + 3)) && (y >= y_objets[i])) {  // Si le triangle est détruit
        tone(piezo_bzr, 220, 200);
        tft.fillTriangle(x_objets[i], y_objets[i], x_objets[i] - 3, y_objets[i] - 3, x_objets[i] + 3, y_objets[i] - 3, BLACK);
        delay(20);
        y_objets[i] = -6;
        x_objets[i] = random(15, 120);
        Score++;
      }
    }
    tft.drawLine(x, y, x, 0, BLACK);  //Un rayon est retiré
  }
  //On retire le score précédent
  tft.setCursor(6, 8);
  tft.setTextColor(BLACK);
  tft.setTextSize(1);
  tft.println(ScorePrecedent);
  // Affichage du score
  tft.setCursor(6, 8);
  tft.setTextColor(WHITE);
  tft.setTextSize(1);
  tft.println(Score);

  //Affichage des objets
  int i;
  for (i = 0; i <= 5; i++) {
    tft.fillRect(x_objets[i], y_objets[i] - vitesse-1, 8, 5, BLACK);
    tft.fillRect(x_objets[i], y_objets[i], 8, 5, WHITE);
  }
  for (i = 5; i <= 7; i++) {
    tft.fillCircle(x_objets[i], y_objets[i] - vitesse - 1, 4, BLACK);
    tft.fillCircle(x_objets[i], y_objets[i], 4, WHITE);
  }
  for (i = 7; i <= 9; i++) {
    tft.fillTriangle(x_objets[i], y_objets[i] - vitesse - 1, x_objets[i] - vitesse-3, y_objets[i] - 3 - vitesse - 1, x_objets[i] + vitesse+3, y_objets[i] - 3 - vitesse - 1, BLACK);
    tft.fillTriangle(x_objets[i], y_objets[i], x_objets[i] - 3, y_objets[i] - 3, x_objets[i] + 3, y_objets[i] - 3, WHITE);
  }

  //Affichage de l'Objet joueur
  tft.fillTriangle(x, y, x - 5, y + 9, x + 5, y + 9, WHITE);
  CompteTotal++;
  Compte++;
  delay(20);

  //On retrace la ligne supérieure
  tft.drawLine(0, 2, 144, 2, WHITE);
  tft.drawLine(0, 1, 144, 1, WHITE);
}
