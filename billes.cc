#include "DetectorConstruction.hh"
#include "ActionInitialization.hh"
#include "PhysicsList.hh"

#include "G4RunManager.hh"
#include "G4UImanager.hh"
#include "G4VisExecutive.hh"
#include "G4UIExecutive.hh"

#include <fstream>
#include <iostream>

int main(int argc, char** argv)
{
    // Redirection de G4cout vers output.log
    std::ofstream logFile("output.log");
    std::streambuf* coutBuffer = std::cout.rdbuf();
    std::streambuf* cerrBuffer = std::cerr.rdbuf();
    std::cout.rdbuf(logFile.rdbuf());
    std::cerr.rdbuf(logFile.rdbuf());
    
    // Détection du mode interactif
    G4UIExecutive* ui = nullptr;
    if (argc == 1) {
        ui = new G4UIExecutive(argc, argv);
    }
    
    // Création du run manager en mode SEQUENTIEL (mono-thread)
    G4RunManager* runManager = new G4RunManager;
    
    // Géométrie obligatoire
    runManager->SetUserInitialization(new DetectorConstruction());
    
    // Liste de physique personnalisée (FTFP_BERT + Livermore + StepLimiter)
    runManager->SetUserInitialization(new PhysicsList());
    
    // Initialisation des actions utilisateur
    runManager->SetUserInitialization(new ActionInitialization());
    
    // Initialisation du manager de visualisation
    G4VisManager* visManager = new G4VisExecutive;
    visManager->Initialize();
    
    // Pointeur vers le UI manager
    G4UImanager* UImanager = G4UImanager::GetUIpointer();
    
    if (!ui) {
        // Mode batch
        G4String command = "/control/execute ";
        G4String fileName = argv[1];
        UImanager->ApplyCommand(command+fileName);
    }
    else {
        // Mode interactif
        UImanager->ApplyCommand("/control/execute vis.mac");
        ui->SessionStart();
        delete ui;
    }
    
    delete visManager;
    delete runManager;
    
    // Restaurer les buffers de sortie originaux
    std::cout.rdbuf(coutBuffer);
    std::cerr.rdbuf(cerrBuffer);
    logFile.close();
    
    return 0;
}
