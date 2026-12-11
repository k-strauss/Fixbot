

La navigation WinUI utilise maintenant le contrat C++ type
`src/ui/winui/NavigationSection.h`. Les identifiants de destinations sont
convertis en enum avant l'affichage du contenu ; une destination inconnue est
signalee explicitement. Cela prepare la separation entre navigation, pages et
services applicatifs.


Le contenu descriptif des sections WinUI est maintenant centralise dans
`src/ui/winui/NavigationContent.h`. Le code de la fenetre se concentre sur la
navigation et l'affichage, sans melanger les libelles de chaque section a la
logique de presentation. Les services metier ne sont pas encore connectes a
cette interface.


Un premier pont asynchrone WinUI vers le service de diagnostic C++ est ajouté
dans `src/ui/winui/DiagnosticController.h/.cpp`. Il prépare le transfert de la
progression et du rapport vers le thread d'interface sans exécuter les scanners
dans le thread graphique. Son intégration dans la page Diagnostic reste à
faire.


La premiere page WinUI reliee au moteur existant est ajoutee :
`src/ui/winui/DiagnosticPage.xaml` et son code-behind C++. Elle permet de
lancer un diagnostic, demander son annulation, suivre les etapes et lire le
rapport ainsi que les conseils. Aucun build n'est lance pendant le
 developpement ; la validation reste prevue pour la phase finale.


L'interface WinUI dispose maintenant de pages dediees pour les quatre entrees
de navigation : tableau de bord, diagnostic, reparations, conseils et
historique. Le diagnostic est connecte au moteur C++ ; les autres pages sont
des structures de presentation en attente de leur integration fonctionnelle
aux phases suivantes. Le tableau de bord est affiche au demarrage de WinUI.


Stabilisation supplementaire de WinUI : le tableau de bord est selectionne au
demarrage et le controleur de diagnostic gere maintenant l'echec de creation
du thread de travail sans rester bloque en etat « en cours ». Ces changements
n'ont pas ete compiles, conformement au calendrier de validation finale.


## Navigation WinUI : conservation des pages

Les quatre pages WinUI utilisent maintenant `NavigationCacheMode="Required"` afin de conserver leur instance et leur etat lors des changements de rubrique. La fenetre evite une seconde navigation initiale si le menu a deja charge sa destination. Le gestionnaire ignore proprement les tags inconnus ; l'ancien helper de contenu provisoire a ete retire. Aucun service de reparation ou d'historique n'est declare connecte par ce changement.


## Protection de la duree de vie de la page Diagnostic

Les rappels asynchrones de progression et de fin ne capturent plus directement un pointeur brut vers la page. Ils utilisent une reference faible C++/WinRT et ignorent le rappel si la page n'existe plus au moment de son execution. Cela evite qu'un message poste dans le DispatcherQueue tente de mettre a jour une page detruite. La validation de compilation et d'execution reste reportee a la phase finale.


La duree de vie de la fenetre WinUI principale est maintenant geree par
l'objet `App` : une reference membre conserve la fenetre apres `OnLaunched`,
au lieu de la laisser dans une variable locale. La validation par compilation
reste reservee a la phase finale.


Le lancement de l'application WinUI dispose maintenant d'une gestion des
exceptions : les erreurs C++/WinRT et les erreurs inattendues affichent un
message explicite si l'application ne peut pas demarrer. La compilation reste
reportee a la phase finale.


La page Diagnostic distingue maintenant les erreurs inattendues des conseils :
`DiagnosticReport` possède un champ `error` dédié, affiché séparément. Le
contrôleur retourne aussi explicitement si le lancement a été accepté ; la
page rétablit ses commandes si un lancement est refusé. Ces changements n'ont
pas été compilés, conformément à la règle de compilation unique en phase finale.


La page Diagnostic rétablit maintenant son état visuel aussi lorsqu'une exception inattendue (autre qu'une erreur C++/WinRT) survient au démarrage. Aucun build n'a été exécuté ; la validation est reportée à la phase finale.


## Fiabilite du diagnostic disque

Le service de diagnostic conserve maintenant le message d'erreur renvoye par la lecture du volume Windows. Si cette lecture echoue, le rapport presente un avertissement distinct au lieu de masquer l'echec derriere un rapport disque vide ou ambigu. Les autres etapes du diagnostic continuent. Le point d'entree WinUI inclut aussi explicitement les declarations Windows necessaires a sa boite de dialogue d'erreur. Aucun build n'a ete lance ; la compilation reste reservee a la phase finale.


## Etape 4 terminee : socle WinUI 3

