# Stacker — ANKS Labs

Empileur de loops pour construire des stacks très vite, un peu au hasard, et les envoyer dans Ableton Live.

- **16 lignes** qui se mixent sur une seule piste. Chaque ligne a son volume, son pan, son pitch, mute et solo, un swipe et **4 effets**.
- **Tempo maître** : chaque loop est recalée au tempo du lecteur. Le cycle dure autant que la loop la plus longue, et les loops plus courtes se répètent.
- **Séquenceur** : 16 pas par mesure. Un pas allumé relance la loop depuis son début (cut-up, passe-passe, demi-loops). Sans relance, la ligne se tait.
- **8 blocs (A–H)**, **8 pads** pour essayer les enchaînements (toujours en fin de bloc), **Capture** de la dernière suite jouée et **grille du morceau** de 4 lignes × 32 pas.
- **Générateur texte**, sans IA : « stack techno-indus à 128 », « change la basse », « ajoute une nappe », « garde kick et basse », « ISR », « dossier acid »…
- **Exports** : un WAV (stack ou morceau) et un **dossier de projet Ableton**, avec un .als et une piste par ligne rendue avec ses effets et son séquençage.

Distribué librement et gratuitement.

## ⬇ TÉLÉCHARGER ET INSTALLER — DOWNLOAD

[![TÉLÉCHARGER LA DERNIÈRE VERSION](https://img.shields.io/github/v/release/olivershadd-star/STAKER?include_prereleases&sort=date&display_name=tag&style=for-the-badge&logo=github&logoColor=F7FAFF&label=T%C3%89L%C3%89CHARGER&labelColor=10151E&color=EF343E)](../../releases/latest) [![TOUTES LES VERSIONS](https://img.shields.io/badge/TOUTES_LES-VERSIONS-F5C343?style=for-the-badge&labelColor=10151E)](../../releases)

1. Clique sur **TÉLÉCHARGER**, puis, dans la rubrique *Assets*, télécharge `Stacker-Windows-x64-X.Y.Z.zip` (X.Y.Z = numéro de version : prends toujours le plus grand).
2. Clic droit sur le ZIP → **Extraire tout**.
3. Lance `Stacker.exe`. Aucune installation.
4. Suis « Premier lancement » ci-dessous pour choisir ton dossier de loops.

*Windows peut afficher « Windows a protégé votre ordinateur » : clique sur **Informations complémentaires → Exécuter quand même** (programme gratuit non signé, c'est normal).*

**EN —** Click **DOWNLOAD**, get `Stacker-Windows-x64-X.Y.Z.zip` from *Assets*, extract it and run `Stacker.exe`. No installation.

## Premier lancement

1. Menu ☰ › **Choisir le dossier de loops**. L'appli lit toute la banque :
   - l'**instrument** vient des dossiers (Kick, Basse, Hi-hat…) ;
   - le **BPM** et la **tonalité** viennent du nom de fichier (`_128_`, `128bpm`, `Fm`, `C#min`…) ;
   - les **mesures** sont déduites de la durée.

   Les fichiers placés dans un dossier « One Shot » sont reconnus comme des one-shots. Si un nom ne contient pas de BPM, il est estimé et affiché avec un « ? ».
2. Menu ☰ › **Choisir le modèle .als**. Dans Live, crée un set vide avec **une piste audio contenant un clip audio** (n'importe quel son), enregistre-le, puis choisis ce fichier. Il sert de patron pour fabriquer les projets. Sans lui, l'export Ableton donne quand même les pistes rendues en WAV.

Tous les réglages sont rangés dans `Documents/ANKS Labs/Stacker` : `dictionnaire.json`, `modele.als`, `session.stacker` (sauvegarde automatique) et l'index de la bibliothèque.

## Le dictionnaire (`dictionnaire.json`)

Il est modifiable dans n'importe quel éditeur de texte (menu ☰ › Ouvrir le dictionnaire). Il contient :

- **roles** : les mots qui désignent chaque instrument, dans les noms de dossiers ou dans tes demandes ;
- **styles** : les mots de chaque style (techno-indus, dub, ambient…) ;
- **packs** : les préfixes de tes packs et leurs styles. Exemple : `"ISR": { "nom": "Industrial Strange Record", "styles": ["techno-indus","hardcore"] }`. Un stack « dub calme » écarte alors les loops ISR en priorité ;
- **recettes** : les instruments tirés pour chaque style quand la demande n'en nomme aucun.

Après une modification, choisis menu ☰ › Recharger le dictionnaire.

## Mise au tempo

- **Beats**, par défaut pour kick, snare, clap, hi-hat, percussions et batteries : la loop est découpée en doubles-croches, et chaque tranche est recalée sur la grille. Les attaques restent nettes.
- **Texture**, pour tout le reste : time-stretch [Signalsmith Stretch](https://github.com/Signalsmith-Audio/signalsmith-stretch) (licence MIT).

Pour changer de mode sur une ligne : clic droit sur la ligne › Mise au tempo.

## Effets

- **Triple Drive (ANKS)** : le moteur de ton plug-in Triple Drive (dépôt TripleDist), porté dans Stacker. Trois étages en série (Soft, Hard, Fold), avec suréchantillonnage x4 et blocage DC. Les 4 boutons pilotent :
  - **Drive** : 0 à +36 dB sur le premier étage, la moitié sur les suivants ;
  - **Tone** ;
  - **Chaîne**, au choix : Soft / Soft > Hard / Soft > Hard > Fold / Hard / Fold / Soft > Fold ;
  - **Mix**.

  Comme dans le plug-in, la sortie descend jusqu'à -6 dB quand on pousse le drive.
- Filtre (passe-bas, passe-bande, passe-haut, résonance, drive), Compresseur, Punch (attaque et sustain), VCO / table d'onde (ring ou AM), Plieur d'onde, Bitcrush, Delay synchro.

Pour ajouter un effet : écrire une classe dérivée d'`Effect` dans `Source/Effects.cpp`, puis l'ajouter à `fxTypes()` et à `createEffect()`.

## Taille de l'interface

Au démarrage, Stacker se met à l'échelle de l'écran (PC portable, télé…) et la fenêtre ne dépasse jamais l'écran. Pour ajuster : menu ☰ › **Zoom de l'interface** (Automatique, ou de 60 % à 150 %).

## Commande vocale

Clique dans le champ Commande, appuie sur **Windows + H** (la dictée de Windows), parle, puis appuie sur Entrée.

## Compiler

Il faut **CMake 3.24+** et **Visual Studio 2022** (avec « Développement Desktop en C++ ») ou un autre compilateur C++17. JUCE et Signalsmith Stretch sont téléchargés automatiquement.

```
cmake -B build
cmake --build build --config Release --target Stacker
```

Le programme arrive dans `build/Stacker_artefacts/Release/Stacker.exe`.

Sur GitHub, chaque push lance aussi la compilation Windows (`.github/workflows/build.yml`). Le fichier `.exe` est à télécharger dans l'onglet **Actions**, section « Artifacts ».

Pour lancer le test du moteur : `cmake -B build -DSTACKER_TESTS=ON`, puis compiler la cible `StackerTest` et la lancer.

## Sources et licences

- [JUCE](https://juce.com) : framework audio (AGPLv3 pour les projets libres)
- [Signalsmith Stretch](https://github.com/Signalsmith-Audio/signalsmith-stretch) et [Signalsmith Linear](https://github.com/Signalsmith-Audio/linear) : licence MIT
- Triple Drive : [ANKS Labs / TripleDist](https://github.com/olivershadd-star/TripleDist) (licence MIT)
- Idée de départ : le système de Stacks de Splice
