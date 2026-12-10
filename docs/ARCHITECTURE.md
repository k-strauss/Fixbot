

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