Le socle WinUI 3 est en place sur la branche main : application C++/WinRT, fenetre principale, navigation vers quatre pages, page Diagnostic raccordee au service C++ asynchrone, annulation cooperative, affichage de progression et du rapport. Les pages Dashboard, Reparations et Conseils/Historique sont des points d'entree visuels dont les fonctions seront raccordees dans les phases suivantes. Les modules Win32 existants sont conserves. Une revue statique a aussi corrige l'inclusion explicite du contrat de navigation dans MainWindow.xaml.cpp. Aucun build ni test d'execution n'a ete lance ; la compilation reste exclusivement reservee a la phase finale.


## Etape 5 : tableau de bord WinUI

La page Dashboard affiche maintenant les mesures du volume Windows (total, utilise, libre et pourcentage), la memoire physique (totale, utilisee, disponible et pourcentage) ainsi que les cinq processus les plus consommateurs de RAM. Le bouton Actualiser declenche la collecte dans un thread de travail ; les resultats sont ensuite presentes sur le thread UI. Les lectures sont locales et en lecture seule. Les erreurs de lecture du disque ou de la RAM sont signalees sans empecher l'affichage des autres mesures. Cette etape a ete ajoutee sur main sans compilation ; la verification est reportee a la phase finale.

## Etape 6 : diagnostics detailles

La page Diagnostics WinUI presente maintenant les resultats dans des rubriques separees : stockage, RAM, processus, programmes au demarrage, peripheriques et pilotes, fichiers temporaires, conseils et erreurs. Le bouton de lancement et l'annulation cooperative utilisent toujours le service de diagnostic asynchrone existant. Les resultats partiels restent visibles si l'analyse est annulee pendant une etape ulterieure. Les scanners restent en lecture seule : aucune reparation n'est lancee depuis cette page. Aucun build ni test n'a ete lance ; la compilation reste reservee a la phase finale.

## Etape 7 : centre de reparations WinUI

La page Reparations est maintenant reliee aux actions C++ existantes : vider la Corbeille, nettoyer les fichiers temporaires eligibles et desactiver/restaurer une entree exacte du demarrage du profil Windows actuel. Chaque action affiche une confirmation explicite, puis s'execute dans un thread de travail afin de ne pas bloquer l'interface. Le resultat de l'action et l'etat de son enregistrement dans l'historique local sont presentes separement. Les protections existantes sont conservees : nettoyage limite aux fichiers directement dans les dossiers temporaires et ages d'au moins sept jours, sauvegarde avant desactivation du demarrage et refus d'ecraser une entree lors d'une restauration. Le projet WinUI reference maintenant le controleur et le module de reparation. Aucun build ni test n'a ete lance ; la compilation reste reservee a la phase finale.


## Etape 8 : conseils locaux et historique WinUI

La page Conseils et historique est maintenant reliee aux services C++ existants. Le bouton d'actualisation des conseils lance une nouvelle analyse locale en arriere-plan et presente les recommandations issues de l'engine a regles ; le bouton d'historique lit les 25 evenements les plus recents du journal local. L'analyse conserve le comportement existant qui enregistre le rapport dans l'historique. La page affiche separement le statut et avertit si l'enregistrement de l'analyse echoue. Aucun service distant, modele en ligne ou transmission reseau n'est ajoute. Le controleur est reference dans le projet WinUI. Aucun build ni test n'a ete lance ; la compilation reste reservee a la phase finale.


## Etape 9 : finition visuelle et accessibilite WinUI

L'interface WinUI partage maintenant des ressources de presentation pour les titres, les cartes et leurs bordures, avec des couleurs adaptees aux themes clair et sombre. Un selecteur Apparence dans la fenetre principale permet de choisir le theme du systeme, clair ou sombre. Les quatre pages utilisent une presentation plus coherente, des zones de defilement explicites, des raccourcis clavier sur les commandes principales et des noms/annonces d'accessibilite pour les etats et indicateurs de progression. Les libelles initiaux de la page Conseils et historique ont aussi ete clarifies. Aucun build ni test n'a ete lance : la compilation reste reservee a la phase finale.


## Etape 10 : securite et compatibilite

Le journal local est maintenant limite a 8 Mio en lecture comme en ecriture. Les operations d'historique refusent les fichiers ou dossiers qui sont des points de reanalyse ou des repertoires, afin d'eviter de suivre un chemin redirige. Si la limite est atteinte, les nouveaux evenements ne sont pas ajoutes ; aucune ancienne entree n'est supprimee automatiquement. La revue a aussi consigne les cibles de compatibilite WinUI (SDK 10.0.26100.0, minimum declare 10.0.19041.0, x64/MSVC v143) et les limites qui restent a tester. Cette etape est une revue statique : aucune compilation ni execution n'a ete lancee.
