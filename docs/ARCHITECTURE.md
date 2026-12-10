

## Contrat de navigation WinUI

`src/ui/winui/NavigationSection.h` centralise les destinations de navigation
sous forme d'enum C++ et la conversion des tags XAML. Le code de la fenetre
traite les destinations par switch et signale les tags inconnus. Cette petite
frontiere typee prepare la separation entre navigation, pages et services
applicatifs sans modifier les modules systeme existants.
