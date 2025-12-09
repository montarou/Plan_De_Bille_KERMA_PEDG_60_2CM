# GDML Viewer - Projet Geant4 Minimaliste

Projet Geant4 minimaliste pour visualiser et vérifier une géométrie GDML en mode interactif.

## Structure du Projet

```
GDMLViewer/
├── CMakeLists.txt
├── gdmlviewer.cc          # Fichier principal
├── include/               # Headers
│   ├── ActionInitialization.hh
│   ├── DetectorConstruction.hh
│   ├── PhysicsList.hh
│   └── PrimaryGeneratorAction.hh
├── src/                   # Implémentations
│   ├── ActionInitialization.cc
│   ├── DetectorConstruction.cc
│   ├── PhysicsList.cc
│   └── PrimaryGeneratorAction.cc
├── init_vis.mac           # Macro d'initialisation de la visualisation
├── vis.mac                # Macro de visualisation avancée
└── run.mac                # Macro pour lancer une simulation
```

## Prérequis

- Geant4 installé avec support GDML, Qt et OpenGL
- CMake (version 3.16 ou supérieure)
- Votre fichier GDML (par défaut : `MatriceBilles2mm-gmsh-0.3-20d-decimation75-Brass_1.gdml`)

## Configuration

**IMPORTANT** : Avant de compiler, modifiez le fichier `src/DetectorConstruction.cc` :

1. Ligne 77 : Remplacez le nom de votre fichier GDML :
   ```cpp
   parser.Read("VOTRE_FICHIER.gdml", false);
   ```

2. Ligne 80 : Remplacez le nom du volume logique à extraire :
   ```cpp
   G4LogicalVolume* logicCollimator = parser.GetVolume("NOM_VOLUME_DANS_GDML");
   ```

3. Lignes 84-88 et 92-97 : Adaptez les noms de volume dans les exceptions et placements si nécessaire.

## Compilation

```bash
# Créer un répertoire de build
mkdir build
cd build

# Configurer avec CMake
cmake ..

# Compiler
make -j4
```

## Utilisation

### Mode Interactif (visualisation)

Pour lancer le visualiseur en mode interactif :

```bash
./gdmlviewer
```

Cela ouvrira une fenêtre avec :
- La géométrie affichée
- Une interface interactive Qt
- Des contrôles pour manipuler la vue

**Commandes utiles en mode interactif :**

```bash
# Lancer une simulation de 10 événements
/run/beamOn 10

# Charger des commandes de visualisation
/control/execute vis.mac

# Changer la particule
/gun/particle e-
/gun/energy 5 MeV

# Changer le point de vue
/vis/viewer/set/viewpointVector 1 1 1

# Zoomer
/vis/viewer/zoom 2.0
```

### Mode Batch (avec macro)

Pour exécuter une macro en mode batch :

```bash
./gdmlviewer run.mac
```

## Personnalisation de la Géométrie

Dans `src/DetectorConstruction.cc`, vous pouvez modifier :

- **Taille du monde** (lignes 28-29) :
  ```cpp
  G4double world_sizeXY = 100*cm;
  G4double world_sizeZ  = 100*cm;
  ```

- **Taille de l'enveloppe** (lignes 50-52) :
  ```cpp
  G4Box* solidEnveloppe = new G4Box("Enveloppe", 40*cm, 40*cm, 40*cm);
  ```

- **Position du volume GDML** (ligne 88) :
  ```cpp
  G4ThreeVector posGDML(0, 0, 0*cm);
  ```

- **Couleur et transparence** (ligne 98) :
  ```cpp
  G4VisAttributes* visAttrGDML = new G4VisAttributes(G4Colour(R, G, B, alpha));
  ```

## Macros de Visualisation

### init_vis.mac
Macro chargée automatiquement en mode interactif. Configure :
- Visualiseur OpenGL
- Point de vue par défaut
- Axes de référence
- Style de visualisation

### vis.mac
Macro avec des exemples de commandes pour :
- Changer le point de vue
- Ajuster le zoom
- Modifier le style d'affichage

### run.mac
Macro pour lancer des simulations simples avec visualisation.

## Vérification de la Géométrie

Pour vérifier que votre géométrie GDML est correcte :

1. Lancez en mode interactif : `./gdmlviewer`
2. Vérifiez visuellement la géométrie
3. Recherchez les overlaps (chevauchements) :
   ```bash
   /geometry/test/run
   ```
4. Lancez quelques événements pour voir les trajectoires :
   ```bash
   /run/beamOn 10
   ```

## Dépannage

### Erreur "Volume non trouvé dans le fichier GDML"
- Vérifiez le nom exact du volume dans votre fichier GDML
- Utilisez un éditeur XML pour voir la structure du fichier GDML

### Erreur de chemin du fichier GDML
- Placez votre fichier GDML dans le répertoire `build/`
- Ou utilisez un chemin absolu dans `DetectorConstruction.cc`

### Problèmes de visualisation
- Vérifiez que Geant4 a été compilé avec Qt et OpenGL
- Essayez d'autres drivers : `/vis/open OGLSX` ou `/vis/open HepRepFile`

## Contact et Support

Pour plus d'informations sur Geant4 :
- Documentation : https://geant4.web.cern.ch/support/user_documentation
- Forum : https://geant4-forum.web.cern.ch/

## Licence

Ce projet est un exemple minimaliste pour vérifier des géométries GDML.
