# Validation de la ROG STRIX B660-F GAMING WIFI sous Windows 11

Consigner le commit, le kit de compilation, la version de Windows, le modèle DMI, le firmware Aura, et l'observé pour chaque cas du [plan de test](TEST_PLAN.md). Les résultats de simulation et les mesures sur la carte doivent figurer dans des relevés distincts.

## Préparer le kit et le banc

1. Compiler et déployer la variante Windows x64 depuis la branche de développement, avec le kit Qt 6.8.3 MSVC 2022 décrit dans [BUILD_WINDOWS.md](BUILD_WINDOWS.md). Relever la version du binaire et le nom du kit dans le compte rendu. Utiliser une installation Windows 11 x64 sans Armoury Crate et sans plugin OpenRGB Effects. Fermer les autres applications susceptibles de contrôler l'éclairage.
2. Préparer trois petits rubans ARGB 5 V de longueur, de nombre de LED et de consommation connus. Faire les branchements hors tension en suivant le manuel. Identifier les prises par leur sérigraphie. Le manuel indique 500 LED cumulées sur les prises adressables et 3 A à 5 V maximum par prise, indépendamment du décompte logiciel. Garder les essais aux bornes et les erreurs injectées sur le banc simulé. [Manuel ASUS, p. 1-14](https://dlcdnets.asus.com/pub/ASUS/mb/LGA1700/ROG%20STRIX%20B660-F%20GAMING%20WIFI/E19230_ROG_STRIX_B660-F_GAMING_WIFI_UM_WEB.pdf#page=28)
3. Relever le modèle avec PowerShell et la présence du périphérique dans le Gestionnaire de périphériques. La signature attendue est `VID_0B05&PID_19AF`. Le détecteur OpenRGB filtre aussi sur la page HID `0xFF72` et l'usage `0x00A1`. Relever les valeurs observées dans les logs de détection. Masquer les numéros de série et les chemins identifiants avant partage. [Détecteur Aura](../Controllers/AsusAuraUSBController/AsusAuraUSBController/AsusAuraUSBControllerDetect.cpp)

```powershell
Get-CimInstance Win32_BaseBoard | Select-Object Manufacturer, Product
Get-PnpDevice -PresentOnly | Where-Object InstanceId -match 'VID_0B05&PID_19AF'
```

## Démarrer avec une configuration isolée

Depuis le dossier contenant l'exécutable déployé, ouvrir `cmd.exe` et lancer les commandes suivantes. Utiliser la console de logs d'OpenRGB ou le journal écrit dans le répertoire de configuration pour collecter les messages si la redirection est vide.

```bat
mkdir "%TEMP%\OpenRGB-b660f-phase2"
OpenRGB.exe --version
OpenRGB.exe --gui --nodetect --noautoconnect --config "%TEMP%\OpenRGB-b660f-phase2" --loglevel 6 -v
OpenRGB.exe --gui --noautoconnect --config "%TEMP%\OpenRGB-b660f-phase2" --loglevel 6 -v
```

Observer d'abord l'ouverture de l'interface sans scan. Fermer cette instance avant le lancement avec scan.

## Exécuter les cas sur la carte

| Cas | Procédure et résultat attendu |
| --- | --- |
| H1, démarrage puis rescan | Relever le résultat d'initialisation HID, le firmware, le mappage effets/Direct et les lignes de topologie. La carte apparaît une seule fois après le démarrage et le rescan. Configurer les trois zones avec les petites tailles réelles. En Direct, appliquer une couleur à une seule zone et relever la prise qui réagit. Répéter pour chaque prise, avec les deux autres éteintes ou réglées sur une couleur de contrôle. |
| H2, sélection et modes | Sur chaque zone ARGB, ouvrir et annuler l'éditeur en Direct, Static puis Off, et répéter au retour en Direct. Vérifier la zone fixe, un segment et « Entire Device ». L'état du bouton correspond aux capacités du périphérique et l'éditeur affiche la zone choisie. Refaire après un changement de périphérique et après un chargement de profil. |
| Q3, durée de vie | Garder un éditeur ouvert et déclencher, si disponible, une mise à jour de la liste de périphériques depuis un contrôleur distant de test ou une fermeture d'application. Vérifier la disparition de l'éditeur et l'absence de gel. Refaire un rescan entre deux ouvertures. Depuis une configuration vierge, répéter le contrôle de fermeture avec le dialogue d'initialisation des zones. Le retrait forcé du contrôleur reste un scénario de simulation. |
| C1, persistance | Sur une configuration vierge, vérifier que les trois zones ARGB sont proposées à l'initialisation. Pour chaque zone, tester annulation, retour à zéro puis retour à la petite taille réelle. Enregistrer une configuration propre, fermer et relancer, puis recommencer après un rescan. Tester une copie isolée d'une ancienne configuration valide et d'un profil correspondant au même contrôleur. Vérifier le nombre de LED des trois zones et les indicateurs de configuration. |
| X1, régression ciblée | Si disponible, utiliser un autre contrôleur connu, dont une zone fixe ou un modèle avec des modes par zone. Tester les mêmes transitions d'interface, le CLI `--list-devices` et un aller-retour avec un client SDK local. Vérifier la liste de périphériques, le mode actif et la sauvegarde du profil. |

Répéter H1 et H2 après un démarrage à froid et une sortie de veille. Pour tout échec, conserver le scénario exact, le temps écoulé, l'attendu et l'observé, ainsi que l'extrait du journal couvrant la détection et le clic. Utiliser le firmware en place et les modes exposés par le pilote.

## Affichage des LED — phase 2.1

Exécuter ces cas après validation du transfert. Utiliser uniquement des tailles compatibles avec les petits rubans préparés. Le bouton principal s’appelle « Toggle LED View » en anglais et « Afficher les LEDs » en français.

| Cas | Procédure et résultat attendu |
| --- | --- |
| L1 | Avec le réglage par défaut désactivé et des LED configurées, ouvrir la page en Direct et cliquer une première fois. Masquer, afficher, enchaîner des clics rapides puis changer de zone dans les deux états. Le bouton est coché lorsque les carrés sont affichés. |
| L2 | Depuis une configuration isolée, tester un périphérique vide si disponible. Sur la B660-F, parcourir une zone vide lorsque d’autres sont peuplées. Ouvrir « Edit Zone », passer une zone de zéro à la taille réelle, la réduire et la rétablir. Redimensionner la fenêtre. La liste de zones et les couleurs affichées suivent les modifications. |
| L3 | Enchaîner Direct, Static, Off et Direct. Charger un profil Static puis un profil Direct. En modes sans couleur par LED, le bouton est indisponible et le cadre masqué. Le retour en Direct restaure une demande active et « Edit Zone » reste utilisable pour les zones configurables. Comparer les couleurs du cadre aux valeurs définies, puis aux rubans en Direct. |
| L4 | Changer de périphérique, masquer la page du premier, basculer le bouton sur le second puis réafficher le premier. Relancer la détection pendant que la vue est active. La nouvelle page reprend la demande à la fin de la détection. Refaire après sortie de veille. |
| L5 | Activer « Afficher les LEDs par défaut », relancer OpenRGB, puis répéter après désactivation. Vérifier le réglage avec un périphérique qui expose au moins une LED en Direct. |
| L6 | Si un périphérique permet un segment matriciel, ajouter puis retirer un segment sans changer le nombre de LED. Vérifier le placement, la couleur et la sélection des carrés après les deux opérations. |

Pour recueillir les événements, reprendre la commande de lancement avec scan et journalisation ci-dessus, puis filtrer les lignes contenant `[LED View]`. Relever la zone, le mode ou type de couleur, les valeurs `requested` et `open`, le nombre `LEDs` et, après modification de topologie, les valeurs `LED slots` et `positioned`. Fournir une capture du bouton et du cadre lors d’un écart. Masquer les identifiants avant partage.

## Robustesse — phase 2.3

Le transfert attend l’accord du propriétaire. Rejouer P1 à P7 sur le kit Windows x64, puis les cas C1, C2, Q2, Q3 et L1 à L6 avant la campagne matérielle. Pour P1, le banc qmake de phase 2 utilise les symboles HID Unix. Reproduire sur Windows les échecs avec des dossiers temporaires, un fichier verrouillé qui interdit le remplacement et une destination indisponible. Relire le JSON déjà présent après chaque échec. Conserver une copie des sources historiques du cas P2 et vérifier le réessai après libération de la destination. [Plan de test](TEST_PLAN.md#phase-23--robustesse).

Contrôler la restauration après redémarrage en Direct, Static et Off, ainsi que l’annulation de l’édition de segments. Les essais qui font volontairement chevaucher chargement de profil, émission de trames et redétection dépendent de la décision sur THREAD-001 et THREAD-002. [Rapport 2.3](PHASE_2_3_REPORT.md#analyse-préalable-de-la-concurrence).
