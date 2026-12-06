# Note de conception - Smart Vest (simulation)

## 1. Objet et périmètre

Cette maquette montre une chaîne minimale de surveillance locale et IoT pour un gilet sportif. Elle utilise les composants virtuels Wokwi et vise l'apprentissage du flux capteur -> décision embarquée -> alerte -> message MQTT.

Le DHT22 représente une valeur de température ambiante ou de surface simulée, pas une mesure corporelle. Le potentiomètre sert d'entrée analogique de test pour illustrer le traitement d'un pouls fictif.

## 2. Architecture

~~~mermaid
flowchart LR
  DHT[DHT22<br/>temperature, humidite] -->|GPIO 15| ESP[ESP32<br/>ADC + seuils + Wi-Fi]
  POT[Potentiometre<br/>pouls simule] -->|GPIO 34 / ADC1| ESP
  ESP -->|GPIO 25 / tone| BUZ[Buzzer<br/>alarme locale]
  ESP -->|Wi-Fi Wokwi-GUEST| MQTT[Broker MQTT public<br/>broker.hivemq.com:1883]
  MQTT --> SUB[Client abonne au topic<br/>wearable/smartvest/.../telemetry]
~~~

## 3. Acquisition et traitement

- L'ADC du potentiomètre est lu en 12 bits (0-4095) sur GPIO 34, une entrée ADC1.
- La valeur est ramenée linéairement à 40-180 bpm pour fournir une commande de test reproductible.
- Le DHT22 est échantillonné toutes les 2 secondes, en cohérence avec sa cadence simulée.
- Une alarme locale est active pour un pouls supérieur à 140 bpm, une température inférieure à 35,0 °C ou supérieure à 38,5 °C.
- Une raison textuelle compacte est incluse dans la mesure MQTT.

Ces seuils sont uniquement des paramètres pédagogiques. Dans un dispositif réel, ils nécessiteraient une spécification et une validation clinique adaptées au sport, au capteur et au porteur.

## 4. Interfaces et câblage

| Fonction | Interface | Broche ESP32 |
|---|---|---|
| DHT22, données | numérique | GPIO 15 |
| Potentiomètre, curseur | analogique ADC1 | GPIO 34 |
| Buzzer, commande de tonalité | sortie numérique/tone | GPIO 25 |
| Alimentation capteurs | 3,3 V | 3V3 |
| Référence commune | masse | GND |

Le choix d'ADC1 évite la contrainte habituelle des entrées ADC2 lorsque le Wi-Fi est actif sur ESP32.

## 5. Émission IoT

L'ESP32 rejoint le point d'accès virtuel Wokwi-GUEST, puis se connecte au broker de test sur le port TCP 1883. À chaque acquisition valide, il publie un objet JSON sur un topic généré pour la session :

    wearable/smartvest/sv-XXXXXX/telemetry

La charge utile comprend un identifiant de démonstration, le pouls simulé, la température, l'humidité, l'état d'alarme, sa cause et le temps de fonctionnement. Le moniteur série affiche le topic et les publications afin de les vérifier ou de s'y abonner avec un client MQTT.

Le broker public est partagé, non chiffré et non destiné à la production. Le projet n'envoie que des valeurs synthétiques. Pour un déploiement réel, utiliser un broker privé, TLS, une authentification, des ACL de topic et une stratégie de rotation des identifiants.

## 6. Scénarios de validation dans Wokwi

1. Démarrer avec le potentiomètre à une position moyenne et le DHT22 à 37 °C : le buzzer reste silencieux.
2. Tourner le potentiomètre au-dessus d'environ 72 % : le code dépasse 140 bpm et commande le buzzer.
3. Régler le DHT22 au-dessus de 38,5 °C : l'alarme TEMP_HIGH apparaît.
4. Régler le DHT22 sous 35 °C : l'alarme TEMP_LOW apparaît.
5. Vérifier dans le moniteur série la connexion MQTT, le topic et le JSON publié.

## 7. Limites et prolongements

Cette maquette n'évalue pas la qualité d'un signal ECG/PPG, les artefacts de mouvement, la précision d'un capteur cutané, la conception d'une antenne textile, le DAS/SAR, l'autonomie énergétique, l'étanchéité ou le confort. Les prolongements naturels sont un capteur biométrique validé, un IMU, un filtrage des mesures, une file locale en cas de coupure réseau et un backend MQTT privé avec tableau de bord.