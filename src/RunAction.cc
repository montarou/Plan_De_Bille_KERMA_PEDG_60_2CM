#include "RunAction.hh"

#include "G4Run.hh"
#include "G4RunManager.hh"
#include "G4AnalysisManager.hh"
#include "G4SystemOfUnits.hh"
#include <cmath>

RunAction::RunAction()
: G4UserRunAction(),
  fKermaTotalEnergy(0.),
  fKermaTotalEnergy2(0.),
  fKermaMass(0.),
  fKermaRadius(0.5*cm),
  // MODIFIÉ : z = 21.5 cm (était 20 cm) pour plaque épaisseur 2 cm
  fKermaPosition(21.5*cm),
  fKermaEventCount(0),
  fKermaFluenceTotal(0.),
  fKermaFluenceCount(0),
  fKermaForcedTotal(0.),
  fKermaForcedCount(0),
  fActivity4pi(44000.0),
  fConeAngle(60.0*deg),
  fTotalPrimariesGenerated(0),
  fTotalEventsWithZeroGamma(0),
  fTotalTransmitted(0),
  fTotalAbsorbed(0),
  fOutputFileName("billes_output")
{

    // ═══════════════════════════════════════════════════════════════
    // CONFIGURATION DE G4AnalysisManager
    // ═══════════════════════════════════════════════════════════════
    auto analysisManager = G4AnalysisManager::Instance();
    analysisManager->SetDefaultFileType("root");
    analysisManager->SetVerboseLevel(1);
    analysisManager->SetNtupleMerging(true);

    G4cout << "\n╔════════════════════════════════════════════════════════════╗" << G4endl;
    G4cout << "║  RunAction initialized with " << analysisManager->GetType() << G4endl;
    G4cout << "║  Output file: " << fOutputFileName << ".root" << G4endl;
    G4cout << "╚════════════════════════════════════════════════════════════╝\n" << G4endl;
}

RunAction::~RunAction()
{}

