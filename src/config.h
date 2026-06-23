#pragma once
#include <Arduino.h>

// ============================================================
//  CONFIGURATION ROBOT MINI-SUMO — TECHNOBOT 2026
// ============================================================

// ------------------------------------------------------------
//  BROCHES MOTEURS
// ------------------------------------------------------------
#define MOTEUR_G_PWM   6   // PWM vitesse moteur gauche
#define MOTEUR_G_H1    5   // direction moteur gauche (H1)
#define MOTEUR_G_H2    7   // direction moteur gauche (H2)

#define MOTEUR_D_PWM   3   // PWM vitesse moteur droit
#define MOTEUR_D_H1    2   // direction moteur droit  (H1)
#define MOTEUR_D_H2    4   // direction moteur droit  (H2)

// ------------------------------------------------------------
//  BROCHES CAPTEURS IR ADVERSAIRE (sorties digitales)
// ------------------------------------------------------------
#define IR_AVANT        A5
#define IR_AVANT_DROITE A1
#define IR_AVANT_GAUCHE A3
#define IR_GAUCHE       A4
#define IR_DROITE       10

// ------------------------------------------------------------
//  BROCHES CAPTEURS DE SOL
//  Deux capteurs QTR-A (sortie analogique -> analogRead)
//  SOL_GAUCHE : A6 (broche analogique uniquement sur Nano)
//  SOL_DROITE : A7 (broche analogique uniquement sur Nano)
// ------------------------------------------------------------
#define SOL_GAUCHE  A6
#define SOL_DROITE  A7

// ------------------------------------------------------------
//  BROCHE LED DIAGNOSTIC
// ------------------------------------------------------------
#define LED_ADVERSAIRE  9

// ------------------------------------------------------------
//  BROCHE SWITCH MODE
// ------------------------------------------------------------
#define SWITCH_MODE     A2  // LOW = mode test, HIGH = mode combat

// ------------------------------------------------------------
//  SEUIL CAPTEURS DE SOL (deux QTR-A analogiques)
//  Convention QTR-A (lecture via QTRSensors::read, 0..1023) :
//    valeur BASSE = surface blanche/reflechie = BORD du ring
//    valeur HAUTE = surface noire             = interieur du ring
//  -> bord detecte quand la lecture < SEUIL_SOL_BORD
//  A ajuster avec le mode test (SWITCH_MODE = LOW) qui affiche G et D.
// ------------------------------------------------------------
#define SEUIL_SOL_BORD  500

// ------------------------------------------------------------
//  VITESSES MOTEURS (PWM 0-255)
// ------------------------------------------------------------
// Vitesses reduites a 50 % pour limiter le depassement de bord (overshoot)
#define VITESSE_PLEINE   128   // 255 -> 128
#define VITESSE_RAPIDE   100   // 200 -> 100
#define VITESSE_MOYENNE   75   // 150 -> 75
#define VITESSE_LENTE     50   // 100 -> 50
#define VITESSE_ROTATION  50   //  60 -> 30
#define VITESSE_ARRET      0

// ------------------------------------------------------------
//  TIMINGS (millisecondes)
// ------------------------------------------------------------
#define DELAI_DEPART_MS       5000
#define DELAI_RECUL_BORD_MS    250
#define DELAI_PIVOT_BORD_MS    300
#define DELAI_RECUL_COIN_MS    200
#define DELAI_PIVOT_COIN_MS    200
