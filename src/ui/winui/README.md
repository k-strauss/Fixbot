

## Contrat de navigation C++

`NavigationSection.h` definit les destinations sous forme d'enum C++ et
centralise la conversion des tags XAML. La fenetre utilise ce contrat plutot
que de comparer plusieurs chaines directement dans le gestionnaire
d'evenement. Une destination inconnue affiche maintenant un message explicite.


## Separation du contenu de navigation

`NavigationContent.h` regroupe maintenant les titres et descriptions associes
aux destinations. `MainWindow.xaml.cpp` se limite a lire la destination et a
presenter ce contenu. Le contrat reste en C++ et ne lance encore aucun scanner
ni aucune reparation : le raccordement aux services sera fait apres la creation
des pages et de leurs etats de chargement.

Aucune compilation n'est lancee pendant les phases de developpement. Le
workflow Windows est conserve pour une execution manuelle lors de la phase
finale uniquement.


## Pont asynchrone vers le service de diagnostic

`DiagnosticController.h/.cpp` fournit maintenant un adaptateur C++ entre le
futur écran WinUI et `FixBot::RunDiagnostics`. Il exécute le service dans un
thread de travail, expose une demande d'annulation et renvoie la progression
ainsi que le rapport via le `DispatcherQueue` du thread UI. Les scanners
historiques restent annulables uniquement entre leurs étapes. Le contrôleur
est ajouté au projet WinUI avec les sources C++ de diagnostic et leurs
bibliothèques Windows. Il reste à l'utiliser dans une vraie page Diagnostic.


## Premiere page WinUI fonctionnelle : Diagnostic

`DiagnosticPage.xaml` et ses fichiers C++ affichent les commandes de lancement
et d'annulation, l'etat de progression et le rapport final. La page utilise
`DiagnosticController`, conservee en cache lors de la navigation, et le
service C++ existant. Les rappels de progression et de fin sont renvoyes au
thread UI. L'annulation reste cooperative entre les etapes des scanners.
Cette page n'a pas encore ete compilee ni executee ; la validation est
volontairement reservee a la phase finale.


## Pages de navigation WinUI

Les quatre destinations du menu ouvrent maintenant chacune une page XAML :
`DashboardPage`, `DiagnosticPage`, `RepairsPage` et
`AdviceHistoryPage`. Le tableau de bord est la page d'accueil. La page
Diagnostic est deja raccordee au service C++ asynchrone ; les trois autres
pages disposent de leur structure graphique et seront connectees aux
fonctionnalites dans les phases 5, 7 et 8. Elles ne remplacent ni ne suppriment
les modules existants.


## Stabilisation de l'etape 4

Le tableau de bord est maintenant selectionne comme destination initiale du
menu. Le controleur de diagnostic remet son indicateur d'execution a zero si
la creation du thread de travail echoue, afin de ne pas bloquer l'interface
sur un faux etat « en cours ». Ces ajustements sont des protections de code
revues statiquement ; ils n'ont pas ete compiles ni executes.


## Navigation WinUI : conservation des pages

Les quatre pages WinUI utilisent maintenant `NavigationCacheMode="Required"` afin de conserver leur instance et leur etat lors des changements de rubrique. La fenetre evite une seconde navigation initiale si le menu a deja charge sa destination. Le gestionnaire ignore proprement les tags inconnus ; l'ancien helper de contenu provisoire a ete retire. Aucun service de reparation ou d'historique n'est declare connecte par ce changement.


## Protection de la duree de vie de la page Diagnostic

Les rappels asynchrones de progression et de fin ne capturent plus directement un pointeur brut vers la page. Ils utilisent une reference faible C++/WinRT et ignorent le rappel si la page n'existe plus au moment de son execution. Cela evite qu'un message poste dans le DispatcherQueue tente de mettre a jour une page detruite. La validation de compilation et d'execution reste reportee a la phase finale.


## Duree de vie de la fenetre principale

`App` conserve maintenant une reference forte vers la fenetre WinUI principale
au lieu de la creer dans une variable locale a `OnLaunched`. La fenetre reste
ainsi rattachee a l'application apres le retour de la methode de lancement.
Cette correction de cycle de vie a ete revue statiquement ; aucun build n'a
ete lance pendant l'etape 4.


## Gestion des erreurs de demarrage WinUI

Le point d'entree WinUI intercepte maintenant les erreurs C++/WinRT et les
exceptions inattendues pendant l'initialisation de l'application. Un message
d'erreur natif est affiche au lieu de laisser l'echec de demarrage sans
explication. Ce changement est relu statiquement et n'a pas ete compile.


## Contrats de lancement et d'erreur du diagnostic