void RunAction::BeginOfRunAction(const G4Run* run)
{
    G4cout << "### Run " << run->GetRunID() << " start." << G4endl;

    // ═══════════════════════════════════════════════════════════════
    // RESET DES COMPTEURS
    // ═══════════════════════════════════════════════════════════════
    fKermaTotalEnergy = 0.;
    fKermaTotalEnergy2 = 0.;
    fKermaEventCount = 0;
    fKermaFluenceTotal = 0.;
    fKermaFluenceCount = 0;
    fKermaForcedTotal = 0.;
    fKermaForcedCount = 0;
    fTotalPrimariesGenerated = 0;
    fTotalEventsWithZeroGamma = 0;
    fTotalTransmitted = 0;
    fTotalAbsorbed = 0;

    // ═══════════════════════════════════════════════════════════════
    // CALCUL DE LA MASSE DU DÉTECTEUR KERMA
    // ═══════════════════════════════════════════════════════════════
    G4double kerma_volume = (4.0/3.0) * M_PI * std::pow(fKermaRadius, 3);
    G4double air_density = 1.205e-3 * g/cm3;  // Air à 20°C, 1 atm
    fKermaMass = kerma_volume * air_density;

    // ═══════════════════════════════════════════════════════════════
    // CRÉATION DES HISTOGRAMMES ET NTUPLES
    // ═══════════════════════════════════════════════════════════════
    auto analysisManager = G4AnalysisManager::Instance();

    // Ouvrir le fichier de sortie
    analysisManager->OpenFile(fOutputFileName);

    // ───────────────────────────────────────────────────────────────
    // HISTOGRAMME 0 : Nombre de gammas primaires par événement
    // ───────────────────────────────────────────────────────────────
    analysisManager->CreateH1("nGammasPerEvent",
                              "Number of primary gammas per event;N_{#gamma};Counts",
                              15, -0.5, 14.5);

    // ───────────────────────────────────────────────────────────────
    // HISTOGRAMME 1 : Spectre des énergies générées
    // ───────────────────────────────────────────────────────────────
    analysisManager->CreateH1("energySpectrum",
                              "Energy spectrum of generated gammas;E (keV);Counts",
                              1500, 0., 1500.);

    // ───────────────────────────────────────────────────────────────
    // HISTOGRAMME 2 : Énergie totale par événement
    // ───────────────────────────────────────────────────────────────
    analysisManager->CreateH1("totalEnergyPerEvent",
                              "Total primary energy per event;E_{tot} (keV);Counts",
                              500, 0., 5000.);

    // ───────────────────────────────────────────────────────────────
    // HISTOGRAMME 3 : Nombre de gammas transmis par événement
    // ───────────────────────────────────────────────────────────────
    analysisManager->CreateH1("nTransmittedPerEvent",
                              "Number of transmitted gammas per event;N_{trans};Counts",
                              15, -0.5, 14.5);

    // ───────────────────────────────────────────────────────────────
    // HISTOGRAMME 4 : Nombre de gammas absorbés par événement
    // ───────────────────────────────────────────────────────────────
    analysisManager->CreateH1("nAbsorbedPerEvent",
                              "Number of absorbed gammas per event;N_{abs};Counts",
                              15, -0.5, 14.5);

    // ───────────────────────────────────────────────────────────────
    // HISTOGRAMME 5 : Dépôt d'énergie kerma par événement
    // ───────────────────────────────────────────────────────────────
    analysisManager->CreateH1("kermaPerEvent",
                              "Kerma energy deposit per event;E_{kerma} (keV);Counts",
                              200, 0., 100.);

    // ───────────────────────────────────────────────────────────────
    // HISTOGRAMME 2D : Corrélation nombre de gammas vs énergie totale
    // ───────────────────────────────────────────────────────────────
    analysisManager->CreateH2("nGammas_vs_totalEnergy",
                              "Number of gammas vs Total energy;N_{#gamma};E_{tot} (keV)",
                              15, -0.5, 14.5,
                              100, 0., 5000.);

    // ───────────────────────────────────────────────────────────────
    // NTUPLE 0 : Informations par événement
    // ───────────────────────────────────────────────────────────────
    analysisManager->CreateNtuple("EventData", "Event-level data");
    analysisManager->CreateNtupleIColumn("eventID");           // Col 0
    analysisManager->CreateNtupleIColumn("nPrimaries");        // Col 1
    analysisManager->CreateNtupleDColumn("totalEnergy");       // Col 2 (keV)
    analysisManager->CreateNtupleIColumn("nTransmitted");      // Col 3
    analysisManager->CreateNtupleIColumn("nAbsorbed");         // Col 4
    analysisManager->CreateNtupleIColumn("nScattered");        // Col 5
    analysisManager->CreateNtupleIColumn("nSecondaries");      // Col 6
    analysisManager->CreateNtupleDColumn("kermaDeposit");      // Col 7 (keV)
    analysisManager->FinishNtuple();

    // ───────────────────────────────────────────────────────────────
    // NTUPLE 1 : Informations par gamma primaire
    // ───────────────────────────────────────────────────────────────
    analysisManager->CreateNtuple("GammaData", "Primary gamma data");
    analysisManager->CreateNtupleIColumn("eventID");           // Col 0
    analysisManager->CreateNtupleIColumn("gammaIndex");        // Col 1
    analysisManager->CreateNtupleDColumn("energyInitial");     // Col 2 (keV)
    analysisManager->CreateNtupleDColumn("energyUpstream");    // Col 3 (keV)
    analysisManager->CreateNtupleDColumn("energyDownstream");  // Col 4 (keV)
    analysisManager->CreateNtupleDColumn("theta");             // Col 5 (deg)
    analysisManager->CreateNtupleDColumn("phi");               // Col 6 (deg)
    analysisManager->CreateNtupleIColumn("detectedUpstream");  // Col 7 (0/1)
    analysisManager->CreateNtupleIColumn("detectedDownstream");// Col 8 (0/1)
    analysisManager->CreateNtupleIColumn("transmitted");       // Col 9 (0/1)
    analysisManager->FinishNtuple();

    G4cout << "\n╔════════════════════════════════════════════════════════════╗" << G4endl;
    G4cout << "║  HISTOGRAMMES ET NTUPLES CRÉÉS                             ║" << G4endl;
    G4cout << "╠════════════════════════════════════════════════════════════╣" << G4endl;
    G4cout << "║  H1[0] : nGammasPerEvent      - Distribution N_gamma       ║" << G4endl;
    G4cout << "║  H1[1] : energySpectrum       - Spectre des énergies       ║" << G4endl;
    G4cout << "║  H1[2] : totalEnergyPerEvent  - Énergie totale/event       ║" << G4endl;
    G4cout << "║  H1[3] : nTransmittedPerEvent - N transmis/event           ║" << G4endl;
    G4cout << "║  H1[4] : nAbsorbedPerEvent    - N absorbés/event           ║" << G4endl;
    G4cout << "║  H1[5] : kermaPerEvent        - Dépôt kerma/event          ║" << G4endl;
    G4cout << "║  H2[0] : nGammas_vs_totalEnergy - Corrélation 2D           ║" << G4endl;
    G4cout << "╠════════════════════════════════════════════════════════════╣" << G4endl;
    G4cout << "║  Ntuple[0] : EventData  - 1 entrée par événement           ║" << G4endl;
    G4cout << "║  Ntuple[1] : GammaData  - 1 entrée par gamma primaire      ║" << G4endl;
    G4cout << "╚════════════════════════════════════════════════════════════╝\n" << G4endl;

}

