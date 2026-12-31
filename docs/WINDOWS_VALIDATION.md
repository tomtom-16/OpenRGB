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

Suivre le [guide VS Code](DEVELOPMENT_WINDOWS_VSCODE.md) pour rediriger `APPDATA` avant le démarrage et passer `--config` vers le dossier du fork. Relever le commit affiché par `--version` dans cet environnement. Utiliser la console de logs d'OpenRGB ou les fichiers sous `.build/windows/appdata/OpenRGB/logs`.

Observer d'abord l'ouverture de l'interface avec `--nodetect` et `--noautoconnect`, puis fermer l'instance. Après accord, retirer `--nodetect` pour la première détection H1. Attendre la fin du scan et consigner le résultat avant de poursuivre H1 ou de passer à un autre cas.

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

## Premier retour sur matériel — phase 3

Observations du propriétaire sur la Release Windows 11 x64, lancée en administrateur, au commit `4dc4cf99`. Le journal confirme la détection de la ROG STRIX B660-F GAMING WIFI et le chargement du profil de démarrage. La session utilisait le dossier de l’installation officielle. Pour les prochains essais, utiliser le dossier dédié indiqué dans le [guide VS Code](DEVELOPMENT_WINDOWS_VSCODE.md#4-lancer-et-déboguer-sans-détection).

- **H2, contrôle du bouton.** Sur la B660-F, « Éditer la zone » reste disponible et réagit comme attendu.
- **L3, passage de Breathing à Direct.** Sur la B660-F, la vue LED ne s’affiche pas en Breathing. Après passage en Direct, les LED apparaissent dans la vue. L’écran MSI et le clavier Logitech affichent aussi leurs LED dans les modes testés par le propriétaire.

Le résultat sur la B660-F correspond au critère de la vue LED, qui exige un mode avec couleur par LED. Ces observations couvrent les étapes ci-dessus. Le relevé du firmware et du mappage physique ainsi que les autres étapes de H2 et L3 restent à exécuter. [Critère de visibilité dans le code](../qt/OpenRGBDevicePage/OpenRGBDevicePage.cpp#L247), [modes Aura](../Controllers/AsusAuraUSBController/AsusAuraUSBController/RGBController_AsusAuraUSB.cpp).

## Robustesse — phase 2.3

Rejouer les cas simulés via **OpenRGB — Compiler et exécuter les régressions** sur le kit Windows x64. Pour P1, le banc Windows utilise des dossiers temporaires, une destination indisponible et un fichier verrouillé qui interdit le remplacement. Il relit le JSON précédent avant de réessayer la sauvegarde. Pour P2, conserver une copie des sources historiques et vérifier le réessai après libération de la destination. [Plan de test](TEST_PLAN.md#phase-23--robustesse).

Contrôler la restauration après redémarrage en Direct, Static et Off, ainsi que l’annulation de l’édition de segments. Procéder séquentiellement. Attendre la fin du chargement ou de la détection et arrêter tout producteur de mises à jour continues avant de passer à une autre opération. Les scénarios de chevauchement restent reportés avec THREAD-001 et THREAD-002. [Rapport 2.3](PHASE_2_3_REPORT.md#analyse-préalable-de-la-concurrence).
