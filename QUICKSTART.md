# DÉMARRAGE RAPIDE - GDML Viewer

## ⚠️ IMPORTANT - Configuration requise

Avant de compiler, vous DEVEZ modifier le fichier `src/DetectorConstruction.cc` :

### Ligne 77 : Nom de votre fichier GDML
```cpp
parser.Read("MatriceBilles2mm-gmsh-0.3-20d-decimation75-Brass_1.gdml", false);
```
→ Remplacez par le nom de **VOTRE** fichier GDML

### Ligne 80 : Nom du volume logique
```cpp
G4LogicalVolume* logicCollimator = parser.GetVolume("MatriceBilles2mm-gmsh-0.3-20d-decimation75-Brass");
```
→ Remplacez par le nom du volume dans **VOTRE** fichier GDML

## 📁 Placement du fichier GDML

Placez votre fichier GDML dans le répertoire `build/` après compilation, ou utilisez un chemin absolu.

## 🔨 Compilation

```bash
mkdir build
cd build
cmake ..
make -j4
```

## 🚀 Lancement en mode interactif

```bash
./gdmlviewer
```

Cela ouvrira une fenêtre de visualisation 3D interactive où vous pourrez :
- ✅ Vérifier visuellement votre géométrie
- 🔄 Faire tourner, zoomer la vue
- ▶️ Lancer des simulations : `/run/beamOn 10`
- 🔍 Tester les overlaps : `/geometry/test/run`

## 📋 Commandes utiles

Une fois dans l'interface interactive :

```bash
# Lancer 10 particules
/run/beamOn 10

# Changer la particule
/gun/particle e-
/gun/energy 5 MeV

# Modifier la vue
/vis/viewer/set/viewpointVector 1 1 1
/vis/viewer/zoom 2.0

# Charger des commandes de visualisation
/control/execute vis.mac
```

## 🎯 Objectif

Ce projet est conçu pour **une seule chose** : vérifier visuellement votre géométrie GDML en mode interactif.

## 📖 Plus d'informations

Consultez le fichier `README.md` pour des détails complets.

## ⚡ Résolution rapide des problèmes

**Erreur "Volume non trouvé"** → Vérifiez le nom exact dans votre fichier GDML  
**Erreur de chemin GDML** → Copiez votre fichier GDML dans `build/`  
**Problème de visualisation** → Vérifiez que Geant4 a été compilé avec Qt/OpenGL
