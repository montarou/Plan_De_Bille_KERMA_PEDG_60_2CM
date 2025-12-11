#include "DetectorConstruction.hh"

#include "G4RunManager.hh"
#include "G4NistManager.hh"
#include "G4Box.hh"
#include "G4Orb.hh"
#include "G4Sphere.hh"
#include "G4LogicalVolume.hh"
#include "G4PVPlacement.hh"
#include "G4PVReplica.hh"
#include "G4SystemOfUnits.hh"
#include "G4VisAttributes.hh"
#include "G4Colour.hh"
#include "G4GDMLParser.hh"
#include "G4UserLimits.hh"
#include "G4UnitsTable.hh"  // Pour G4BestUnit


DetectorConstruction::DetectorConstruction()
: G4VUserDetectorConstruction(),
    fDetecteurRP_log(nullptr),
    fPlaqueX(10.0*cm),      // Largeur en X : 10 cm
    fPlaqueY(10.0*cm),      // Largeur en Y : 10 cm
    // ═══════════════════════════════════════════════════════════════════
    // MODIFICATION : Épaisseur passée de 5 mm à 2 cm
    // ═══════════════════════════════════════════════════════════════════
    fPlaqueZ(2.0*cm),       // Épaisseur en Z : 2 cm (était 5 mm)
    fPlaquePosZ(4.75*cm),   // Centre à z = 4.75 cm
    fPETG(nullptr),
    fTungsten(nullptr),
    fW_PETG(nullptr)
{ }

DetectorConstruction::~DetectorConstruction()
{ }

