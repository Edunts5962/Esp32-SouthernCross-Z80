# Southern Cross Z80 Studio — ESP32-S3

[English](README_EN.md) · [Guide HTML français](docs/Guide_FR.html) · [English HTML guide](docs/Guide_EN.html)

Émulateur autonome du Southern Cross Z80, conçu par Craig Jones en 1992–1993 et présenté dans Silicon Chip en août 1993. Le Z80, les ROM, la RAM et les périphériques sont émulés sur l'ESP32-S3 ; le navigateur est une interface locale de pilotage synchronisée, pas un émulateur externe. Développement assisté par IA et travail humain de conception, intégration et essais matériels.

<!-- southern-cross-gallery:start -->
## Galerie du projet

Photographies de la carte ES3C28P et captures de développement. Cliquez sur une image pour l’agrandir.

[![Accueil et matériel](docs/images/southern-cross/01-hardware.jpg)](docs/images/southern-cross/01-hardware.jpg)<br>**Accueil et matériel**<br>*Photo réelle du TFT*

| | |
| :---: | :---: |
| [![Menu coulissant](docs/images/southern-cross/02-sliding-menu.jpg)](docs/images/southern-cross/02-sliding-menu.jpg)<br>**Menu coulissant**<br>*Photo réelle du TFT* | [![Sélection des ROMs](docs/images/southern-cross/03-rom-selection.jpg)](docs/images/southern-cross/03-rom-selection.jpg)<br>**Sélection des ROMs**<br>*Photo réelle du TFT* |
| [![Moniteur série SCBUG](docs/images/southern-cross/04-serial-monitor.jpg)](docs/images/southern-cross/04-serial-monitor.jpg)<br>**Moniteur série SCBUG**<br>*Photo réelle du TFT* | [![Débogueur Z80](docs/images/southern-cross/05-debugger.jpg)](docs/images/southern-cross/05-debugger.jpg)<br>**Débogueur Z80**<br>*Photo réelle du TFT* |
| [![Matrice LED 8 × 8](docs/images/southern-cross/06-led-matrix.jpg)](docs/images/southern-cross/06-led-matrix.jpg)<br>**Matrice LED 8 × 8**<br>*Photo réelle du TFT* | [![Laboratoire des relais](docs/images/southern-cross/07-relay-lab.jpg)](docs/images/southern-cross/07-relay-lab.jpg)<br>**Laboratoire des relais**<br>*Photo réelle du TFT* |
| [![Afficheur LCD virtuel](docs/images/southern-cross/08-virtual-lcd.jpg)](docs/images/southern-cross/08-virtual-lcd.jpg)<br>**Afficheur LCD virtuel**<br>*Photo réelle du TFT* | [![Éditeur ASM et exemples](docs/images/southern-cross/09-assembler.jpg)](docs/images/southern-cross/09-assembler.jpg)<br>**Éditeur ASM et exemples**<br>*Photo réelle de l’interface Web* |
| [![Academy — leçons guidées](docs/images/southern-cross/10-academy.jpg)](docs/images/southern-cross/10-academy.jpg)<br>**Academy — leçons guidées**<br>*Capture de développement simulée* | [![Gestionnaire SD](docs/images/southern-cross/11-sd-manager.jpg)](docs/images/southern-cross/11-sd-manager.jpg)<br>**Gestionnaire SD**<br>*Capture de développement simulée* |
| [![Horloge RTC — DS1216B](docs/images/southern-cross/12-rtc.jpg)](docs/images/southern-cross/12-rtc.jpg)<br>**Horloge RTC — DS1216B**<br>*Capture de développement simulée* |  |

Les deux petites photos historiques intégrées aux écrans d’accueil et de navigation sont masquées par précaution concernant les droits de redistribution. Les captures de développement ne constituent pas des preuves de tests matériels ; le gestionnaire SD est illustré par une capture antérieure. Voir [les notices de tiers](THIRD_PARTY_NOTICES.md).
<!-- southern-cross-gallery:end -->