void RunAction::RecordEventStatistics(G4int nPrimaries,
                                      const std::vector<G4double>& primaryEnergies,
                                      G4int nTransmitted,
                                      G4int nAbsorbed,
                                      G4double kermaDeposit)
{
    auto analysisManager = G4AnalysisManager::Instance();

    // ═══════════════════════════════════════════════════════════════
    // MISE À JOUR DES COMPTEURS GLOBAUX
    // ═══════════════════════════════════════════════════════════════
    fTotalPrimariesGenerated += nPrimaries;
    fTotalTransmitted += nTransmitted;
    fTotalAbsorbed += nAbsorbed;
    if (nPrimaries == 0) {
          fTotalEventsWithZeroGamma++;
    }

    // ═══════════════════════════════════════════════════════════════
    // REMPLISSAGE DES HISTOGRAMMES
    // ═══════════════════════════════════════════════════════════════


    // H0 : Nombre de gammas par événement
    analysisManager->FillH1(0, nPrimaries);

    // H1 : Spectre des énergies (une entrée par gamma)
    G4double totalEnergy = 0.;
    for (const auto& energy : primaryEnergies) {
        analysisManager->FillH1(1, energy/keV);
        totalEnergy += energy;
    }

    // H2 : Énergie totale par événement
    analysisManager->FillH1(2, totalEnergy/keV);

    // H3 : Nombre de transmis par événement
    analysisManager->FillH1(3, nTransmitted);

    // H4 : Nombre d'absorbés par événement
    analysisManager->FillH1(4, nAbsorbed);

    // H5 : Dépôt kerma par événement
    analysisManager->FillH1(5, kermaDeposit/keV);

    // H2D : Corrélation
    analysisManager->FillH2(0, nPrimaries, totalEnergy/keV);
}

void RunAction::AddKermaEnergy(G4double edep)
{
    fKermaTotalEnergy += edep;
    fKermaTotalEnergy2 += edep * edep;
    if (edep > 0) fKermaEventCount++;
}

void RunAction::AddKermaFluence(G4double fluenceContrib)
{
    fKermaFluenceTotal += fluenceContrib;
    fKermaFluenceCount++;
}

void RunAction::AddKermaEnergyForced(G4double forcedDeposit)
{
    fKermaForcedTotal += forcedDeposit;
    fKermaForcedCount++;
}

