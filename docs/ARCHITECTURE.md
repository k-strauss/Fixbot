

## Contrat de navigation WinUI

`src/ui/winui/NavigationSection.h` centralise les destinations de navigation
sous forme d'enum C++ et la conversion des tags XAML. Le code de la fenetre
traite les destinations par switch et signale les tags inconnus. Cette petite
frontiere typee prepare la separation entre navigation, pages et services
applicatifs sans modifier les modules systeme existants.


## Contrat de contenu de navigation WinUI

`src/ui/winui/NavigationContent.h` associe chaque destination typee a un titre
et une description. La fenetre consomme ce contrat et ne contient plus les
textes propres aux sections. Cette separation est une etape intermediaire vers
des pages WinUI autonomes ; elle ne declenche aucun diagnostic ou traitement
systeme. La compilation reste reportee a la phase finale.


## Adaptateur asynchrone WinUI / diagnostic

`src/ui/winui/DiagnosticController` encapsule l'appel au service
`FixBot::RunDiagnostics` dans un thread de travail. Les notifications de
progression et le rapport final sont planifiés sur le `DispatcherQueue` UI ;
la demande d'annulation est transmise au service existant. L'adaptateur ne
rend pas les scanners historiques interruptibles au milieu d'un appel. Le
projet MSBuild WinUI référence maintenant le service de diagnostic, les
informations système et les modules requis. L'adaptateur n'est pas encore
raccordé à une page : cela sera fait avec la construction de l'écran Diagnostic.


## Page Diagnostic WinUI

`src/ui/winui/DiagnosticPage` est la premiere page reliee au coeur applicatif.
Elle utilise `DiagnosticController` pour executer `RunDiagnostics` hors du
thread UI, recevoir les notifications sur le `DispatcherQueue` et afficher le
rapport final. La page est mise en cache par la navigation pour conserver le
controleur pendant les changements de section. L'annulation est cooperative
entre les etapes des scanners. La compilation et les essais d'execution sont
reportes a la phase finale conformement au processus du projet.


## Pages WinUI et navigation

Le menu WinUI route maintenant vers quatre pages XAML dediees :
`DashboardPage`, `DiagnosticPage`, `RepairsPage` et
`AdviceHistoryPage`. La page Dashboard est la destination initiale. La page
Diagnostic utilise le service asynchrone existant. Les autres pages posent les
points d'entree UI, sans encore appeler les services metier : leur integration
est planifiee respectivement aux phases 5, 7 et 8. La version Win32 et ses
modules sont conserves pendant cette migration.


## Robustesse du lancement asynchrone WinUI

Le controleur de diagnostic restaure son indicateur `running` si la creation
du thread de travail echoue. La navigation XAML selectionne explicitement le
tableau de bord comme destination initiale. Ces protections ont ete ajoutees
sans lancer de compilation ; leur validation technique est reservee a la
phase finale.


## Navigation WinUI : conservation des pages

Les quatre pages WinUI utilisent maintenant `NavigationCacheMode="Required"` afin de conserver leur instance et leur etat lors des changements de rubrique. La fenetre evite une seconde navigation initiale si le menu a deja charge sa destination. Le gestionnaire ignore proprement les tags inconnus ; l'ancien helper de contenu provisoire a ete retire. Aucun service de reparation ou d'historique n'est declare connecte par ce changement.


## Protection de la duree de vie de la page Diagnostic

Les rappels asynchrones de progression et de fin ne capturent plus directement un pointeur brut vers la page. Ils utilisent une reference faible C++/WinRT et ignorent le rappel si la page n'existe plus au moment de son execution. Cela evite qu'un message poste dans le DispatcherQueue tente de mettre a jour une page detruite. La validation de compilation et d'execution reste reportee a la phase finale.


## Duree de vie de la fenetre WinUI

L'objet `App` conserve une reference forte `Microsoft::UI::Xaml::Window` vers
la fenetre principale. `OnLaunched` affecte la fenetre a ce membre puis
l'active ; elle ne depend donc plus d'une variable locale detruite au retour
de la methode. Cette correction est revue statiquement et reste a confirmer
lors de la compilation finale.


## Gestion des echecs au demarrage WinUI

`src/ui/winui/main.cpp` entoure l'initialisation WinRT et le lancement de
l'application d'une gestion d'exceptions. Une `hresult_error` affiche son
message via une boite de dialogue Windows ; les autres exceptions affichent
un message generique. Le point d'entree retourne ensuite un code d'erreur.
Cette modification est une revue de robustesse statique, a confirmer lors de
la compilation et des essais de la phase finale.


## Contrat de résultat du contrôleur Diagnostic

`DiagnosticController::Start` indique désormais explicitement si le travail a
été démarré ou refusé parce qu'un diagnostic est déjà actif. Les erreurs
inattendues sont portées par `DiagnosticReport::error` et non plus mélangées
au texte des conseils. La page affiche ces erreurs dans une section dédiée et
rétablit son état de commande si le démarrage est refusé. Vérification statique
uniquement ; la compilation reste réservée à la phase finale.


La page Diagnostic rétablit maintenant son état visuel aussi lorsqu'une exception inattendue (autre qu'une erreur C++/WinRT) survient au démarrage. Aucun build n'a été exécuté ; la validation est reportée à la phase finale.


