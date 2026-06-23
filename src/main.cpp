#include <Arduino.h>

#include "config.h"
#include <QTRSensors.h>

// ============================================================
//  CAPTEURS DE SOL — 2x QTR-A analogiques
//  index 0 = SOL_GAUCHE (A6), index 1 = SOL_DROITE (A7)
// ============================================================
static QTRSensors    qtrSol;
static const uint8_t SolCount = 2;
static uint16_t      solValues[SolCount];

// ============================================================
//  ÉTAT GLOBAL
// ============================================================
static bool    enDepart          = true;
static uint8_t derniereDirection = 1;  // 0=avant 1=droite 2=gauche (1 par défaut : cherche à droite)

// Esquive de bord non-bloquante (machine a etats, pilotee par millis())
enum TypeEsquive  { ESQ_NONE, ESQ_DOUBLE, ESQ_GAUCHE, ESQ_DROITE };
enum PhaseEsquive { PHASE_RECUL, PHASE_PIVOT };
static TypeEsquive  esquive      = ESQ_NONE;
static PhaseEsquive esquivePhase = PHASE_RECUL;
static uint32_t     esquiveDebut = 0;   // millis() du debut de la phase courante

// ============================================================
//  PRIMITIVES MOTEURS
//  Positif = avant, négatif = arrière, 0 = arrêt
// ============================================================
void motorGauche(int vitesse) {
  if (vitesse > 0) {
    analogWrite(MOTEUR_G_PWM, vitesse);
    digitalWrite(MOTEUR_G_H1, HIGH);
    digitalWrite(MOTEUR_G_H2, LOW);
  } else if (vitesse < 0) {
    analogWrite(MOTEUR_G_PWM, -vitesse);
    digitalWrite(MOTEUR_G_H1, LOW);
    digitalWrite(MOTEUR_G_H2, HIGH);
  } else {
    analogWrite(MOTEUR_G_PWM, 0);
    digitalWrite(MOTEUR_G_H1, HIGH);
    digitalWrite(MOTEUR_G_H2, LOW);
  }
}

void motorDroit(int vitesse) {
  if (vitesse > 0) {
    analogWrite(MOTEUR_D_PWM, vitesse);
    digitalWrite(MOTEUR_D_H1, LOW);
    digitalWrite(MOTEUR_D_H2, HIGH);
  } else if (vitesse < 0) {
    analogWrite(MOTEUR_D_PWM, -vitesse);
    digitalWrite(MOTEUR_D_H1, HIGH);
    digitalWrite(MOTEUR_D_H2, LOW);
  } else {
    analogWrite(MOTEUR_D_PWM, 0);
    digitalWrite(MOTEUR_D_H1, LOW);
    digitalWrite(MOTEUR_D_H2, HIGH);
  }
}

// ============================================================
//  MOUVEMENTS
// ============================================================
void avantToute()      { motorGauche(VITESSE_PLEINE);    motorDroit(VITESSE_PLEINE);    }
void avantLent()       { motorGauche(VITESSE_LENTE);     motorDroit(VITESSE_LENTE);     }
void arriereToute()    { motorGauche(-VITESSE_PLEINE);   motorDroit(-VITESSE_PLEINE);   }
void arret()           { motorGauche(VITESSE_ARRET);     motorDroit(VITESSE_ARRET);     }
void pivotDroite()     { motorGauche(VITESSE_ROTATION);  motorDroit(-VITESSE_ROTATION); }
void pivotGauche()     { motorGauche(-VITESSE_ROTATION); motorDroit(VITESSE_ROTATION);  }
void reculCoinGauche() { motorGauche(VITESSE_ARRET);     motorDroit(-VITESSE_PLEINE);   }
void reculCoinDroite() { motorGauche(-VITESSE_PLEINE);   motorDroit(VITESSE_ARRET);     }
void avanceCoinDroite(){ motorGauche(VITESSE_PLEINE);    motorDroit(VITESSE_ARRET);     }
void avanceCoinGauche(){ motorGauche(VITESSE_ARRET);     motorDroit(VITESSE_PLEINE);    }

// ============================================================
//  LECTURES CAPTEURS
//  QTR-A : valeur basse = blanc (bord du ring).
//  bordGauche()/bordDroite() supposent un qtrSol.read(solValues)
//  effectue plus tot dans le cycle courant.
// ============================================================
bool bordGauche()     { return solValues[0] < SEUIL_SOL_BORD; }
bool bordDroite()     { return solValues[1] < SEUIL_SOL_BORD; }
bool irAvant()        { return digitalRead(IR_AVANT);         }
bool irAvantDroite()  { return digitalRead(IR_AVANT_DROITE);  }
bool irAvantGauche()  { return digitalRead(IR_AVANT_GAUCHE);  }
bool irGauche()       { return digitalRead(IR_GAUCHE);        }
bool irDroite()       { return digitalRead(IR_DROITE);        }

// ============================================================
//  SÉQUENCE DÉPART — délai réglementaire 5 s (Art. 5)
// ============================================================
void countdownDepart() {
  delay(DELAI_DEPART_MS);
  enDepart = false;
}