G4VPhysicalVolume* DetectorConstruction::Construct()
{
    G4NistManager* nist = G4NistManager::Instance();
    
    // =============================================================================
    // MATÉRIAUX
    // =============================================================================

    G4Material* air = nist->FindOrBuildMaterial("G4_AIR");
    G4Material* bismuth = nist->FindOrBuildMaterial("G4_Bi");
    G4Material* water = nist->FindOrBuildMaterial("G4_WATER");

    // =============================================================================
    // TUNGSTÈNE (W) - depuis la base de données NIST
    // =============================================================================
    fTungsten = nist->FindOrBuildMaterial("G4_W");

    // =============================================================================
    // PETG
    // Approximation PETG ~ PET (C10 H8 O4) avec densité typique 1.27 g/cm3
    // =============================================================================
    G4Element* elC = nist->FindOrBuildElement("C");
    G4Element* elH = nist->FindOrBuildElement("H");
    G4Element* elO = nist->FindOrBuildElement("O");

    fPETG = new G4Material("PETG", 1.27*g/cm3, 3, kStateSolid);
    fPETG->AddElement(elC, 10);
    fPETG->AddElement(elH,  8);
    fPETG->AddElement(elO,  4);

    // =============================================================================
    // Mélange W/PETG : 75%/25% (fractions massiques)
    // =============================================================================

    G4double rhoW = fTungsten->GetDensity();
    G4double rhoPETG = fPETG->GetDensity();
    G4double massFracW = 0.75;    // 75% en masse de W
    G4double massFracPETG = 0.25; // 25% en masse de PETG

    // Règle des mélanges: 1/ρ_mix = Σ(w_i / ρ_i)
    G4double rhoMix = 1.0 / (massFracW/rhoW + massFracPETG/rhoPETG);

    fW_PETG = new G4Material("W_PETG_75_25", rhoMix, 2, kStateSolid);
    fW_PETG->AddMaterial(fTungsten, massFracW);
    fW_PETG->AddMaterial(fPETG, massFracPETG);

    // Afficher les propriétés des matériaux
    G4cout << "\n=== Material Properties ===" << G4endl;
    G4cout << "Plaque material: W/PETG 75%/25%" << G4endl;
    G4cout << "  W density      = " << G4BestUnit(rhoW, "Volumic Mass") << G4endl;
    G4cout << "  PETG density   = " << G4BestUnit(rhoPETG, "Volumic Mass") << G4endl;
    G4cout << "  Mix density    = " << G4BestUnit(rhoMix, "Volumic Mass") << G4endl;
    G4cout << "\nDetector material: Water (H2O)" << G4endl;
    G4cout << "  Density = " << water->GetDensity()/(g/cm3) << " g/cm3" << G4endl;
    G4cout << "===========================\n" << G4endl;

    // =============================================================================
    // WORLD (MONDE) doit contenir tous les volumes
    // =============================================================================

    G4double world_size = 400*cm;  // 200 cm pour contenir confortablement tous les éléments
    G4Box* solidWorld = new G4Box("World", 
                                   world_size/2, 
                                   world_size/2, 
                                   world_size/2);
    
    G4LogicalVolume* logicWorld = new G4LogicalVolume(solidWorld, air, "World");
    
    G4VPhysicalVolume* physWorld = new G4PVPlacement(0,
                                G4ThreeVector(),
                                logicWorld,
                                "World",
                                0,
                                false,
                                0);

    logicWorld->SetVisAttributes(G4VisAttributes::GetInvisible());
    
    // ===================================================================
    // ENVELOPPE
    // ===================================================================
    G4Material* envelope_mat = nist->FindOrBuildMaterial("G4_AIR");

    G4Box* solidEnveloppe = new G4Box("Enveloppe", 40*cm, 40*cm, 40*cm);

    G4LogicalVolume* logicEnveloppe = new G4LogicalVolume(solidEnveloppe, envelope_mat, "Enveloppe");

    new G4PVPlacement(nullptr,
                      G4ThreeVector(),
                      logicEnveloppe,
                      "Enveloppe",
                      logicWorld,
                      false,
                      0,
                      true);

    G4VisAttributes* enveloppeVis = new G4VisAttributes(G4Colour(1.0, 1.0, 1.0, 0.1));
    enveloppeVis->SetVisibility(true);
    logicEnveloppe->SetVisAttributes(enveloppeVis);

    // ═══════════════════════════════════════════════════════════════════
    // PLAQUE DE W/PETG (MODIFIÉE)
    // ═══════════════════════════════════════════════════════════════════
    // Dimensions : 10 cm × 10 cm × 2 cm (était 5 mm)
    // Centre : z = 4.75 cm (était 4 cm)
    // Face avant : z = 3.75 cm (INCHANGÉE - contrainte utilisateur)
    // Face arrière : z = 5.75 cm (était 4.25 cm)
    // ═══════════════════════════════════════════════════════════════════

    G4Box* solidPlaque = new G4Box("PlaqueAir",
                                   fPlaqueX/2,    // demi-largeur X : 5 cm
                                   fPlaqueY/2,    // demi-largeur Y : 5 cm
                                   fPlaqueZ/2);   // demi-épaisseur Z : 2.5 mm

    G4LogicalVolume* logicPlaque = new G4LogicalVolume(solidPlaque,
                                                       fW_PETG,
                                                       "PlaqueAirLog");

     // Position de la plaque : centre à z = 4.75 cm
    G4ThreeVector plaque_position = G4ThreeVector(0, 0, fPlaquePosZ);

    new G4PVPlacement(nullptr,
                      plaque_position,
                      logicPlaque,
                      "PlaqueWPETG",
                      logicEnveloppe,
                      false,
                      0,
                      true);

    // Attributs visuels pour la plaque (vert pour W/PETG)
    G4VisAttributes* plaqueVis = new G4VisAttributes(G4Colour(0.0, 1.0, 0.0, 0.3));
    plaqueVis->SetForceSolid(true);
    logicPlaque->SetVisAttributes(plaqueVis);

    // Calcul des positions des faces de la plaque
    G4double plaque_front_z = fPlaquePosZ - fPlaqueZ/2;  // Face avant (côté source)
    G4double plaque_back_z = fPlaquePosZ + fPlaqueZ/2;   // Face arrière

    // =============================================================================
    // PLANS DE COMPTAGE (UPSTREAM ET DOWNSTREAM)
    // =============================================================================
    // Plans de détection pour compter les particules avant et après l'empilement

    // Positionnés à 2 mm des faces de la plaque

    G4double detector_thickness = 2.0*mm;
    G4double detector_gap = 2.0*mm;  // Espace entre plaque et détecteur
    G4double detector_size = 12.0*cm;  // Légèrement plus grand que la plaque

    G4double upstream_detector_z = plaque_front_z - detector_gap - detector_thickness/2.0;
    G4double downstream_detector_z = plaque_back_z + detector_gap + detector_thickness/2.0;

    // Solide pour les détecteurs (plaques)
    G4Box* solidDetector = new G4Box("Detector",
                                     detector_size/2.0,
                                     detector_size/2.0,
                                     detector_thickness/2.0);

    // ───────────────────────────────────────────────────────────────
    // UPSTREAM DETECTOR
    // ───────────────────────────────────────────────────────────────
    
    // Volume logique pour le détecteur amont
    G4LogicalVolume* logicUpstreamDetector = new G4LogicalVolume(solidDetector,air,"UpstreamDetector");
    
     // Attributs visuels pour les détecteurs (semi-transparent bleu et rouge)
    G4VisAttributes* upstreamVisAtt = new G4VisAttributes(G4Colour(0.0,0.0,1.0,0.3));  // Bleu transparent
    upstreamVisAtt->SetForceSolid(true);
    logicUpstreamDetector->SetVisAttributes(upstreamVisAtt);

    // Placement des détecteurs
    new G4PVPlacement(0,
                     G4ThreeVector(0., 0., upstream_detector_z),
                     logicUpstreamDetector,
                     "UpstreamDetector",
                     logicEnveloppe,
                     false,
                     0,
                     false);

    // ───────────────────────────────────────────────────────────────
    // DOWNSTREAM DETECTOR
    // ─────────────────────────────────────────────────────────────

    // Volume logique pour le détecteur aval
    G4LogicalVolume* logicDownstreamDetector = new G4LogicalVolume(solidDetector,
                                                                     air,
                                                                     "DownstreamDetector");
    
    G4VisAttributes* downstreamVisAtt = new G4VisAttributes(G4Colour(1.0, 0.0, 0.0, 0.3));  // Rouge transparent
    downstreamVisAtt->SetForceSolid(true);
    logicDownstreamDetector->SetVisAttributes(downstreamVisAtt);
    
    new G4PVPlacement(0,
                     G4ThreeVector(0., 0., downstream_detector_z),
                     logicDownstreamDetector,
                     "DownstreamDetector",
                     logicEnveloppe,
                     false,
                     0,
                     false);
    
    // =============================================================================
    // DÉTECTEUR KERMA (MODIFIÉ)
    // =============================================================================
    // Position recalculée pour conserver la distance face_arrière → kerma = 15.75 cm
    // Nouvelle position : z = 5.75 + 15.75 = 21.5 cm (était 20 cm)

    G4double distance_back_to_kerma = 15.75*cm;  // Distance conservée
    G4double kerma_position_z = plaque_back_z + distance_back_to_kerma;  // = 21.5 cm

    // Petit volume d'air (sphère de 1 cm de rayon pour avoir une bonne statistique)
    G4double kerma_radius = 0.5*cm;

    G4Orb* kermaDetector_solid = new G4Orb("KermaDetector",kerma_radius);

    G4LogicalVolume* kermaDetector_log = new G4LogicalVolume(
        kermaDetector_solid,
        air,
        "KermaDetectorLog");

    // ═══════════════════════════════════════════════════════════════
    // USER LIMITS : Forcer des steps courts dans le détecteur Kerma
    // Sans cela, les gammas traversent le volume en un seul step
    // et aucun dépôt d'énergie n'est enregistré (Méthode 1)
    // ═══════════════════════════════════════════════════════════════
    G4double maxStep = 0.1*mm;  // Step maximum de 0.1 mm
    G4UserLimits* kermaLimits = new G4UserLimits(maxStep);
    kermaDetector_log->SetUserLimits(kermaLimits);

    // Attributs visuels (cyan transparent)
    G4VisAttributes* kermaVis = new G4VisAttributes(G4Colour(0.0,1.0,1.0,0.3));
    kermaVis->SetForceSolid(true);
    kermaDetector_log->SetVisAttributes(kermaVis);

    // Position du détecteur
    G4ThreeVector kerma_position = G4ThreeVector(0, 0, kerma_position_z);

    // Placer le détecteur dans logicEnveloppe (car z=20cm est DANS l'enveloppe)
    // L'enveloppe va de -40 à +40 cm, donc le détecteur à z=20cm doit y être placé
    new G4PVPlacement(
            0,
            kerma_position,
            kermaDetector_log,
            "KermaDetector",
            logicEnveloppe,
                false,
        0,  // Copy number = 0
            true);

    // Calculer la masse du détecteur d'air
    G4double kerma_volume = (4.0/3.0) * M_PI * std::pow(kerma_radius, 3);
    G4double air_density = air->GetDensity();
    G4double kerma_mass = kerma_volume * air_density;

    // =============================================================================
    // AFFICHAGE RÉCAPITULATIF
    // =============================================================================

    G4cout << "\n╔═════════════════════════════════════════════════════════╗" << G4endl;
    G4cout << "║      PROGRAMME 1 : MESURE DU KERMA DANS L'AIR             ║" << G4endl;
    G4cout << "╠═══════════════════════════════════════════════════════════╣" << G4endl;
    G4cout << "║                                                           ║" << G4endl;
    G4cout << "║Plans de comptage:                                         ║" << G4endl;
    G4cout << "║ • Upstream  : z = " << upstream_detector_z/cm << " cm     ║" << G4endl;
    G4cout << "║ • Downstream: z = " << downstream_detector_z/cm << " cm   ║" << G4endl;
    G4cout << "║                                                           ║" << G4endl;
    G4cout << "╟───────────────────────────────────────────────────────────╢" << G4endl;
    G4cout << "║ DÉTECTEUR KERMA DANS L'AIR:                               ║" << G4endl;
    G4cout << "║ • Position   : z = " << kerma_position_z/cm<<"cm          ║" << G4endl;
    G4cout << "║ • Géométrie  : Sphère d'air                               ║" << G4endl;
    G4cout << "║ • Rayon      : " << kerma_radius/cm << " cm               ║" << G4endl;
    G4cout << "║ • Volume     : " << kerma_volume/cm3 << " cm³             ║" << G4endl;
    G4cout << "║ • Densité air: " << air_density/(mg/cm3) << " mg/cm³      ║" << G4endl;
    G4cout << "║ • Masse      : " << kerma_mass/mg << " mg                 ║" << G4endl;
    G4cout << "║ • Couleur    : Cyan                                       ║" << G4endl;
    G4cout << "║                                                           ║" << G4endl;
    G4cout << "╚═══════════════════════════════════════════════════════════╝\n" << G4endl;

    return physWorld;
}