`DiagnosticController::Start` retourne maintenant un booléen : un second
lancement est refusé explicitement et la page restaure ses commandes au lieu
de rester dans un état de chargement trompeur. Les erreurs inattendues du
service sont stockées dans `DiagnosticReport::error`, séparément des conseils,
puis affichées dans une section dédiée du rapport. Les exceptions de démarrage
(DispatcherQueue ou création du thread) restent traitées par la page. Ces
changements ont été relus statiquement uniquement ; aucune compilation n'a
été lancée.


La page Diagnostic couvre aussi les exceptions inattendues au démarrage du contrôleur : les commandes et l'indicateur de progression sont restaurés et un message explicite est affiché. La vérification reste statique jusqu'à la phase finale.


## Remontee des erreurs de lecture disque

Le service verifie maintenant le statut renvoye par GetDiskInformation. Si le volume Windows ne peut pas etre interroge, son message est conserve dans DiagnosticReport::diskWarning et ajoute au rapport sous forme d'avertissement. Les autres scanners continuent afin de fournir les informations encore accessibles. Ce controle a ete relu statiquement ; aucune compilation n'a ete lancee avant la phase finale.


## Phase 4 : socle WinUI 3 termine

La structure WinUI 3 est maintenant complete pour la migration de l'interface : point d'entree C++/WinRT, conservation de la fenetre principale, NavigationView et routage vers Dashboard, Diagnostic, Reparations et Conseils/Historique. La page Diagnostic est reliee au service C++ asynchrone avec progression, annulation cooperative, rapport et messages d'erreur. Le projet MSBuild reference les pages XAML, leurs fichiers C++ et les modules requis. Une revue statique a corrige l'inclusion manquante de NavigationSection.h dans MainWindow.xaml.cpp. Le tableau de bord, les reparations et l'historique seront rendus fonctionnels dans leurs phases dediees. Aucune compilation n'a ete lancee : elle reste reservee a la phase finale.


## Phase 5 : tableau de bord raccorde

La page `DashboardPage` est maintenant connectee au service C++ `GetDashboardSnapshot`. Elle affiche le volume Windows (espace total, utilise, libre et occupation), la RAM physique (totale, utilisee, disponible et occupation) et les cinq processus les plus consommateurs. Le controleur `DashboardController` execute les lectures hors du thread UI puis transmet les donnees par `DispatcherQueue`. Les lectures sont locales et en lecture seule. Une erreur disque ou RAM est indiquee sans masquer les autres mesures disponibles. Les nouveaux fichiers sont references dans le projet MSBuild WinUI. La compilation et les essais restent reportes a la phase finale.

## Phase 6 : resultats de diagnostic detailles

La page `DiagnosticPage` affiche maintenant chaque famille de resultats dans sa propre carte : stockage, RAM, processus, programmes au demarrage, pilotes/peripheriques, fichiers temporaires, conseils et erreurs. Elle conserve le lancement asynchrone, l'indicateur de progression et l'annulation cooperative du `DiagnosticController`. Les resultats obtenus avant une annulation restent affiches. Aucun traitement de reparation n'est lance par cette page. La compilation et les tests restent reportes a la phase finale.

## Phase 7 : centre de reparations connecte

La page `RepairsPage` propose trois groupes d'actions : Corbeille, fichiers temporaires et programmes au demarrage. Chaque commande ouvre une confirmation avant de lancer l'action C++ en arriere-plan via `RepairController`. Les commandes sont desactivees pendant l'operation ; le resultat et l'etat d'ecriture dans l'historique local sont affiches. Pour le demarrage, l'utilisateur doit saisir le nom exact de la valeur a desactiver ou restaurer. Le code reutilise les protections du module historique et n'ajoute pas de suppression plus large. Compilation et tests reserves a la phase finale.


## Phase 8 : conseils et historique raccordes

La page `AdviceHistoryPage` est maintenant connectee a `AdviceHistoryController`. Elle peut relancer une analyse locale pour obtenir des conseils actualises, ou relire independamment les 25 evenements les plus recents. Le controleur travaille hors du thread UI et renvoie le resultat via `DispatcherQueue`. Les conseils restent produits par le moteur C++ a regles locales, sans IA distante ni reseau. L'analyse enregistre son rapport selon le comportement existant ; l'interface signale si cet enregistrement echoue. Compilation et essais reserves a la phase finale.


## Etape 9 : finition visuelle

Les ressources partagees de App.xaml harmonisent les titres et cartes et fournissent des couleurs pour les modes clair et sombre. Le selecteur Apparence de MainWindow applique le choix systeme, clair ou sombre a l'interface. Les pages utilisent les styles communs, le defilement vertical, des raccourcis clavier et des proprietes d'accessibilite pour les commandes, les progressions et les messages d'etat. Aucune compilation ni execution n'a ete lancee ; la validation reste reservee a la phase finale.
