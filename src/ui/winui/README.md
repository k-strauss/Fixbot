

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
