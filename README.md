# Smart Vest — simulation Wokwi et dossier SDD

Prototype pédagogique d'un gilet connecté avec ESP32, DHT22, potentiomètre, buzzer et envoi MQTT. La simulation est 100 % logicielle.

Ce dépôt rassemble les deux volets du projet :

- le prototype logiciel simulé dans Wokwi, préparé pour la première partie;
- le dossier de conception système (SDD) correspondant au second sujet PDF, dans `report-sdd/`.

Le SDD décrit une architecture cible plus complète que la simulation : capteurs ECG, respiration, IMU, Bluetooth LE et filtrage/TinyML. Les composants et performances du SDD restent des choix préliminaires; ils ne sont pas validés par la simulation Wokwi.

## Rapport de conception système

- `report-sdd/SDD_Gilet_Connecte_Football.pdf` : rapport final de 11 pages.
- Cas retenu : football à haute intensité; axe d'innovation : filtrage des artefacts et TinyML frugal.

## Fonctions

- Le DHT22 fournit une température et une humidité réglables dans Wokwi.
- Le potentiomètre simule le pouls, converti en 40 à 180 bpm.
- Le buzzer se déclenche si le pouls dépasse 140 bpm ou si la température sort de l'intervalle de démonstration [35,0; 38,5] °C.
- L'ESP32 affiche les mesures dans le moniteur série et les publie en JSON sur MQTT toutes les 2 secondes.
- L'ID de session MQTT aléatoire et le topic exact sont affichés au démarrage.

## Fichiers

- sketch.ino : code Arduino pour ESP32.
- diagram.json : composants, positions et connexions Wokwi.
- libraries.txt : bibliothèques demandées par l'éditeur Wokwi.
- docs/rapport_simulation.md : note de conception, choix et limites.
- data/exemple_payload.json : exemple de message télémétrique.

## Démarrer dans Wokwi

1. Ouvrir un nouveau projet ESP32 : https://wokwi.com/projects/new/esp32
2. Remplacer le contenu de sketch.ino et de diagram.json par les fichiers de ce dossier.
3. Dans Library Manager, ajouter DHT sensor library for ESPx et PubSubClient (ou importer libraries.txt si l'éditeur le permet).
4. Démarrer la simulation avec Start the simulation.
5. Ouvrir le moniteur série à 115200 bauds. Attendre MQTT connecte puis Publie MQTT.
6. Cliquer sur le potentiomètre, puis utiliser les flèches gauche/droite pour l'ajuster (Page précédente/suivante pour un changement plus important). Au-dessus d'environ 72 % de sa course, le pouls dépasse 140 bpm et le buzzer sonne.
7. Cliquer sur le DHT22 pour ouvrir ses réglages. Régler la température à 39 °C pour simuler une température haute, ou à 34 °C pour une température basse. Le buzzer sonne à la prochaine mesure (environ 2 s).
8. Pour observer le flux côté MQTT, copier le topic imprimé dans le moniteur série et s'y abonner avec un client MQTT.

## Connexions

| Composant | Broche composant | ESP32 |
|---|---|---|
| DHT22 | VCC | 3V3 |
| DHT22 | SDA | GPIO 15 |
| DHT22 | GND | GND |
| Potentiomètre | VCC | 3V3 |
| Potentiomètre | SIG | GPIO 34 (ADC1) |
| Potentiomètre | GND | GND |
| Buzzer | 2 (+) | GPIO 25 |
| Buzzer | 1 (-) | GND |

## MQTT

Le prototype utilise broker.hivemq.com:1883 sans compte, pour une démonstration temporaire. Le broker est public, non chiffré et partagé; n'y envoyez aucune donnée personnelle ou médicale. Le topic prend cette forme :

    wearable/smartvest/sv-XXXXXX/telemetry

XXXXXX est généré au démarrage. Les messages sont de la télémétrie de démonstration, par exemple :

    {"device":"sv-ABC123","heart_rate_bpm":122,"temperature_c":37.00,"humidity_pct":55.0,"alarm":false,"reason":"OK","uptime_s":8}

Le broker public sert uniquement aux essais et peut être temporairement indisponible; le circuit et les alarmes locales fonctionnent sans MQTT.

## Contrôle rapide

| Essai | Réglage | Résultat attendu |
|---|---|---|
| État normal | Potentiomètre bas/moyen, DHT22 à 37 °C | Buzzer silencieux, alarm=false |
| Pouls élevé | Potentiomètre au-delà d'environ 72 % | Buzzer actif, HEART_RATE_HIGH |
| Température haute | DHT22 à 39 °C | Buzzer actif, TEMP_HIGH |
| Température basse | DHT22 à 34 °C | Buzzer actif, TEMP_LOW |
| MQTT | Observer le moniteur série | Connexion et publication JSON visibles |

## Versionner et partager

Le dossier est prêt à être versionné dans un dépôt Git dédié. Après création du dépôt GitHub, remplacer <URL_DU_DEPOT> par son URL :

    git init
    git add .
    git commit -m "Initial Smart Vest Wokwi simulation"
    git branch -M main
    git remote add origin <URL_DU_DEPOT>
    git push -u origin main

Pour un dépôt privé, ajouter l'enseignant comme collaborateur dans les paramètres du dépôt.

## Limites du modèle

Le potentiomètre ne mesure pas un rythme cardiaque réel. Le DHT22 mesure la température de l'air simulé; il ne mesure pas la température corporelle. Les seuils ne constituent pas des consignes médicales. La simulation valide le câblage logique, le calcul de démonstration, le buzzer et l'émission MQTT, pas les performances physiologiques, RF, mécaniques ou énergétiques d'un vêtement réel.