## Un projet de passionné, assisté par intelligence artificielle

Southern Cross Z80 Studio est un projet indépendant de rétro-informatique développé avec l’aide de l’intelligence artificielle, guidée par un passionné d’électronique et de cartes de développement à microprocesseur anciennes. Sa contribution humaine comprend la définition du cahier des charges, les choix fonctionnels et ergonomiques, l’intégration, les essais sur la carte ESP32-S3 réelle et les améliorations successives. L’IA a contribué à la génération du code, à son implémentation et à la résolution de problèmes. Le projet associe l’expérience de programmation du Southern Cross original aux outils embarqués modernes, sans revendiquer la paternité de la machine historique ni de ses ROM.

## Conçu pour Arduino IDE

Le firmware ESP32 est organisé sous la forme d’un projet Arduino C/C++ classique, avec ses fichiers sources et en-têtes associés. Ouvrir directement `Firmware/SouthernCross/SouthernCross.ino` dans Arduino IDE 2.x, installer le cœur Arduino ESP32 (3.3.10 est la version de référence) et les bibliothèques nécessaires, puis sélectionner la carte et les paramètres mémoire décrits dans le guide. Aucun projet ESP-IDF séparé ni configuration PlatformIO n’est nécessaire. La compilation et la validation matérielle du paquet public restent à effectuer, conformément aux notes de validation.

## Fonctionnalités
- Clavier hexadécimal, six afficheurs sept segments, quatre styles historiques de carte, menus tactiles contextuel et général.
- Moniteurs SCM 1.21, 1.4, 1.5, 1.6, 1.7, 1.8, 1.8-ACIA et SCNEO 1.0 ; sélection et comparaison des ROM.
- Moniteur série SCBUG, commandes historiques et exercices guidés.
- Éditeur ASM, assembleur, désassembleur, débogueur, pas à pas logiciel, points d'arrêt, registres, flags et mémoire.
- Academy, exemples intégrés, explorateur SD, importation et exportation ASM/BIN/HEX selon l'écran.
- Matrice LED, relais, RTC DS1216B, sauvegarde DS1213B, ACIA 6850, modèles de périphériques avancés (APU, mémoire, LCD, RGB, bus, cartouche, CF, EPROM). Certains modèles sont expérimentaux et ne garantissent pas la fidélité électrique.
- Interface FR/EN configurable sur TFT ou Web, préférence mémorisée.

## Installation
1. Carte cible ES3C28P, ESP32-S3, écran ILI9341 2,8 pouces 320 × 240, tactile FT5x06, PSRAM, microSD, audio ES8311. Vérifier le câblage et les options Flash/PSRAM de sa propre carte.
2. Installer Arduino IDE 2.x, le paquet ESP32 Arduino 3.3.10 (référence) et la bibliothèque LovyanGFX. Sélectionner ESP32S3 Dev Module ou la définition exacte de la carte. Activer la PSRAM correspondant au module et une partition avec une taille d'application suffisante. Voir le guide HTML.
3. Ouvrir `Firmware/SouthernCross/SouthernCross.ino`. Compiler et téléverser. Suivre la calibration tactile si proposée.
4. Copier le dossier `SD_CARD/SouthernCross` à la racine d'une microSD FAT32. Ou lancer `python tools/install_sd.py E:/` en adaptant la lettre du lecteur. Sans `--overwrite`, les fichiers existants sont conservés. Une carte SD propre est recommandée.
5. Wi-Fi facultatif : exécuter `python tools/prepare_wifi.py`, puis compléter localement `Firmware/SouthernCross/WifiPrivate.h` avec son SSID et son mot de passe. Ce fichier est exclu du dépôt par `.gitignore`. Recompiler et relever l'IP dans les paramètres/diagnostics ou le moniteur série USB. L'interface Web est sans authentification : réseau local de confiance uniquement, jamais de redirection de port Internet.

