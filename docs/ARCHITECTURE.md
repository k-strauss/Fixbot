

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