## Remontee des erreurs de lecture du disque

GetDiskInformation renvoie un SystemInfoResult qui contient un statut structure et un message d'erreur. RunDiagnostics ne jette plus ce statut : si la lecture du volume echoue, le message est copie dans DiagnosticReport::diskWarning et ajoute au texte du rapport. Les autres etapes continuent, ce qui permet de conserver un diagnostic partiel utile. La compilation et les essais restent reportes a la phase finale.


## Cloture de la phase 4

Le socle de l'interface WinUI 3 est structure et relie au service de diagnostic : App et MainWindow, NavigationView, quatre pages XAML, adaptateur asynchrone et retour des resultats sur le DispatcherQueue. Le contrat NavigationSection est explicitement inclus par le gestionnaire de navigation. Les pages non diagnostiques restent des coquilles d'interface jusqu'aux phases fonctionnelles correspondantes. Cette cloture est basee sur une revue statique des fichiers et references du projet ; aucune compilation ou execution n'a ete lancee. La verification effective attend la phase finale.


## Etape 5 : service et page Dashboard

Le contrat `DashboardSnapshot` transporte des mesures numeriques independantes de l'interface. `GetDashboardSnapshot` assemble les donnees du volume Windows, de la memoire physique et le classement des cinq processus les plus gourmands. `DashboardController` execute cette collecte dans un thread de travail et renvoie le resultat au `DispatcherQueue`. `DashboardPage` presente deux cartes de ressources, les processus, les erreurs partielles et un bouton d'actualisation. La collecte est en lecture seule ; elle ne declenche ni reparation ni enregistrement d'historique. Aucun build ou test d'execution n'a ete lance, conformement a la regle de validation finale.

## Etape 6 : presentation detaillee des diagnostics

La page `DiagnosticPage` consomme directement les champs structures de `DiagnosticReport` et les affiche dans des sections distinctes : disque, avertissement disque, RAM, processus, demarrage, pilotes, fichiers temporaires, conseils et erreurs. Le controleur et le service asynchrones existants sont conserves ; la page ne lance pas plusieurs scans concurrents et n'appelle aucune reparation. En cas d'annulation, les champs deja collectes restent presentes et les autres sont marques comme indisponibles. La collecte demeure locale et en lecture seule. La compilation et les essais sont reportes a la phase finale.

## Etape 7 : service et page Reparations

La page `RepairsPage` expose les operations deja disponibles dans `modules/Repair`. `RepairController` centralise leur execution dans un thread de travail et renvoie le resultat au `DispatcherQueue`. L'interface exige une confirmation avant chaque action, bloque les commandes concurrentes et distingue le resultat metier de la persistance dans `HistoryStore`. Les operations restent bornees aux protections existantes : Corbeille avec confirmation, fichiers directement dans les repertoires temporaires et ages d'au moins sept jours, et entrees Run/RunOnce du profil courant avec sauvegarde/restauration. Le projet WinUI inclut explicitement `RepairController.cpp` et `modules/Repair.cpp`. Aucun build ni test n'a ete lance ; la compilation est reportee a la phase finale.


## Etape 8 : service Conseils et historique

`AdviceHistoryController` expose deux operations asynchrones : lecture du journal local via `GetHistoryInformation(25)`, et actualisation des conseils via `RunDiagnostics`. Cette seconde operation relance les scanners existants, reutilise `GetLocalAdvice` (moteur local a regles) et conserve l'enregistrement de l'analyse dans `HistoryStore`. Les resultats sont renvoyes au thread UI par `DispatcherQueue`. L'interface distingue l'indisponibilite des conseils, l'etat de l'historique et l'echec eventuel de sauvegarde. Aucun acces reseau n'est ajoute. Compilation et tests reportes a la phase finale.


## Etape 9 : presentation et accessibilite WinUI

App.xaml definit des ressources communes pour les titres de page, les titres de section et les cartes. Les dictionnaires de theme exposent des couleurs adaptees au mode clair, sombre ou systeme. MainWindow offre un selecteur de theme qui applique RequestedTheme a la racine de l'interface. Les pages reutilisent les styles communs, gardent le defilement vertical et declarent des raccourcis clavier ainsi que des noms et annonces d'accessibilite pour les commandes et etats importants. Cette etape concerne la presentation ; elle ne modifie pas les services C++ ni les actions systeme. Compilation et tests reportes a la phase finale.


## Etape 10 : securisation du journal et revue de compatibilite

`HistoryStore` applique une limite de 8 Mio a la lecture et a l'ajout. Avant
lecture/ecriture, le handle est ouvert sans suivre les points de reanalyse et
l'objet est verifie pour refuser les repertoires et points de reanalyse. Le
dossier local `FixBot` est egalement refuse s'il est un point de reanalyse.
Quand le plafond est atteint, `SaveHistoryEntry` renvoie un echec plutot que
d'agrandir indefiniment le fichier ; aucune rotation ni suppression automatique
n'est effectuee. La cible WinUI declare Windows SDK 10.0.26100.0, minimum
10.0.19041.0, x64, MSVC v143 et C++17. Cette declaration doit etre confirmee
par la compilation finale et des essais sur Windows 10/11. La revue reste
statique ; les limites et risques ouverts sont detailles dans `SECURITY.md`.
