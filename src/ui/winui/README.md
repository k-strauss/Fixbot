

## Contrat de navigation C++

`NavigationSection.h` definit les destinations sous forme d'enum C++ et
centralise la conversion des tags XAML. La fenetre utilise ce contrat plutot
que de comparer plusieurs chaines directement dans le gestionnaire
d'evenement. Une destination inconnue affiche maintenant un message explicite.
