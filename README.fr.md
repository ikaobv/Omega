<!-- Traducción de README.md. Si cambia uno de los README (español, inglés, francés), hay que cambiar los tres en el mismo PR. -->
# Delta integrale

[Español](README.md) · [English](README.en.md) · **Français**

![Delta integrale](ion/src/simulator/3ds/assets/banner.png)

Calculatrice graphique avec graphiques 3D stéréoscopiques pour Nintendo 3DS, conçue pour la New Nintendo 3DS. C'est un fork d'[Omega](https://github.com/Omega-Numworks/Omega), lui-même issu d'[Epsilon](https://github.com/numworks/epsilon), le système des calculatrices NumWorks.

> [!IMPORTANT]
> **Fork non officiel, développé avec l'assistance d'une intelligence artificielle.** Le code ajouté ici a été écrit avec Claude, d'Anthropic. Son but est d'enrichir et d'améliorer Epsilon sur la console. Il n'est affilié ni à NumWorks, ni à l'équipe d'Omega, ni à Nintendo, et aucun d'eux ne le cautionne. Signalez les bugs de cette version dans [ce dépôt](https://github.com/ikaobv/Omega), et non auprès des projets d'origine.

## Téléchargements

Version actuelle : **0.19**. Les changements de chaque version sont dans [CHANGELOG.md](CHANGELOG.md) (en espagnol), et toutes les versions publiques, dans [Releases](https://github.com/ikaobv/Omega/releases).

| Téléchargement | Utilisation | État |
| --- | --- | --- |
| **[delta-integrale.3dsx](https://github.com/ikaobv/Omega/raw/master/descargas/delta-integrale.3dsx)** | Copiez-le dans le dossier `3ds` de la carte microSD et ouvrez-le depuis le Homebrew Launcher. | Testé sur émulateur |
| **[delta-integrale.cia](https://github.com/ikaobv/Omega/raw/master/descargas/delta-integrale.cia)** | Installez-le avec FBI ou un autre installateur. Il apparaît dans le menu HOME et remplace la version précédente. Nécessite Luma3DS. | Testé sur émulateur |
| **[generador-qr.html](https://github.com/ikaobv/Omega/raw/master/herramientas/generador-qr.html)** | Enregistrez-le sur votre ordinateur ou votre téléphone et ouvrez-le avec le navigateur. Il crée, hors ligne, les QR qui servent à importer des formules et des scripts. La page est en espagnol. | Testé sur Chromium |

Le code de cette version, y compris la lecture des QR avec la caméra, a aussi été testé sur une New 3DS XL.

Depuis la version 0.23, les scripts Python, les fonctions, les tableaux et les réglages sont enregistrés automatiquement sur la carte microSD, dans le dossier `3ds/delta-integrale`, et réapparaissent à l'ouverture de l'application. L'historique de Calculs est perdu à sa fermeture.

**Manuel d'utilisation**, en [anglais](docs/3ds/manual.en.md) et en [espagnol](docs/3ds/manual.md) : installation, claviers, graphiques 3D, matrices, Laboratoire, Python et importation par QR.

## Nouveautés de ce fork

- **Graphiques 3D stéréoscopiques :** surfaces `z=f(x,y)` et équations en `x`, `y`, `z`, avec une profondeur réglée par le curseur 3D de la console.
- **Équations prêtes à l'emploi :** 24 surfaces 3D et 33 fonctions 2D dans la Boîte à outils.
- **Régression 3D :** ajustement d'un plan ou d'une surface quadratique à un tableau de points.
- **Matrices :** somme, multiplication, déterminant, inverse, forme réduite et systèmes par Gauss-Jordan, avec toutes les étapes.
- **Laboratoire :** 20 outils interactifs de calcul vectoriel, systèmes dynamiques, topologie et géométrie différentielle.
- **Clavier QWERTY** sur l'écran tactile, avec tous les signes de Python. Il s'ouvre tout seul dans l'application Python, et dans les autres depuis la Boîte à outils ou avec SELECT.
- **Importer par QR :** la caméra lit des formules LaTeX et des scripts Python depuis la Boîte à outils. Les QR se créent avec [generador-qr.html](herramientas/generador-qr.html).
- **Plus de statistiques** (dans la prochaine version) : tests d'hypothèses et intervalles de confiance, effectifs cumulés, valeurs aberrantes, résidus, comparaison de modèles de régression, diagrammes en toile d'araignée et tableaux de données par QR.
- **Mode sombre** (dans la prochaine version) : pour toutes les applications et les claviers de l'écran tactile, depuis les Paramètres.
- **Adaptation à la console :** interface sur les 400 pixels de largeur de l'écran supérieur et clavier tactile repensé sur l'écran inférieur.

![Équations 3D de la Boîte à outils et selle de cheval](docs/3ds/manual/fr/graphs-3d.png)

![Application Matrices](docs/3ds/manual/fr/matrices.png)

### Laboratoire

![Réglages et graphique du portrait de phase](docs/3ds/manual/fr/lab.png)

- **Calcul vectoriel :** gradient, rotationnel, divergence, intégrales curvilignes, flux à travers une surface et laplacien.
- **Systèmes dynamiques :** lignes de courant, portraits de phase, champs de pentes avec isoclines, géodésiques, attracteurs étranges et sections de Poincaré.
- **Topologie et géométrie :** homotopies, surfaces non orientables, théorie de Morse, courbure gaussienne et moyenne, caractéristique d'Euler, applications conformes, transport parallèle, et nœuds et entrelacs.

Chaque outil propose des exemples et accepte vos propres formules, avec les angles en radians. Sur le graphique, L et R modifient le réglage choisi, X passe au réglage suivant, A exécute l'action de l'outil et Y efface ou réinitialise. La croix directionnelle déplace le curseur ; le Circle Pad le déplace en 2D et fait tourner la scène en 3D.

## Commandes

| Bouton | Action |
| --- | --- |
| Écran tactile | Clavier de la calculatrice |
| Croix directionnelle, A, B | Se déplacer, OK, retour |
| X, Y | Alpha, Shift |
| L, R | `-` et `+` ; sur un graphique 3D, éloigner et rapprocher |
| START | Menu principal |
| SELECT | Alterner entre les touches de la calculatrice et le clavier QWERTY |
| Circle Pad, C-stick | Faire tourner le graphique 3D et zoomer (C-stick sur New 3DS uniquement) |

## Crédits

- **[NumWorks](https://www.numworks.com)** a créé [Epsilon](https://github.com/numworks/epsilon), la base de tout le projet.
- **[L'équipe d'Omega](https://github.com/Omega-Numworks)** et [ses contributeurs](https://github.com/Omega-Numworks/Omega/graphs/contributors) ont créé Omega, les applications RPN et Atomic et la première adaptation à la 3DS.
- La lecture des codes QR utilise [quirc](https://github.com/dlbeer/quirc), de Daniel Beer (licence ISC), et le générateur, [qrcode-generator](https://github.com/kazuhikoarase/qrcode-generator), de Kazuhiko Arase (licence MIT).
- Les changements de ce fork sont de [ikaobv](https://github.com/ikaobv), avec l'assistance d'une IA.

## Licence

Epsilon, Omega et ce fork sont distribués sous la licence [CC BY-NC-SA 4.0](LICENSE.md) : vous pouvez les partager et les modifier en citant leurs auteurs, sans but commercial et sous la même licence. NumWorks est une marque déposée de NumWorks SAS. Nintendo et Nintendo 3DS sont des marques déposées de Nintendo.

---

<details>
<summary><b>README d'origine d'Omega (en français)</b> : compilation, installation sur les calculatrices NumWorks et dépôts associés</summary>

<p align="center"><img src="https://user-images.githubusercontent.com/12123721/160276449-891ac0fe-0034-45b0-b43f-0fcc81826dc0.png" /></p>

<p align="center">
  <a href="https://creativecommons.org/licenses/by-nc-sa/4.0/"><img alt="cc by-nc-sa 4.0" src="https://img.shields.io/badge/License-CC%20BY--NC--SA%204.0-525252.svg?labelColor=292929&logo=creative%20commons&style=for-the-badge" /></a>
  <a href="https://github.com/Omega-Numworks/Omega/issues"><img alt="Issues" src="https://img.shields.io/github/issues/Omega-Numworks/Omega.svg?labelColor=292929&logo=git&style=for-the-badge" /></a>
  <br/>
  <a href="https://discord.gg/X2TWhh9"><img alt="Discord" src="https://img.shields.io/discord/663420259851567114?color=blue&labelColor=292929&label=chat%20-%20discord&logo=discord&style=for-the-badge" /></a>
</p>

> [!NOTE]
> Don't understand French? Omega's original README in English is at the end of [README.md](./README.md).

> [!WARNING]
> *Mise à jour 31-07-2026*: Ceci est la branche **experimentale** d'Omega. Son but et de contenir différentes modifications apportées par les contributeurs originaux, principalement sur le code bas-niveau (comme porter Omega sur des modèles plus récents de calculatrices Numworks). Si vous souhaitez ajouter de vrai nouvelles fonctionnalités, considérer l'option de contribuer à [Upsilon ⭐️](https://github.com/UpsilonNumworks/Upsilon/).
>
> Le développement d'Omega est toujours en pause pour une durée indéterminée.

> [!WARNING]
> *Mise à jour 02-02-2024*: Le code source d'Omega est en pause jusqu'à ce qu'une nouvelle version de Phi sorte. Pendant ce temps, les contributions ne seront pas acceptées/examinées. Le projet est donc marqué en lecture seule pour éviter toute confusion.
>
> - Consultez le [Projet Upsilon ⭐️](https://github.com/UpsilonNumworks/Upsilon/) pour une version maintenue d'Omega;
> - Omega est et restera disponible. Vous pouvez toujours obtenir du support officiel sur le [Discord](https://discord.gg/JpmjSH3).
> - Nos projets parallèles sont toujours disponibles et maintenus ([Omega Guide](https://github.com/Omega-Numworks/Omega-Guide), [Omega Website](https://getomega.dev), [Omega Community](https://discord.gg/JpmjSH3), etc)


## À propos

Omega est un fork d'Epsilon, l'OS de Numworks tournant sur les calculatrices du même nom, qui apporte beaucoup de fonctionnalités en plus. Omega est fait pour ceux qui aimeraient ajouter certaines fonctionnalités ayant été rejetées par Numworks à leurs calculatrices (pour des raisons 100% compréhensibles !). [Essayez en ligne](https://getomega.web.app/simulator).

### Quelques fonctionnalités supplémentaires
- Retour du calcul littéral
- Une application RPN
- Application Externes
- Des thèmes
- Python amélioré (module os, méthode open...)
- Un tableau périodique et toutes les masses molaires des éléments dans la toolbox
- *Ainsi que d'autres à découvrir...* [Changelogs complets](https://github.com/Omega-Numworks/Omega/wiki/Changelog) | [Fonctionnalités princpales & captures d'écran](https://github.com/Omega-Numworks/Omega/wiki/Main-features).

## Installation

### Automatique

Vous pouvez installer Omega automatiquement depuis [notre site](https://getomega.web.app/) sur la page "installer".

<a href="https://getomega.web.app"><p align="center"><img alt="Omega Banner Discord" src="https://user-images.githubusercontent.com/12123721/86352956-e9000480-bc66-11ea-82b7-79fd7e56fa27.png" /></p></a>

### Manuelle

Tout d'abord, suivez **la première étape** [ici](https://www.numworks.com/resources/engineering/software/build/), puis :

<details>
  <summary><b>Modèle n0100</b></summary>

(note : vous pouvez changer `EPSILON_I18N=fr` en `en`, `nl`, `pt`, `it`, `de`, `es` ou `hu`).

```bash
git clone --recursive https://github.com/Omega-Numworks/Omega.git
cd Omega
make MODEL=n0100 clean
make MODEL=n0100 EPSILON_I18N=fr OMEGA_USERNAME="{Votre nom ici, 15 caractères max}" -j4
make MODEL=n0100 epsilon_flash
```

Important : N'oubliez pas l'argument `--recursive`, Omega a besoin de sous-modules.
Vous pouvez aussi changer le nombre de processus parallèles pendant la compilation en changeant la valeur suivant `-j`.

</details>

<details>
  <summary><b>Modèle n0110</b></summary>

```bash
git clone --recursive https://github.com/Omega-Numworks/Omega.git
cd Omega
make clean
make OMEGA_USERNAME="{Votre nom ici, 15 caractères max}" -j4
make epsilon_flash
```

Important : N'oubliez pas l'argument `--recursive`, Omega a besoin de sous-modules.
Vous pouvez aussi changer le nombre de processus parallèles pendant la compilation en changeant la valeur suivant `-j`.

</details>

<details>
  <summary><b>Fichiers binaires</b></summary>
  
Ces fichiers peuvent être utilisés pour distribuer Omega (pour que tout le monde puisse le flasher via [Webdfu_Numworks](https://ti-planet.github.io/webdfu_numworks/)).

```bash
git clone --recursive https://github.com/Omega-Numworks/Omega.git
cd Omega
make clean
make MODEL=n0100 OMEGA_USERNAME="" -j8
make MODEL=n0100 OMEGA_USERNAME="" binpack -j8
make OMEGA_USERNAME="" -j8
make OMEGA_USERNAME="" binpack -j8
```

Important : N'oubliez pas l'argument `--recursive`, Omega a besoin de sous-modules.
Vous pouvez aussi changer le nombre de processus parallèles pendant la compilation en changeant la valeur suivant `-j`.
  
</details>

<details>
  <summary><b>Simulateur web</b></summary>
  
D'abord, installez emsdk :

```bash
git clone https://github.com/emscripten-core/emsdk.git
cd emsdk
./emsdk install latest-fastcomp
./emsdk activate latest-fastcomp
source emsdk_env.sh
```

Puis, compilez Omega :

```bash
git clone --recursive https://github.com/Omega-Numworks/Omega.git
cd Omega
make clean
make PLATFORM=simulator TARGET=web OMEGA_USERNAME="{Votre nom ici, 15 caractères max}" -j4
```

Le simulateur se trouve dans `output/release/simulator/web/simulator.zip`

Important : N'oubliez pas l'argument `--recursive`, Omega a besoin de sous-modules.
Vous pouvez aussi changer le nombre de processus parallèles pendant la compilation en changeant la valeur suivant `-j`.

</details>

<details>
  <summary><b>Simulateur 3DS</b></summary>
  
Vous aurez besoin de devkitPro et de devkitARM disponible dans votre `$PATH` (instructions [ici](https://devkitpro.org/wiki/Getting_Started) (en anglais))

```bash
git clone --recursive https://github.com/Omega-Numworks/Omega.git
cd Omega
git checkout --recursive omega-dev
make PLATFORM=simulator TARGET=3ds -j
```

Vous pouvez ensuite copier epsilon.3dsx sur une carte SD pour l'exécuter depuis le HBC ou utiliser 3dslink pour le lancer via le réseau :

```bash
3dslink output/release/simulator/3ds/epsilon.3dsx -a <ADRESSE IP 3DS>
```

</details>

Si vous avez besoin d'aide, n'hésitez pas à rejoindre notre serveur discord : https://discord.gg/X2TWhh9

<a href="https://discord.gg/X2TWhh9"><p align="center"><img alt="Omega Banner Discord" src="https://user-images.githubusercontent.com/12123721/86287349-54ef5800-bbe8-11ea-80c1-34eb1f93eebd.png" /></p></a>
---

## Contribution

Pour contribuer, merci de lire le [Wiki](https://github.com/Omega-Numworks/Omega/wiki/Contributing)

## Nos autres projets

* [Omega Themes](https://github.com/Omega-Numworks/Omega-Themes)
* [Omega Website](https://github.com/Omega-Numworks/Omega-Website)
* [Omega RPN `APP`](https://github.com/Omega-Numworks/Omega-RPN)
* [Omega Atomic `APP`](https://github.com/Omega-Numworks/Omega-Atomic)
* [Omega Design](https://github.com/Omega-Numworks/Omega-Design)
* [Omega Discord Bot](https://github.com/Omega-Numworks/Omega-Discord-Bot)
* [Omega App Template `BETA`](https://github.com/Omega-Numworks/Omega-App-Template)
* [External Apps](https://github.com/Omega-Numworks/External-Apps)

## À propos d'Epsilon

Omega est un fork d'Epsilon, un système d'exploitation performant pour calculatrices graphiques. Il inclut huit applications pour les mathématiques de lycée et d'études supérieurs

Vous pouvez essayer Epsilon depuis votre navigateur sur le [simulateur en ligne](https://www.numworks.com/simulator/).

## Licence

NumWorks est une marque déposée de NumWorks SAS, 24 Rue Godot de Mauroy, 75009 Paris, France.
Nintendo est Nintendo 3DS sont des marques déposées de Nintendo of America Inc, 4600 150th Ave NE, Redmond, WA 98052, Etats-Unis.
NumWorks SAS et Nintendo of America Inc ne sont en aucun cas associés avec ce projet.

* NumWorks Epsilon est disponible sous [Lisense CC BY-NC-SA](https://creativecommons.org/licenses/by-nc-sa/4.0/legalcode).
* Omega est disponible sous [Lisense CC BY-NC-SA](https://creativecommons.org/licenses/by-nc-sa/4.0/legalcode).

</details>