// ============================================================
//  MODE TEST — diagnostic capteurs sans bouger
//  Affiche les valeurs brutes des 2 capteurs de sol + les flags
//  bord calcules + l'etat des capteurs IR (validation au banc).
// ============================================================
void modeTest() {
  arret();
  qtrSol.read(solValues);   // valeurs brutes 0..1023 (bas=blanc, haut=noir)

  digitalWrite(LED_ADVERSAIRE, (irAvant() || irAvantDroite() || irAvantGauche()
                                 || irGauche() || irDroite()) ? HIGH : LOW);

  Serial.print("SOL  G(A6)=");
  Serial.print(solValues[0]);
  Serial.print("  D(A7)=");
  Serial.print(solValues[1]);
  Serial.print("  | bordG=");
  Serial.print(bordGauche());
  Serial.print(" bordD=");
  Serial.print(bordDroite());
  Serial.print("  | IR av=");
  Serial.print(irAvant());
  Serial.print(" avD=");
  Serial.print(irAvantDroite());
  Serial.print(" avG=");
  Serial.print(irAvantGauche());
  Serial.print(" latG=");
  Serial.print(irGauche());
  Serial.print(" latD=");
  Serial.println(irDroite());

  delay(200);
}

// ============================================================
//  MODE COMBAT — gestion des bords
// ============================================================
// Gestion des bords NON-BLOQUANTE (machine a etats).
// Le bord est relu a chaque appel ; tant qu'une esquive est active la
// fonction renvoie true -> modeCombat lui laisse la priorite absolue.
bool gestionBords() {
  qtrSol.read(solValues);
  bool bg = bordGauche();
  bool bd = bordDroite();

  // Un bord visible (re)lance toujours le recul, meme en pleine manoeuvre :
  // c'est ce qui garantit la priorite absolue et un re-test a chaque cycle.
  if (bg || bd) {
    esquive      = (bg && bd) ? ESQ_DOUBLE : (bg ? ESQ_GAUCHE : ESQ_DROITE);
    esquivePhase = PHASE_RECUL;
    esquiveDebut = millis();
  }

  if (esquive == ESQ_NONE) return false;   // aucun bord : place a la recherche adversaire

  uint32_t ecoule = millis() - esquiveDebut;
  uint16_t dRecul = (esquive == ESQ_DOUBLE) ? DELAI_RECUL_BORD_MS : DELAI_RECUL_COIN_MS;
  uint16_t dPivot = (esquive == ESQ_DOUBLE) ? DELAI_PIVOT_BORD_MS : DELAI_PIVOT_COIN_MS;

  if (esquivePhase == PHASE_RECUL) {
    switch (esquive) {
      case ESQ_DOUBLE: arriereToute();    break;
      case ESQ_GAUCHE: reculCoinGauche(); break;
      case ESQ_DROITE: reculCoinDroite(); break;
      default: break;
    }
    if (ecoule >= dRecul) { esquivePhase = PHASE_PIVOT; esquiveDebut = millis(); }
  } else { // PHASE_PIVOT
    switch (esquive) {
      case ESQ_DOUBLE: pivotGauche();      break;
      case ESQ_GAUCHE: avanceCoinDroite(); break;
      case ESQ_DROITE: avanceCoinGauche(); break;
      default: break;
    }
    if (ecoule >= dPivot) { esquive = ESQ_NONE; avantLent(); }
  }

  return true;   // esquive en cours -> priorite absolue, pas de gestionAdversaire
}

// ============================================================
//  MODE COMBAT — recherche et attaque de l'adversaire
// ============================================================
void gestionAdversaire() {
  if (irAvant()) {
    digitalWrite(LED_ADVERSAIRE, HIGH);
    avantToute();
    derniereDirection = 0;
    return;
  }
  if (irAvantDroite() || irDroite()) {
    digitalWrite(LED_ADVERSAIRE, HIGH);
    pivotDroite();
    derniereDirection = 1;
    return;
  }
  if (irAvantGauche() || irGauche()) {
    digitalWrite(LED_ADVERSAIRE, HIGH);
    pivotGauche();
    derniereDirection = 2;
    return;
  }

  // Adversaire perdu : cherche dans la dernière direction connue
  digitalWrite(LED_ADVERSAIRE, LOW);
  switch (derniereDirection) {
    case 0: avantLent();   break;
    case 1: pivotDroite(); break;
    case 2: pivotGauche(); break;
  }
}

// ============================================================
//  MODE COMBAT
// ============================================================
void modeCombat() {
  if (enDepart) { countdownDepart(); return; }

  // PRIORITE ABSOLUE : si un bord est detecte, on le traite et on ne fait
  // rien d'autre ce cycle (pas de recherche adversaire qui re-fonce au bord).
  if (gestionBords()) return;

  gestionAdversaire();
}

// ============================================================
//  ARDUINO
// ============================================================
void setup() {

  Serial.begin(9600);
  Serial.println("=== SUMO ROBOT ===");

  pinMode(MOTEUR_G_PWM, OUTPUT);
  pinMode(MOTEUR_G_H1,  OUTPUT);
  pinMode(MOTEUR_G_H2,  OUTPUT);
  pinMode(MOTEUR_D_PWM, OUTPUT);
  pinMode(MOTEUR_D_H1,  OUTPUT);
  pinMode(MOTEUR_D_H2,  OUTPUT);

  // Capteurs de sol : 2x QTR-A en mode analogique (A6 gauche, A7 droite)
  qtrSol.setTypeAnalog();
  qtrSol.setSensorPins((const uint8_t[]){SOL_GAUCHE, SOL_DROITE}, SolCount);

  pinMode(IR_AVANT,        INPUT);
  pinMode(IR_AVANT_DROITE, INPUT);
  pinMode(IR_AVANT_GAUCHE, INPUT);
  pinMode(IR_GAUCHE,       INPUT);
  pinMode(IR_DROITE,       INPUT);

  pinMode(LED_ADVERSAIRE, OUTPUT);
  pinMode(SWITCH_MODE, INPUT_PULLUP);
}

void loop() {
  if (digitalRead(SWITCH_MODE) == LOW) {
    modeTest();
  } else {
    modeCombat();
  }
}