## Utilisation
- Accueil : choisir une représentation de la carte et une ROM. Le clavier et les afficheurs sont actifs sur les deux interfaces.
- Programmation : choisir un exemple ou ouvrir un fichier ASM, modifier le source, assembler puis sélectionner Exécuter ou Déboguer. L'assemblage charge le programme en RAM. STOP, Step et Step over permettent de le suivre ; le retour au point d'entrée ne réassemble pas le code.
- Terminal : ouvrir le moniteur série original, afficher l'aide H ou les commandes/exercices guidés. Le clavier peut être masqué.
- Extensions : sélectionner un profil et un périphérique ; charger sa démonstration explicitement puis lancer ou déboguer. Le chargement peut remplacer le programme en RAM.
- Academy : choisir une leçon et commencer ; quitter peut restaurer la RAM et redémarrer le moniteur.
- SD : parcourir les répertoires, ouvrir ASM, charger BIN/HEX ou sauvegarder ; respecter la zone RAM du profil actif.

## Organisation
`Firmware/SouthernCross/` : sketch et sources ; `Firmware/examples/` : exemples ; `SD_CARD/` : fichiers à copier ; `tools/` : installation et EPROM ; `Firmware/tests/` : tests hôte ; `LICENSES/` : notices de licences.

## Patrimoine historique, crédits et licences

Le Southern Cross Z80 original a été développé par Craig RS Jones pour Kitsrus en 1992–1993, dans la continuité du TEC-1 conçu par John Hardy et Ken Stone en 1983. Peter Crowcroft et Craig Jones ont présenté le Southern Cross dans Silicon Chip en août 1993 ; un article de décembre 1993 décrit les extensions matrice LED et relais. Ce projet ESP32-S3 indépendant vise à préserver ce patrimoine informatique et à le rendre accessible à des fins pédagogiques. Il ne constitue pas un produit officiel et ne suppose aucun soutien des auteurs originaux.

Références historiques : [dépôt original de Craig Jones](https://github.com/crsjones/Southern-Cross-Computer-z80), [article d’août 1993](https://www.siliconchip.com.au/Issue/1993/August/The%2BSouthern%2BCross%2BComputer) et [index des projets Silicon Chip](https://www.siliconchip.com.au/Static/SC%20Projects). Les noms des ROM et les révisions historiques des circuits imprimés sont conservés pour les crédits et la compatibilité.

Le dépôt original indique une licence MIT (Copyright (c) 2021 Craig RS Jones). Pour les ressources effectivement couvertes, elle autorise l’utilisation, la copie, la modification et la redistribution, à condition de conserver les notices de copyright et d’autorisation dans toutes les copies ou parties substantielles. Le texte intégral original figure dans `LICENSES/SouthernCross-MIT.txt` et dans l’arborescence ROM de la SD. Ces obligations valent également pour la distribution du firmware contenant ces ROM.

Les ROM des moniteurs sont fournies dans ce paquet ; aucun téléchargement séparé n’est nécessaire pour les moniteurs inclus. La licence MIT amont ne couvre pas automatiquement toutes les contributions tierces, ROM alternatives ou ressources obtenues ailleurs. Toute ressource dont la provenance ou l’autorisation est incertaine doit être vérifiée auprès de son titulaire avant redistribution publique.

Les faits historiques et les représentations fonctionnelles créées indépendamment sont distingués des photographies de tiers, illustrations originales, scans de revues et vidéos. Ces éléments ont leurs propres droits ; ce projet ne revendique ni leur propriété ni une autorisation de redistribution. Les photos non vérifiées sont exclues et remplacées par des visuels neutres. Les références aux articles sont données sous forme de liens, sans reproduire les articles.

Les licences originales du cœur Z80 et des autres composants restent distinctes. La licence du code ESP32 propre au projet n’a pas encore été confirmée par son titulaire ; la licence MIT amont ne confère pas automatiquement de droits sur ce code. Consulter `THIRD_PARTY_NOTICES.md` et `LICENSES/` avant publication ou redistribution de ce paquet.
