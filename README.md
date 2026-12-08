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

Chaque ligne a 4 emplacements d'effets. Le panneau de droite montre **tous les réglages** de l'effet choisi : potards, listes et interrupteurs. Double-clic sur un potard : valeur par défaut.

- **La suite ANKS FX** ([ANKS-FX-SUITE](https://github.com/olivershadd-star/ANKS-FX-SUITE)) : les 23 effets, exactement ceux des VST3 (Ring, Shaper, Shift, Gate, Formant, PhaseMod, Resonator, Grain, Stutter, Tape, Crush, Triple Drive, Tracker, Filter, Double Filter, Triple Fold, Multiband Drive, Sandwich, Crush Drive, Saturation Chain, Octave Fuzz, Feedback Drive, Exciter). Ils reçoivent le tempo et la position du stack : les LFO synchronisés, le Gate et le Stutter restent calés.
- **ANKS Fragment** ([FRAGMENT-ENGINE](https://github.com/olivershadd-star/FRAGMENT-ENGINE)) : capte un fragment sur la grille (Stutter) et le répète jusqu'au prochain Refresh, avec motifs de hauteur (Pitch Mode Step ou Pattern).
- **Effets propres à Stacker** : Compresseur, Punch (attaque et sustain), Delay synchro.

À la compilation, Stacker va chercher le code de la suite et de Fragment dans leurs dépôts. Une amélioration faite dans la suite arrive donc dans la version suivante de Stacker.

## Beat juggling (page Séquenceur)

Chaque pas allumé relance la loop. **Clic droit sur un pas** pour le régler dans la barre du bas :

- **Départ** : Platine A, Platine B ou Position précise (en mesure.temps.double-croche). Chaque ligne a sa platine A (par défaut le début de la loop) et sa platine B (par défaut le milieu), réglables à droite de la barre.
- **Sens** : Arrière joue la zone à l'envers.
- **Mouvement** : Stop, Scratch, Backspin, Démarrage ou Roll, avec son réglage. Ce sont les mouvements du plug-in [Beat Juggling](https://github.com/olivershadd-star/BEAT-JUGGLING).

Un évènement dure jusqu'au pas allumé suivant de la ligne. Couleurs : orange = départ auto, bleu = redémarrage, violet = platine B, vert = départ déplacé. ◀ = arrière, St/Sc/Bk/D/R = mouvement.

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
- Effets : [ANKS-FX-SUITE](https://github.com/olivershadd-star/ANKS-FX-SUITE), [FRAGMENT-ENGINE](https://github.com/olivershadd-star/FRAGMENT-ENGINE), mouvements de [BEAT-JUGGLING](https://github.com/olivershadd-star/BEAT-JUGGLING) (ANKS Labs)
- Idée de départ : le système de Stacks de Splice

## Attribution / Paternité

**Aniki Shad / ANKS Labs — STAKER.** Si vous réutilisez les contributions originales d'ANKS Labs lorsque la licence le permet, merci de citer leur auteur et [le projet source](https://github.com/olivershadd-star/STAKER). Respectez les licences et crédits des tiers. Cette mention ne change pas la licence du dépôt.

If you reuse original ANKS Labs contributions where permitted, please credit **Aniki Shad / ANKS Labs** and link to the original project. Preserve third-party notices and applicable licences. This notice does not grant additional rights or change the project's licence.