void RunAction::EndOfRunAction(const G4Run* run)
{
    G4int nofEvents = run->GetNumberOfEvent();
    if (nofEvents == 0) {
        G4cout << "\n### Run ended: No events processed.\n" << G4endl;
        return;
    }

    // ═══════════════════════════════════════════════════════════════
    // FERMETURE DU FICHIER D'ANALYSE
    // ═══════════════════════════════════════════════════════════════
    auto analysisManager = G4AnalysisManager::Instance();
    analysisManager->Write();
    analysisManager->CloseFile();

    // ═══════════════════════════════════════════════════════════════
    // CALCUL DES STATISTIQUES FINALES
    // ═══════════════════════════════════════════════════════════════
    G4double meanGammasPerEvent = (G4double)fTotalPrimariesGenerated / nofEvents;
    G4double fractionZeroGamma = (G4double)fTotalEventsWithZeroGamma / nofEvents * 100.;

    G4double transmissionRate = 0.;
    G4double absorptionRate = 0.;
    if (fTotalPrimariesGenerated > 0) {
        transmissionRate = (G4double)fTotalTransmitted / fTotalPrimariesGenerated * 100.;
        absorptionRate = (G4double)fTotalAbsorbed / fTotalPrimariesGenerated * 100.;
    }

    // Calcul du kerma (méthode 1)
    G4double meanKermaPerEvent = fKermaTotalEnergy / nofEvents;
    G4double kermaGy = (fKermaTotalEnergy / fKermaMass) / gray;

    // Variance et erreur sur le kerma
    G4double variance = 0.;
    if (nofEvents > 1) {
        variance = (fKermaTotalEnergy2 / nofEvents) -
        std::pow(fKermaTotalEnergy / nofEvents, 2);
        variance = std::max(variance, 0.);
    }
    G4double stdDev = std::sqrt(variance);
    G4double stdError = stdDev / std::sqrt(nofEvents);

    // ═══════════════════════════════════════════════════════════════
    // CALCUL DU DÉBIT DE KERMA NORMALISÉ (Méthode 1 : dépôt d'énergie)
    // ═══════════════════════════════════════════════════════════════
    // Fraction d'angle solide du cône
    G4double solidAngleFraction = (1.0 - std::cos(fConeAngle)) / 2.0;

    // Activité dans le cône (Bq)
    G4double activityCone = fActivity4pi * solidAngleFraction;

    // Temps simulé (secondes) = nombre d'événements / activité du cône
    G4double simulatedTime_s = (G4double)nofEvents / activityCone;
    G4double simulatedTime_h = simulatedTime_s / 3600.0;

    // Kerma total en Gy (conversion keV -> J, mg -> kg)
    G4double kermaTotal_Gy = (fKermaTotalEnergy / keV) * 1.602e-16 / (fKermaMass / kg);

    // Débit de Kerma en Gy/s puis nGy/h
    G4double kermaRate_GyPerS = kermaTotal_Gy / simulatedTime_s;
    G4double kermaRate_nGyPerH = kermaRate_GyPerS * 3600.0 * 1.0e9;

    // Erreur statistique sur le débit (nGy/h)
    G4double convergence = (meanKermaPerEvent > 0) ? stdError / meanKermaPerEvent * 100. : 0.;
    G4double kermaRateError_nGyPerH = kermaRate_nGyPerH * convergence / 100.;

    // ═══════════════════════════════════════════════════════════════
    // CALCUL DU DÉBIT DE KERMA PAR MÉTHODE FLUENCE (nGy/h) (Méthode 2)
    // Maintenant fKermaFluenceTotal contient E × L × μ_en/ρ × ρ (en keV)
    // Le calcul est identique à la méthode 1bis
    // ═══════════════════════════════════════════════════════════════
    G4double kermaFluence_Gy = (fKermaFluenceTotal / fKermaMass) / gray;
    G4double kermaRateFluence_GyPerS = kermaFluence_Gy / simulatedTime_s;
    G4double kermaRateFluence_nGyPerH = kermaRateFluence_GyPerS * 3600.0 * 1.0e9;

    G4double convergenceFluence = (fKermaFluenceCount > 0) ?
    100.0 / std::sqrt((G4double)fKermaFluenceCount) : 0.;
    G4double kermaRateFluenceError_nGyPerH = kermaRateFluence_nGyPerH * convergenceFluence / 100.;

    // ═══════════════════════════════════════════════════════════════
    // CALCUL DU DÉBIT DE KERMA PAR FORÇAGE (Méthode 1bis)
    // ═══════════════════════════════════════════════════════════════
    G4double kermaForced_Gy = (fKermaForcedTotal / fKermaMass) / gray;
    G4double kermaRateForced_GyPerS = kermaForced_Gy / simulatedTime_s;
    G4double kermaRateForced_nGyPerH = kermaRateForced_GyPerS * 3600.0 * 1.0e9;

    G4double convergenceForced = (fKermaForcedCount > 0) ?
    100.0 / std::sqrt((G4double)fKermaForcedCount) : 0.;
    G4double kermaRateForcedError_nGyPerH = kermaRateForced_nGyPerH * convergenceForced / 100.;

    // ═══════════════════════════════════════════════════════════════
    // AFFICHAGE DU RÉSUMÉ
    // ═══════════════════════════════════════════════════════════════
    G4cout << "\n";
    G4cout << "╔═══════════════════════════════════════════════════════════════════╗\n";
    G4cout << "║                         RUN SUMMARY                               ║\n";
    G4cout << "╠═══════════════════════════════════════════════════════════════════╣\n";
    G4cout << "║  Number of events processed: " << nofEvents << G4endl;
    G4cout << "╠═══════════════════════════════════════════════════════════════════╣\n";
    G4cout << "║  PRIMARY GAMMA GENERATION STATISTICS:                             ║\n";
    G4cout << "║    Total gammas generated     : " << fTotalPrimariesGenerated << G4endl;
    G4cout << "║    Mean gammas per event      : " << meanGammasPerEvent << G4endl;
    G4cout << "║    Expected (theory)          : 1.924" << G4endl;
    G4cout << "║    Events with 0 gamma        : " << fTotalEventsWithZeroGamma
    << " (" << fractionZeroGamma << "%)" << G4endl;
    G4cout << "║    Expected P(N=0)            : ~11,7%" << G4endl;
    G4cout << "╠═══════════════════════════════════════════════════════════════════╣\n";
    G4cout << "║  TRANSMISSION STATISTICS:                                         ║\n";
    G4cout << "║    Gammas transmitted         : " << fTotalTransmitted
    << " (" << transmissionRate << "%)" << G4endl;
    G4cout << "║    Gammas absorbed            : " << fTotalAbsorbed
    << " (" << absorptionRate << "%)" << G4endl;
    G4cout << "╠═══════════════════════════════════════════════════════════════════╣\n";
    G4cout << "║  KERMA IN AIR (z = " << fKermaPosition/cm << " cm):               ║\n";
    G4cout << "║    Detector radius            : " << fKermaRadius/cm << " cm" << G4endl;
    G4cout << "║    Detector mass              : " << fKermaMass/mg << " mg" << G4endl;
    G4cout << "║    Total energy deposited     : " << fKermaTotalEnergy/keV << " keV" << G4endl;
    G4cout << "║    Mean per event             : " << meanKermaPerEvent/keV << " keV" << G4endl;
    G4cout << "║    Events with deposit        : " << fKermaEventCount << G4endl;
    G4cout << "║    Kerma                      : " << kermaGy << " Gy" << G4endl;
    G4cout << "║    Statistical error          : " << stdError/keV << " keV/event" << G4endl;
    G4cout << "╠═══════════════════════════════════════════════════════════════════╣\n";
    G4cout << "║  *** MÉTHODE 1 : DÉPÔT D'ÉNERGIE (Monte Carlo) ***                ║\n";
    G4cout << "║    Total energy deposited     : " << fKermaTotalEnergy/keV << " keV" << G4endl;
    G4cout << "║    Events with deposit        : " << fKermaEventCount << G4endl;
    G4cout << "║    Kerma rate                 : " << kermaRate_nGyPerH << " nGy/h" << G4endl;
    G4cout << "║    Statistical error          : ±" << kermaRateError_nGyPerH << " nGy/h ("
    << convergence << "%)" << G4endl;
    G4cout << "╠═══════════════════════════════════════════════════════════════════╣\n";
    G4cout << "║  *** MÉTHODE 1bis : FORÇAGE D'INTERACTION ***                     ║\n";
    G4cout << "║    Gammas avec forçage        : " << fKermaForcedCount << G4endl;
    G4cout << "║    Énergie forcée totale      : " << fKermaForcedTotal/keV << " keV" << G4endl;
    G4cout << "║    Kerma rate                 : " << kermaRateForced_nGyPerH << " nGy/h" << G4endl;
    G4cout << "║    Statistical error          : ±" << kermaRateForcedError_nGyPerH << " nGy/h ("
    << convergenceForced << "%)" << G4endl;
    G4cout << "╠═══════════════════════════════════════════════════════════════════╣\n";
    G4cout << "║  *** MÉTHODE 2 : FLUENCE × μ_en/ρ ***                             ║\n";
    G4cout << "║    Gammas traversant          : " << fKermaFluenceCount << G4endl;
    G4cout << "║    Σ(E × μ_en/ρ)              : " << fKermaFluenceTotal << " keV·cm²/g" << G4endl;
    G4cout << "║    Kerma rate                 : " << kermaRateFluence_nGyPerH << " nGy/h" << G4endl;
    G4cout << "║    Statistical error          : ±" << kermaRateFluenceError_nGyPerH << " nGy/h ("
    << convergenceFluence << "%)" << G4endl;
    G4cout << "╠═══════════════════════════════════════════════════════════════════╣\n";
    G4cout << "║  *** MÉTHODE 2 : FLUENCE × COEFFICIENTS (μ_en/ρ) ***              ║\n";
    G4cout << "║    Gammas traversant          : " << fKermaFluenceCount << G4endl;
    G4cout << "║    Σ(E × μ_en/ρ)              : " << fKermaFluenceTotal << " keV·cm²/g" << G4endl;
    G4cout << "║    Kerma (cumulated)          : " << kermaFluence_Gy << " Gy" << G4endl;
    G4cout << "║    Kerma rate                 : " << kermaRateFluence_nGyPerH << " nGy/h" << G4endl;
    G4cout << "║    Statistical error          : " << kermaRateFluenceError_nGyPerH << " nGy/h (" << convergenceFluence << "%)" << G4endl;
    G4cout << "╠═══════════════════════════════════════════════════════════════════╣\n";
    G4cout << "║    Expected (theory)          : 146 nGy/h (0.146 µGy/h)           ║\n";
    G4cout << "╠═══════════════════════════════════════════════════════════════════╣\n";
    G4cout << "║  OUTPUT FILE: " << fOutputFileName << ".root" << G4endl;
    G4cout << "╚═══════════════════════════════════════════════════════════════════╝\n";
    G4cout << G4endl;
}

