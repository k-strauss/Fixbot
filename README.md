

### Phase 4 - code-behind C++/WinRT ajoute

La tranche suivante ajoute les fichiers de base du code-behind WinUI :
- `src/ui/winui/App.xaml.h/.cpp` pour lancer la fenetre ;
- `src/ui/winui/MainWindow.xaml.h/.cpp` pour gerer la navigation et afficher
  des ecrans provisoires ;
- `src/ui/winui/pch.h` pour les inclusions WinRT partagees.

La navigation est reliee a quatre destinations, mais leur contenu reste
informatif et provisoire. Le projet hote Windows App SDK/MSBuild, la generation
XAML et le packaging ne sont pas encore configures. Le workflow CI actuel ne
compile donc toujours pas le code WinUI. L'application Win32 n'a pas ete
remplacee et reste la seule cible compilee par la CI.
