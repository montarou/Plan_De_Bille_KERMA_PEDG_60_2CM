#ifndef DetectorConstruction_h
#define DetectorConstruction_h 1

#include "G4VUserDetectorConstruction.hh"
#include "globals.hh"

class G4VPhysicalVolume;
class G4LogicalVolume;
class G4Material;

class DetectorConstruction : public G4VUserDetectorConstruction
{
public:
    DetectorConstruction();
    virtual ~DetectorConstruction();
    
    virtual G4VPhysicalVolume* Construct();

private:
    G4LogicalVolume* fDetecteurRP_log;

    // Paramètres de la plaque (accessibles si besoin)
    G4double fPlaqueX;      // Largeur en X
    G4double fPlaqueY;      // Largeur en Y
    G4double fPlaqueZ;      // Épaisseur en Z
    G4double fPlaquePosZ;   // Position du centre en Z

    // Matériaux pour le mélange W/PETG
    G4Material* fPETG;      // Matériau PETG
    G4Material* fTungsten;  // Matériau Tungstène
    G4Material* fW_PETG;    // Mélange W/PETG 75/25
};

#endif
